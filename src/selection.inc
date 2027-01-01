/* ---- Ctrl+Win+X: clean up the selected text ------------------------------ */

static int open_clipboard_retry(void) {
    int attempt;
    for (attempt = 0; attempt < 6; ++attempt) {
        if (OpenClipboard(g_window)) return 1;
        Sleep(15);
    }
    return 0;
}

static void clipboard_snapshot_free(CLIPBOARD_SNAPSHOT *snapshot) {
    int i;
    for (i = 0; i < snapshot->count; ++i)
        if (snapshot->data[i]) HeapFree(GetProcessHeap(), 0, snapshot->data[i]);
    ZeroMemory(snapshot, sizeof(*snapshot));
}

/* Formats whose clipboard handle is not an HGLOBAL, or that the system
   synthesises from others, are not copied. */
static int clipboard_format_copyable(UINT format) {
    switch (format) {
        case CF_BITMAP: case CF_ENHMETAFILE: case CF_METAFILEPICT: case CF_PALETTE:
        case CF_OWNERDISPLAY: case CF_DSPBITMAP: case CF_DSPENHMETAFILE:
        case CF_DSPMETAFILEPICT: case CF_TEXT: case CF_OEMTEXT: case CF_LOCALE:
            return 0;
        default:
            return format < CF_PRIVATEFIRST || format > CF_GDIOBJLAST;
    }
}

static void clipboard_snapshot_take(CLIPBOARD_SNAPSHOT *snapshot) {
    UINT format = 0;
    SIZE_T total = 0;
    clipboard_snapshot_free(snapshot);
    if (!open_clipboard_retry()) return;
    snapshot->valid = 1;
    snapshot->sequence = GetClipboardSequenceNumber();
    /* A copied picture is held as a DIB; the bitmap and palette next to it
       are made from that by Windows and come back with it. */
    int picture_saved = IsClipboardFormatAvailable(CF_DIB) || IsClipboardFormatAvailable(CF_DIBV5);
    while ((format = EnumClipboardFormats(format)) != 0) {
        HANDLE handle;
        SIZE_T size;
        const void *source;
        void *copy;
        if (!clipboard_format_copyable(format)) {
            /* Windows synthesizes legacy text from Unicode. Non-text handles
               require format-specific duplication, so refuse the operation. */
            if (format != CF_TEXT && format != CF_OEMTEXT && format != CF_LOCALE &&
                !(picture_saved && (format == CF_BITMAP || format == CF_PALETTE)))
                snapshot->partial = 1;
            continue;
        }
        if (snapshot->count >= CLIPBOARD_SNAPSHOT_MAX) {
            snapshot->partial = 1;
            break;
        }
        handle = GetClipboardData(format);
        if (!handle) { snapshot->partial = 1; continue; }
        size = GlobalSize(handle);
        if (!size) { snapshot->partial = 1; continue; }
        if (total + size > 32u * 1024u * 1024u) {
            snapshot->partial = 1;
            continue;
        }
        source = GlobalLock(handle);
        if (!source) {
            snapshot->partial = 1;
            continue;
        }
        copy = HeapAlloc(GetProcessHeap(), 0, size);
        if (!copy) snapshot->partial = 1;
        if (copy) {
            memcpy(copy, source, size);
            snapshot->format[snapshot->count] = format;
            snapshot->data[snapshot->count] = copy;
            snapshot->size[snapshot->count] = size;
            ++snapshot->count;
            total += size;
        }
        GlobalUnlock(handle);
    }
    /* Content held only in formats that cannot be copied (a metafile, a
       private format): restoring "nothing" would destroy it. */
    if (snapshot->count == 0 && CountClipboardFormats() > 0) snapshot->partial = 1;
    CloseClipboard();
}

/* With the clipboard open: ask Windows to keep the current content out of
   Win+V history and cloud clipboard sync. */
static void clipboard_mark_private(void) {
    UINT exclude = RegisterClipboardFormatW(L"ExcludeClipboardContentFromMonitorProcessing");
#ifndef KS_WIN32SIM
    if (exclude && IsClipboardFormatAvailable(exclude)) return;
#endif
    HGLOBAL marker = exclude ? GlobalAlloc(GMEM_MOVEABLE, sizeof(DWORD)) : NULL;
    if (marker) {
        DWORD *zero = (DWORD *)GlobalLock(marker);
        if (zero) {
            *zero = 0;
            GlobalUnlock(marker);
        }
        if (!SetClipboardData(exclude, marker)) GlobalFree(marker);
    }
}

static int clipboard_snapshot_restore(const CLIPBOARD_SNAPSHOT *snapshot, DWORD expected_sequence) {
    HGLOBAL copies[CLIPBOARD_SNAPSHOT_MAX] = {0};
    int i, ok = 1;
    if (!snapshot->valid) return 1;
    /* Allocate everything before emptying the clipboard. */
    for (i = 0; i < snapshot->count; ++i) {
        void *dest;
        copies[i] = GlobalAlloc(GMEM_MOVEABLE, snapshot->size[i]);
        dest = copies[i] ? GlobalLock(copies[i]) : NULL;
        if (!dest) { ok = 0; goto done; }
        memcpy(dest, snapshot->data[i], snapshot->size[i]);
        GlobalUnlock(copies[i]);
    }
    if (!open_clipboard_retry()) { ok = 0; goto done; }
    if (GetClipboardSequenceNumber() == expected_sequence) {
        if (!EmptyClipboard()) ok = 0;
        else {
            for (i = 0; i < snapshot->count; ++i) {
                if (SetClipboardData(snapshot->format[i], copies[i])) copies[i] = NULL;
                else ok = -1;
            }
            clipboard_mark_private();
        }
    }
    CloseClipboard();
done:
    for (i = 0; i < snapshot->count; ++i) if (copies[i]) GlobalFree(copies[i]);
    return ok;
}

#include "rich.inc"
#ifndef KS_WIN32SIM
static RICH_COPY reading_rich;
#endif
static wchar_t *clipboard_text_copy(void) {
    wchar_t *copy = NULL;
    HANDLE handle;
    const wchar_t *text;
    size_t length;
    size_t limit;
    if (!open_clipboard_retry()) return NULL;
    handle = GetClipboardData(CF_UNICODETEXT);
    if (handle) {
        limit = GlobalSize(handle) / sizeof(wchar_t);
        text = (const wchar_t *)GlobalLock(handle);
        if (text && limit) {
            for (length = 0; length < limit && text[length]; ++length) {}
            if (length < limit && length < 1024u * 1024u) {
                copy = (wchar_t *)HeapAlloc(GetProcessHeap(), 0, (length + 1) * sizeof(wchar_t));
                if (copy) {
                    memcpy(copy, text, length * sizeof(wchar_t));
                    copy[length] = 0;
                }
            }
            GlobalUnlock(handle);
        }
    }
#ifndef KS_WIN32SIM
    capture_markup(&reading_rich,copy);
#endif
    CloseClipboard();
    return copy;
}

static int clipboard_set_text(const wchar_t *text, DWORD *expected) {
    size_t bytes = (wcslen(text) + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    void *buffer;
    int ok = 0;
    if (!memory) return 0;
    buffer = GlobalLock(memory);
    if (!buffer) {
        GlobalFree(memory);
        return 0;
    }
    memcpy(buffer, text, bytes);
    GlobalUnlock(memory);
#ifndef KS_WIN32SIM
    UINT rich_format=0;
    HGLOBAL formatted=rich.formatted?rich_handle(text,&rich_format):NULL;
    if (rich.formatted && !formatted) {GlobalFree(memory);return 0;}
#endif
    if (open_clipboard_retry()) {
        if (GetClipboardSequenceNumber() != *expected || !EmptyClipboard()) {
            CloseClipboard();
#ifndef KS_WIN32SIM
            if (formatted) GlobalFree(formatted);
#endif
            GlobalFree(memory);
            return 0;
        }
        ok = SetClipboardData(CF_UNICODETEXT, memory) != NULL;
        if (ok) memory=NULL;
#ifndef KS_WIN32SIM
        if (ok && formatted) {
            ok=SetClipboardData(rich_format,formatted)!=NULL;
            if (ok) formatted=NULL;
        }
#endif
        /* A clean-up passes through the clipboard for a moment: keep it out
           of Win+V history and cloud clipboard sync. */
        if (!memory) clipboard_mark_private();
        *expected = GetClipboardSequenceNumber();
        CloseClipboard();
#ifndef KS_WIN32SIM
        /* Windows may synthesize locale and legacy formats at close. Only
           adopt the resulting sequence while we still own the clipboard. */
        if (open_clipboard_retry()) {
            if (GetClipboardOwner()==g_window) *expected=GetClipboardSequenceNumber();
            else ok=0;
            CloseClipboard();
        } else ok=0;
#endif
    }
#ifndef KS_WIN32SIM
    if (formatted) GlobalFree(formatted);
#endif
    if (memory) GlobalFree(memory);
    return ok;
}

#ifndef KS_WIN32SIM
/* Workers only touch their own buffers. A signalled thread handle is the
   publication barrier. The timer never waits for a delayed renderer. */
static struct {
    HANDLE thread;
    CLIPBOARD_SNAPSHOT snapshot;
    wchar_t *text;
    int reading, timeout;
} clip_job;
#include "clip_reader.inc"
static int begin_render(int reading) {
    clip_job.reading = reading;
    clip_job.thread = CreateThread(NULL, 0, render_clipboard, NULL, 0, NULL);
    if (!clip_job.thread) return 0;
    g_cleanup_step = reading ? 6 : 5;
    SetTimer(g_window, ID_TIMER_CLEANUP, 25, NULL);
    return 1;
}
#endif

static int send_shortcut(WORD key) {
    INPUT inputs[4];
    UINT count = 0;
    ZeroMemory(inputs, sizeof(inputs));
    inputs[count].type = INPUT_KEYBOARD;
    inputs[count].ki.wVk = VK_CONTROL;
    inputs[count].ki.dwExtraInfo = INPUT_MARKER;
    ++count;
    add_virtual_input(inputs, &count, key);
    inputs[count].type = INPUT_KEYBOARD;
    inputs[count].ki.wVk = VK_CONTROL;
    inputs[count].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[count].ki.dwExtraInfo = INPUT_MARKER;
    ++count;
    /* 0 when Windows blocked it (an elevated window ignores our input). */
    return SendInput(count, inputs, sizeof(INPUT)) == count;
}

static void finish_selection_cleanup(void) {
#ifndef KS_WIN32SIM
    rich_release(&rich);
#endif
    KillTimer(g_window, ID_TIMER_CLEANUP);
    g_cleanup_step = 0;
    clipboard_snapshot_free(&g_cleanup_saved_clipboard);
}

static int any_modifier_down(void) {
    return key_down(VK_CONTROL) || key_down(VK_LWIN) || key_down(VK_RWIN) ||
           key_down(VK_SHIFT) || key_down(VK_MENU) || key_down('X') || key_down(convert_key());
}

/*
 * Step 1: wait until every modifier and X are released (injecting Ctrl+C
 * while Win or Shift is still down would be another shortcut entirely),
 * then snapshot the clipboard and copy the selection.
 * Step 2: once the clipboard shows the copy, read it back, clean it, paste
 * it, and give the application time to take the paste (slow editors read
 * the clipboard late, so the wait is generous).
 * Step 4: put the user's own clipboard back — unless something else has
 * been copied meanwhile.
 */
static HWND g_cleanup_target, cleanup_field;

/* The clipboard was last written by the application being cleaned up (a
   Store app's frame and content are different processes). */
static int clipboard_owned_by_cleanup_target(void) {
    HWND owner = GetClipboardOwner();
    DWORD owner_process = 0;
    DWORD target_process = 0;
    DWORD focus_process = 0;
    if (!owner) return 0;
    GetWindowThreadProcessId(owner, &owner_process);
    GetWindowThreadProcessId(g_cleanup_target, &target_process);
    GetWindowThreadProcessId(focused_window(g_cleanup_target), &focus_process);
    return owner_process == target_process || owner_process == focus_process;
}

static unsigned long g_cleanup_focus_serial;
static unsigned long g_cleanup_key_serial;

/* 0: clean up the selection; 1: convert it to the other layout (4.4). */
static int g_cleanup_convert;
/* The layout the converted text belongs to: the application is asked to
   switch to it after the paste. */
static KS_SLOT g_cleanup_convert_target;

/* Rebuild only for a new layout or language/settings generation. */
static wchar_t conversion[2][65536];
static void refresh_conversion(void) {
    static HKL a,b;
    static unsigned long generation;
    HKL first=find_layout(KS_SLOT_A), second=find_layout(KS_SLOT_B);
    if (generation==g_pair_generation && a==first && b==second) return;
    generation=g_pair_generation;a=first;b=second;
    memset(conversion,0,sizeof(conversion));
    for (DWORD scan=2;scan<0x40;++scan) for (int shift=0;shift<2;++shift) {
        KS_TOKEN t;
        if (map_physical_key(scan,shift,0,&t)<=0 || !t.a || !t.b || t.a==t.b) continue;
        if (!conversion[0][t.a]) conversion[0][t.a]=t.b;
        if (!conversion[1][t.b]) conversion[1][t.b]=t.a;
    }
}
static wchar_t other_key(wchar_t c,KS_SLOT source) {
    if (c==ZWNJ && slot_is(source,KS_LANG_PERSIAN)) return L' ';
    wchar_t result=conversion[source-1][(unsigned short)c];
    return result?result:c;
}
static int convert_text_layout(wchar_t *text, KS_SLOT *target_slot) {
    int votes[3]={0}, changed=0, same=g_slots[1].script==g_slots[2].script;
    KS_SLOT active=foreground_language(GetForegroundWindow());
    KS_SLOT last=KS_SLOT_NONE;
    wchar_t *p=text;
#ifndef KS_WIN32SIM
    if(requested_languages && !slot_valid(active))return 0;
    if(active_languages && !selection_direction){
        if(!slot_valid(active))return 0;
        int src=locale_code(g_slots[active].code),dst=-1;
        while(*p){
            if(!ks_is_letter(*p)){++p;continue;}
            wchar_t *start=p,word[KS_MAX_WORD+1],alt[KS_MAX_WORD+1];
            while(ks_is_letter(*p) || combining_unit(*p))++p;
            size_t n=p-start;
            if(n<3 || n>KS_MAX_WORD || (start>text && wcschr(L"_@/\\.:#",start[-1])) ||
                (*p && wcschr(L"_@/\\",*p)))continue;
            int units=FoldStringW(MAP_PRECOMPOSED,start,(int)n,word,KS_MAX_WORD);
            if(units<=0 || units>KS_MAX_WORD)continue;
            word[units]=0;
            if(ks_technical(word))continue;
            int rank=0,id=multi_best(src,word,alt,&rank);
            if(id>=0 && rank>=2 && wcslen(alt)<=n){
                size_t len=wcslen(alt);
                wmemcpy(start,alt,len);
                if(len<n){
                    wmemmove(start+len,p,wcslen(p)+1);
                    p=start+len;
                }
                dst=id;
            }
        }
        if(dst<0)return 0;
        if(target_slot)*target_slot=KS_OTHER_SLOT(active);
        multi_bind(KS_OTHER_SLOT(active),dst);return 1;
    }
#endif
    refresh_conversion();
    for (;*p;++p) if (ks_is_letter(*p)) {
        if (script_of(*p)==g_slots[1].script) ++votes[1];
        if (script_of(*p)==g_slots[2].script) ++votes[2];
    }
    if (!votes[1] && !votes[2]) return 0;
    KS_SLOT base=selection_direction?(KS_SLOT)selection_direction:
        same?(slot_valid(active)?active:KS_SLOT_NONE):(votes[2]>votes[1]?KS_SLOT_B:KS_SLOT_A);
    if (!smart_selection && (!same || selection_direction)) {
        for (p=text;*p;++p) {
            wchar_t mapped=other_key(*p,base);
            if (*p!=mapped) {*p=mapped;changed=1;last=KS_OTHER_SLOT(base);}
        }
    } else for (p=text;*p;) {
        wchar_t word[KS_MAX_WORD+1], alt[3][KS_MAX_WORD+1];
        KS_SLOT src=base;
        wchar_t *start=p;
        if (!ks_is_letter(*p)) {++p;continue;}
        while (ks_is_letter(*p)) ++p;
        size_t n=(size_t)(p-start);
        if (n>KS_MAX_WORD) continue;
        wmemcpy(word,start,n);word[n]=0;
        if (smart_selection && (ks_technical(word) || (start>text && wcschr(L"_@/\\.:#",start[-1])) ||
            (*p && wcschr(L"_@/\\",*p)))) continue;
        for (int i=1;i<=2;++i) {
            for (size_t j=0;j<n;++j) alt[i][j]=other_key(word[j],(KS_SLOT)i);
            alt[i][n]=0;
        }
        if (!selection_direction) {
            if (same) {
                int ab=slot_dictionary_word(KS_SLOT_B,alt[1]);
                int ba=slot_dictionary_word(KS_SLOT_A,alt[2]);
                if (ab!=ba) src=ab?KS_SLOT_A:KS_SLOT_B;
            } else if (script_of(*start)==g_slots[1].script) src=KS_SLOT_A;
            else if (script_of(*start)==g_slots[2].script) src=KS_SLOT_B;
            else continue;
        }
        if (!slot_valid(src) || !wcscmp(alt[src],word)) continue;
        if (smart_selection && (slot_word_known(src,word) ||
            !slot_dictionary_word(KS_OTHER_SLOT(src),alt[src]))) continue;
        wmemcpy(start,alt[src],n);changed=1;last=KS_OTHER_SLOT(src);
    }
    if (target_slot) *target_slot=last;
    return changed;
}

static wchar_t *preview_text;
static DWORD preview_at;
static int clean_selection(wchar_t **value) {
    int fa=slot_of_model(KS_LANG_PERSIAN)!=KS_SLOT_NONE;
    int changed=ks_clean_text(*value,fa && g_settings.persian_letters,
        fa?g_settings.digits:KS_DIGITS_OFF,fa && g_settings.punctuation);
    if (fa && persian_edit) {
        size_t capacity=2*wcslen(*value)+4;
        wchar_t *out=HeapAlloc(GetProcessHeap(),0,capacity*sizeof(wchar_t));
        if (out && ks_fa_edit(*value,out,capacity)>0) {
            HeapFree(GetProcessHeap(),0,*value);*value=out;return 1;
        }
        if (out) HeapFree(GetProcessHeap(),0,out);
    }
    return changed;
}

static void start_selection_cleanup(int convert) {
    HWND foreground = GetForegroundWindow();
    if (g_cleanup_step) return;
#ifndef KS_WIN32SIM
    if (ime_active(foreground)) return;
    if (!g_mouse_hook || !g_keyboard_hook) {
        set_activity(TR(L"Selection unavailable. Both input hooks must be active."));return;
    }
#endif
    offered.pending=0;hide_hint();
    g_cleanup_convert = convert;
    if (!foreground || foreground == g_window) {
        set_activity(convert ? TR(L"Select text in another application, then use the conversion shortcut.")
                             : TR(L"Select text in another application, then press Ctrl + Win + X."));
        return;
    }
    /* Never inject Ctrl+C into a terminal (it interrupts the running
       program), a remote session, a password manager, or an excluded app. */
    if (is_protected_field(foreground) || process_is_excluded(foreground) || spelling_skipped_process(foreground)) {
        set_activity(TR(L"Clean-up is not available in this application (terminal, remote session, or excluded app)."));
        return;
    }
    g_cleanup_step = 1;
    g_cleanup_retries = 0;
    g_cleanup_started_at = GetTickCount();
    g_cleanup_target = foreground;
    cleanup_field=focused_window(foreground);
    g_cleanup_focus_serial = g_focus_serial;
    g_cleanup_key_serial = g_key_serial;
    g_cleanup_click = g_click_serial;
    SetTimer(g_window, ID_TIMER_CLEANUP, 30, NULL);
}

/* The target is still where the clean-up started: same window, same field,
   no key typed (which would move the caret or replace the selection), no
   key slipped past an operation. Checked again right before each injected
   shortcut, because reading the clipboard can take a while. */
static int cleanup_target_unchanged(void) {
    KS_INPUT_TARGET live;
    resolve_input_target(g_cleanup_target,&live);
#ifndef KS_WIN32SIM
    if(ime_active(g_cleanup_target))return 0;
#endif
    return !INPUT_STALE() && live.focus==cleanup_field && GetForegroundWindow() == g_cleanup_target && g_focus_serial == g_cleanup_focus_serial &&
           g_key_serial == g_cleanup_key_serial && g_click_serial == g_cleanup_click &&
           !g_engine_interrupted && !is_protected_field(g_cleanup_target) &&
           !process_is_excluded(g_cleanup_target) && !spelling_skipped_process(g_cleanup_target);
}

static int preview_is_current(void) {
    return GetTickCount()-preview_at<=10000u && cleanup_target_unchanged() &&
           GetClipboardSequenceNumber()==g_cleanup_sequence;
}

static void continue_selection_cleanup(void) {
    /* The user switched windows, moved to another field, or typed (moving
       the caret or the selection) meanwhile: never paste somewhere else. */
    if ((g_cleanup_step == 1 || g_cleanup_step == 2) && !cleanup_target_unchanged()) {
        set_activity(TR(L"Clean-up cancelled: the window changed."));
        if (g_cleanup_step == 1) {
            finish_selection_cleanup();
            return;
        }
        /* Ctrl+C was sent. If the copy has landed, the clipboard holds the
           selection, and that is the state the restore must replace. */
        DWORD observed=GetClipboardSequenceNumber();
        if (observed!=g_cleanup_sequence && clipboard_owned_by_cleanup_target() &&
            g_key_serial==g_cleanup_key_serial) g_cleanup_sequence=observed;
        if (observed==g_cleanup_sequence) {
            /* The copy has not landed yet. Restoring now would be undone
               by it a moment later, and the selection would stay on the
               clipboard for good: wait for it first (step 8). */
            g_cleanup_step = 8;
            g_cleanup_retries = 0;
            SetTimer(g_window, ID_TIMER_CLEANUP, 120, NULL);
            return;
        }
        g_cleanup_step = 4;   /* put the user's clipboard back */
    }
    switch (g_cleanup_step) {
        case 1:
            if (any_modifier_down()) {
                if (GetTickCount() - g_cleanup_started_at > 3000u) finish_selection_cleanup();
                return;
            }
            {
                /* Saving the clipboard asks its owner to render every
                   format. An owner that does not answer would hold this
                   thread, and with it every key and mouse move (the hooks
                   live here), until Windows gives up on it. */
                HWND owner = GetClipboardOwner();
                if (owner && IsHungAppWindow(owner)) {
                    set_activity(TR(L"Skipped: the program that owns the clipboard is not responding."));
                    finish_selection_cleanup();
                    return;
                }
            }
#ifndef KS_WIN32SIM
            if (!begin_render(0)) finish_selection_cleanup();
            return;
        case 5:
            if (WaitForSingleObject(clip_job.thread, 0) != WAIT_OBJECT_0) return;
            CloseHandle(clip_job.thread);
            if(clip_job.timeout){
                ZeroMemory(&clip_job,sizeof(clip_job));
                set_activity(L"Clipboard read timed out (3 s). Try again.");
                if(g_cleanup_step==6)g_cleanup_step=4;
                else finish_selection_cleanup();
                return;
            }
            g_cleanup_saved_clipboard = clip_job.snapshot;
            ZeroMemory(&clip_job, sizeof(clip_job));
#else
            clipboard_snapshot_take(&g_cleanup_saved_clipboard);
#endif
            if (!g_cleanup_saved_clipboard.valid || g_cleanup_saved_clipboard.partial) {
                /* What is on the clipboard now could not be saved: copying
                   over it would lose it for good. */
                set_activity(TR(L"Clean-up skipped: the clipboard is busy, oversized or contains an unsupported format."));
                finish_selection_cleanup();
                return;
            }
            g_cleanup_sequence = g_cleanup_saved_clipboard.sequence;
            if (GetClipboardSequenceNumber() != g_cleanup_sequence) { finish_selection_cleanup(); return; }
            /* Saving the clipboard can take a while: look again. */
            if (!cleanup_target_unchanged() || any_modifier_down()) {
                set_activity(TR(L"Clean-up cancelled: the window changed."));
                finish_selection_cleanup();
                return;
            }
            if (!send_shortcut('C')) {
                set_activity(TR(L"Clean-up is not possible here: the window runs as administrator."));
                finish_selection_cleanup();
                return;
            }
            g_cleanup_step = 2;
            SetTimer(g_window, ID_TIMER_CLEANUP, 120, NULL);
            return;
        case 2: {
            wchar_t *text;
            if (GetClipboardSequenceNumber() == g_cleanup_sequence) {
                /* Slow applications copy asynchronously; wait a little. */
                if (++g_cleanup_retries < 5) return;
                set_activity(TR(L"Nothing was selected, or the application did not copy it."));
                finish_selection_cleanup();
                return;
            }
            /* The clipboard now holds the selection: that is the state a
               later restore must find untouched. */
            g_cleanup_sequence = GetClipboardSequenceNumber();
            {
                /* The copy must come from the application being cleaned up,
                   not from another program that copied meanwhile. */
                HWND owner = GetClipboardOwner();
                DWORD owner_process = 0;
                DWORD target_process = 0;
                DWORD focus_process = 0;
                if (owner) GetWindowThreadProcessId(owner, &owner_process);
                GetWindowThreadProcessId(g_cleanup_target, &target_process);
                /* Store apps: the frame and the app are different processes. */
                GetWindowThreadProcessId(focused_window(g_cleanup_target), &focus_process);
                if (!owner || (owner_process != target_process && owner_process != focus_process)) {
                    set_activity(TR(L"Clean-up cancelled: another program changed the clipboard."));
                    finish_selection_cleanup();
                    return;
                }
            }
#ifndef KS_WIN32SIM
            if (!begin_render(1)) g_cleanup_step = 4;
            return;
        case 6:
            if (WaitForSingleObject(clip_job.thread, 0) != WAIT_OBJECT_0) return;
            CloseHandle(clip_job.thread);
            if(clip_job.timeout){
                ZeroMemory(&clip_job,sizeof(clip_job));
                set_activity(L"Clipboard read timed out (3 s). Try again.");
                if(g_cleanup_step==6)g_cleanup_step=4;
                else finish_selection_cleanup();
                return;
            }
            text = clip_job.text;
            rich=reading_rich;
            memset(&reading_rich,0,sizeof(reading_rich));
            ZeroMemory(&clip_job, sizeof(clip_job));
            if (!cleanup_target_unchanged()) {
                if (text) HeapFree(GetProcessHeap(), 0, text);
                g_cleanup_step = 4;
                return;
            }
#else
            text = clipboard_text_copy();
#endif
            if (text && GetClipboardSequenceNumber() != g_cleanup_sequence) {
                set_activity(TR(L"Clean-up cancelled: the clipboard changed while it was read."));
                HeapFree(GetProcessHeap(), 0, text);
                finish_selection_cleanup();
                return;
            }
            if (!text || !*text) {
                set_activity(TR(L"The selection is not text."));
                if (text) HeapFree(GetProcessHeap(), 0, text);
                g_cleanup_step = 4;
                SetTimer(g_window, ID_TIMER_CLEANUP, 50, NULL);
                return;
            }
            if (g_cleanup_convert) {
                if (!convert_text_layout(text, &g_cleanup_convert_target)) {
                    set_activity(TR(L"Nothing in the selection is typed with the letter keys of your two layouts."));
                    HeapFree(GetProcessHeap(), 0, text);
                    g_cleanup_step = 4;
                    SetTimer(g_window, ID_TIMER_CLEANUP, 50, NULL);
                    return;
                }
            } else if (!clean_selection(&text)) {
                set_activity(TR(L"The selected text is already clean."));
                HeapFree(GetProcessHeap(), 0, text);
                g_cleanup_step = 4;
                SetTimer(g_window, ID_TIMER_CLEANUP, 50, NULL);
                return;
            }
            int plain_prompt=0;
#ifndef KS_WIN32SIM
            if(rich.formatted){
                UINT format=0;
                HGLOBAL probe=rich_handle(text,&format);
                if(probe)GlobalFree(probe);
                else plain_prompt=1;
            }
#endif
            if ((plain_prompt || preview_selection) && cleanup_target_unchanged()) {
                wchar_t prompt[180];
                preview_text=text;preview_at=GetTickCount();preview_answer=0;g_cleanup_step=7;
                swprintf(prompt,180,TR(L"F8 to paste  •  Esc to cancel\n%.112ls%ls"),text,wcslen(text)>112?L"…":L"");
#ifndef KS_WIN32SIM
                if(plain_prompt){
                    rich_release(&rich);
                    swprintf(prompt,180,L"Formatting unavailable. F8: paste plain text • Esc: cancel\n%.100ls",text);
                }
#endif
                show_hint(prompt);
#ifndef KS_WIN32SIM
                if (!offer_popup || !IsWindowVisible(offer_popup)) preview_answer=-1;
#endif
                SetTimer(g_window,ID_TIMER_CLEANUP,35,NULL);
                return;
            }
            goto commit_selection;
        case 7:
            if (!preview_is_current()) preview_answer=-1;
            if (!preview_answer) return;
            hide_hint();
            text=preview_text;preview_text=NULL;
            if (preview_answer<0) {
                HeapFree(GetProcessHeap(),0,text);g_cleanup_step=4;return;
            }
commit_selection:
            if (!cleanup_target_unchanged() || any_modifier_down() ||
                !clipboard_set_text(text, &g_cleanup_sequence)) {
                set_activity(TR(L"Paste stopped. Clipboard changed or formatting cannot be preserved."));
                HeapFree(GetProcessHeap(), 0, text);
                g_cleanup_step = 4;
                SetTimer(g_window, ID_TIMER_CLEANUP, 50, NULL);
                return;
            }
            HeapFree(GetProcessHeap(), 0, text);
            if (GetClipboardSequenceNumber() != g_cleanup_sequence || !cleanup_target_unchanged() || any_modifier_down()) {
                /* Reading the clipboard pumped messages and the user moved
                   on: never paste somewhere else. */
                set_activity(TR(L"Clean-up cancelled: the window changed."));
                g_cleanup_step = 4;
                SetTimer(g_window, ID_TIMER_CLEANUP, 50, NULL);
                return;
            }
            if (!send_shortcut('V')) {
                set_activity(TR(L"Paste shortcut failed. Layout unchanged."));
                g_cleanup_step = 4;
                SetTimer(g_window, ID_TIMER_CLEANUP, 50, NULL);
                return;
            }
            if (g_cleanup_convert) {
                /* What follows is typed in the layout the text now is in. */
                request_layout(g_cleanup_target, g_cleanup_convert_target);
                remember_intent(g_cleanup_target, g_cleanup_convert_target, 3);
                set_activity(TR(L"Converted selection sent for paste."));
            } else
            set_activity(TR(L"Cleaned selection sent for paste."));
            g_cleanup_step = 4;
            SetTimer(g_window, ID_TIMER_CLEANUP, 900, NULL);
            return;
        }
        case 8: {
            /* Cancelled after Ctrl+C was sent: give the application's copy
               up to 0.7 s to arrive, then put the user's clipboard back
               over it. When nothing arrives the clipboard was never
               touched, and there is nothing to restore. */
            DWORD observed=GetClipboardSequenceNumber();
            if (observed!=g_cleanup_sequence) {
                if (clipboard_owned_by_cleanup_target() && g_key_serial==g_cleanup_key_serial)
                    g_cleanup_sequence=observed;
                g_cleanup_retries = 0;
                g_cleanup_step = 4;
                return;
            }
            if (++g_cleanup_retries < 6) return;
            finish_selection_cleanup();
            return;
        }
        case 4:
            /* Restore only if nobody copied something newer meanwhile. */
            {
                int restored = clipboard_snapshot_restore(&g_cleanup_saved_clipboard, g_cleanup_sequence);
                if (!restored && ++g_cleanup_retries < 10) return;
                if (restored != 1) set_activity(TR(L"Clipboard restore failed or incomplete."));
            }
            finish_selection_cleanup();
            return;
        default:
            finish_selection_cleanup();
            return;
    }
}
