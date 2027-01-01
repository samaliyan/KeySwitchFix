/* This file runs on the input thread. Neither I/O nor popup creation
   belongs in the keyboard callback. */
static struct {
    KS_DECISION decision;
    HWND window, field;
    unsigned long key, click, focus, generation;
    DWORD at;
    int pending, spelling;
} offered;
static HWND offer_popup;
static int preview_answer;

static int learning_here(void) {
    return adaptive_mode && !active_profile.learning && !typed_text_private() &&
           !g_facts.excluded && !g_facts.remote;
}

static int feedback(const wchar_t *word,int delta) {
    if (!learning_here()) return 0;
    if (delta) feedback_dirty=1;
    return ks_feedback(&adaptive,g_last_typed_process,word,delta);
}

static void explain(const KS_DECISION *d,int spelling,const wchar_t *action) {
    if (!diagnostics_mode || typed_text_private()) return;
    swprintf(why_last,240,TR(L"%ls • %ls • %ls → %ls\nScore %d/100   |   %ls → %ls"),
        action,spelling?TR(L"Spelling"):TR(L"Keyboard layout"),d->original,d->replacement,
        d->confidence,g_slots[d->source_slot].code,g_slots[d->target_slot].code);
}

static int allow_decision(HWND window,const KS_DECISION *d,UINT delimiter,int zwnj,int spelling) {
    int adjustment=feedback(d->original,0);
    if ((mixed_guard && ks_technical(d->original)) || adjustment<=-24) return 0;
    if (!suggest_mode) return 1;
    if (confidence_threshold<=100 && d->confidence+adjustment>=confidence_threshold) return 1;
    if (typed_text_private()) return 0;
    if (delimiter==VK_SPACE && !zwnj && !focus_facts(window)->excel && !g_cleanup_step &&
        !g_facts.autocorrect_app && d->confidence+adjustment>=10) {
        offered.decision=*d;
        offered.window=window;offered.field=focused_window(window);
        offered.key=g_key_serial;offered.click=g_click_serial;
        offered.focus=g_focus_serial;offered.generation=g_settings_generation;
        offered.at=GetTickCount();offered.pending=1;offered.spelling=spelling;
        explain(d,spelling,TR(L"Suggested"));
        PostMessageW(g_window,WM_SUGGEST,0,0);
    }
    return 0;
}

static int offer_valid(void) {
    return offered.pending && g_settings.enabled && suggest_mode && offered.key==g_key_serial &&
        offered.click==g_click_serial && offered.focus==g_focus_serial &&
        offered.generation==g_settings_generation && GetTickCount()-offered.at<4000u &&
        offered.window==GetForegroundWindow() && offered.field==focused_window(offered.window) &&
        !is_protected_field(offered.window) && !process_is_excluded(offered.window) &&
        !g_engine_interrupted && !g_cleanup_step;
}

static int handle_offer(DWORD key) {
    KS_DECISION d=offered.decision;
    int valid=offer_valid() && !shortcut_modifier_down() && !g_shift_down;
    offered.pending=0;
    PostMessageW(g_window,WM_SUGGEST,0,0);
#ifndef KS_WIN32SIM
    if (!offer_popup || !IsWindowVisible(offer_popup)) return 0;
#endif
    if (!valid) return 0;
    if (key==27) {feedback(d.original,-12);return 1;}
    if (key!=VK_TAB) return 0;
    if (!send_replacement(offered.window,(int)wcslen(d.original)+1,d.replacement,
                          VK_SPACE,0,d.target_slot)) return 0;
    store_undo(offered.window,&d,VK_SPACE,0);
    g_undo.spelling=offered.spelling;
    feedback(d.original,6);
    stats_count_correction(d.original,offered.spelling);
    explain(&d,offered.spelling,TR(L"Accepted"));
    clear_history();clear_word();
    return 1;
}

#define ID_HINT_TIMER 94
static void show_hint(const wchar_t *text) {
#ifndef KS_WIN32SIM
    POINT pt;
    GUITHREADINFO info;
    RECT bounds;
    MONITORINFO screen={0};screen.cbSize=sizeof(screen);
    ZeroMemory(&info,sizeof(info));info.cbSize=sizeof(info);
    if (!GetCursorPos(&pt)) return;
    if (GetGUIThreadInfo(0,&info) && info.hwndCaret) {
        pt.x=info.rcCaret.left;pt.y=info.rcCaret.bottom;
        ClientToScreen(info.hwndCaret,&pt);
    }
    if (!GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&screen)) return;
    bounds=screen.rcWork;
    if (pt.x<bounds.left) pt.x=bounds.left;
    if (pt.x>bounds.right-440) pt.x=bounds.right-440;
    if (pt.y>bounds.bottom-105) pt.y=bounds.bottom-224;
    if (pt.y<bounds.top) pt.y=bounds.top;
    if (!offer_popup)
        offer_popup=CreateWindowExW(WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
            L"STATIC",L"",WS_POPUP|WS_BORDER|SS_CENTER|SS_NOPREFIX,0,0,440,92,
            NULL,NULL,g_instance,NULL);
    if (!offer_popup) return;
    SetWindowTextW(offer_popup,text);
    SetWindowPos(offer_popup,HWND_TOPMOST,pt.x,pt.y+8,440,92,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    SetTimer(g_window,ID_HINT_TIMER,100,NULL);
#else
    (void)text;
#endif
}
static void hide_hint(void) {
    if (offer_popup) {
        ShowWindow(offer_popup,SW_HIDE);
        SetWindowTextW(offer_popup,L"");
    }
    KillTimer(g_window,ID_HINT_TIMER);
}
