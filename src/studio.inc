/* Native editor. Persist one versioned UTF-8 snapshot with atomic replacement. */
#ifndef KS_WIN32SIM
#include <commdlg.h>
static wchar_t studio_path[MAX_PATH];
static int *const options[]={&suggest_mode,&adaptive_mode,&mixed_guard,&diagnostics_mode,
                            &smart_selection,&preview_selection,&persian_edit};
static const int option_ids[]={601,602,603,604,606,607,608};

static int studio_save(void) {
    wchar_t text[10000];
    size_t n=0;
    for (int i=0;i<7;++i) text[n++]=L'0'+*options[i];
    text[n++]=L'0'+selection_direction;text[n++]=L'0'+convert_choice;text[n++]=L'\n';
    if (persist_feedback) {text[n++]=L'+';text[n++]=L'\n';}
    for (int i=0;i<profile_count;++i) {
        PROFILE_RULE *r=&profiles[i];
        text[n++]=L'0'+r->layout;text[n++]=L'0'+r->spelling;
        text[n++]=L'0'+r->language;text[n++]=L'0'+r->learning;
        wcscpy(text+n,r->app);n+=wcslen(r->app);text[n++]=L'\n';
    }
    text[n]=0;
    return write_text_file(studio_path,text);
}

static void studio_load(void) {
    wchar_t *text,*p,*e;
    if (!g_data_directory[0] || !path_join(studio_path,MAX_PATH,g_data_directory,L"\\",L"preferences-v5.txt")) return;
    text=read_text_file(studio_path,NULL);
    if (!text) return;
    p=text+(*text==0xfeff);
    if (wcslen(p)>=10 && p[9]==L'\n' && p[8]>=L'0' && p[8]<=L'3' && p[7]>=L'0' && p[7]<=L'2') {
        for (int i=0;i<7;++i) *options[i]=p[i]==L'1';
        selection_direction=p[7]-L'0';
        convert_choice=p[8]-L'0';p+=10;
        persist_feedback=adaptive_mode && *p==L'+' && p[1]==L'\n';
        if (persist_feedback) p+=2;
        while (profile_count<64 && (e=wcschr(p,L'\n'))!=NULL) {
            *e=0;
            if (e-p>4 && e-p<132 && wcsspn(p,L"01234")>=4 &&
                p[0]<=L'2' && p[2]<=L'3' && p[3]<=L'1') {
                PROFILE_RULE *r=&profiles[profile_count++];
                r->layout=p[0]-L'0';r->spelling=p[1]-L'0';r->language=p[2]-L'0';
                r->learning=p[3]-L'0';wcscpy(r->app,p+4);
            }
            p=e+1;
        }
    }
    HeapFree(GetProcessHeap(),0,text);
}

static void studio_combo(HWND w,int id,const wchar_t *items,int choice) {
    while (*items) {
        SendDlgItemMessageW(w,id,CB_ADDSTRING,0,(LPARAM)TR(items));
        items+=wcslen(items)+1;
    }
    SendDlgItemMessageW(w,id,CB_SETCURSEL,choice,0);
}
static void studio_profiles(HWND w,const wchar_t *name) {
    SendDlgItemMessageW(w,610,CB_RESETCONTENT,0,0);
    for (int i=0;i<profile_count;++i)
        SendDlgItemMessageW(w,610,CB_ADDSTRING,0,(LPARAM)profiles[i].app);
    SetDlgItemTextW(w,610,name);
}
static void studio_select(HWND w,const wchar_t *name) {
    PROFILE_RULE r={0};
    for (int i=0;i<profile_count;++i) if (!_wcsicmp(name,profiles[i].app)) r=profiles[i];
    SendDlgItemMessageW(w,611,CB_SETCURSEL,r.layout,0);
    SendDlgItemMessageW(w,612,CB_SETCURSEL,r.spelling,0);
    SendDlgItemMessageW(w,613,CB_SETCURSEL,r.language,0);
    CheckDlgButton(w,614,r.learning);
}
static void profile_action(HWND w,int remove) {
    wchar_t name[128];
    PROFILE_RULE backup[64];
    int i,old=profile_count;
    GetDlgItemTextW(w,610,name,128);
    if (wcslen(name)<5 || _wcsicmp(name+wcslen(name)-4,L".exe") || wcspbrk(name,L"/\\:\r\n")) {
        SetDlgItemTextW(w,630,TR(L"Use an application file name ending in .exe."));return;
    }
    memcpy(backup,profiles,sizeof(backup));
    for (i=0;i<profile_count;++i) if (!_wcsicmp(name,profiles[i].app)) break;
    if (remove) {
        if (i==profile_count) {SetDlgItemTextW(w,630,TR(L"No matching profile."));return;}
        profiles[i]=profiles[--profile_count];
    } else {
        if (i==64) {SetDlgItemTextW(w,630,TR(L"64 profiles already saved."));return;}
        if (i==profile_count) ++profile_count;
        wcscpy(profiles[i].app,name);
        profiles[i].layout=(int)SendDlgItemMessageW(w,611,CB_GETCURSEL,0,0);
        profiles[i].spelling=(int)SendDlgItemMessageW(w,612,CB_GETCURSEL,0,0);
        profiles[i].language=(int)SendDlgItemMessageW(w,613,CB_GETCURSEL,0,0);
        profiles[i].learning=IsDlgButtonChecked(w,614)==BST_CHECKED;
    }
    if (!studio_save()) {
        memcpy(profiles,backup,sizeof(backup));profile_count=old;
        SetDlgItemTextW(w,630,TR(L"Profile write failed. Previous rules restored."));return;
    }
    ++g_settings_generation;
    studio_profiles(w,name);studio_select(w,name);
    SetDlgItemTextW(w,630,remove?TR(L"Profile deleted."):TR(L"Profile saved."));
}

static HWND file_picker_owner;
static int choose_word_file(HWND w,wchar_t *path,int save) {
    if(file_picker_owner)w=file_picker_owner;
    OPENFILENAMEW f={0};
    f.lStructSize=sizeof(f);f.hwndOwner=w;f.lpstrFile=path;f.nMaxFile=MAX_PATH;
    f.lpstrFilter=L"Word lists (*.txt)\0*.txt\0";f.lpstrDefExt=L"txt";
    f.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    /* The picker stays open as long as the user likes: without the lock. */
    int depth=modal_begin();
    BOOL chosen=save?GetSaveFileNameW(&f):GetOpenFileNameW(&f);
    modal_end(depth);
    return chosen;
}
static void studio_words(HWND w) {
    wchar_t search[KS_MAX_WORD+1];
    GetDlgItemTextW(w,620,search,KS_MAX_WORD+1);
    SendDlgItemMessageW(w,621,LB_RESETCONTENT,0,0);
    for (int i=0;i<g_personal_vocabulary.count;++i) {
        const wchar_t *word=g_personal_vocabulary.entries[i].text;
        if (!*search || wcsstr(word,search))
            SendDlgItemMessageW(w,621,LB_ADDSTRING,0,(LPARAM)word);
    }
}
static int stage_word(wchar_t *word) {
    if (!*word || wcslen(word)>KS_MAX_WORD || wcspbrk(word,L" \t\r\n")) return 0;
    for (wchar_t *p=word;*p;++p) *p=ks_to_lower(*p);
    if (ks_vocab_trusted(&g_personal_vocabulary,word)) return 1;
    if (g_personal_vocabulary.count>=KS_VOCAB_CAPACITY) return 0;
    ks_vocab_trust(&g_personal_vocabulary,word);return 1;
}
static wchar_t rename_from[KS_MAX_WORD+1];
static void word_action(HWND w,int id) {
    static KS_VOCAB before;
    wchar_t path[MAX_PATH]={0},word[KS_MAX_WORD+1],*imported=NULL;
    int ok=1;
    if (!g_settings.personal_dictionary || dictionary_overflow) {
        SetDlgItemTextW(w,630,TR(L"Enable Remember undone words and check the dictionary size first."));return;
    }
    if (id==625 || id==626) {
        if (!choose_word_file(w,path,id==626)) return;
        if (id==626) {
            static wchar_t out[(KS_MAX_WORD+2)*KS_VOCAB_CAPACITY+1];
            wchar_t *p=out;
            for (int i=0;i<g_personal_vocabulary.count;++i) {
                wcscpy(p,g_personal_vocabulary.entries[i].text);p+=wcslen(p);*p++=L'\r';*p++=L'\n';
            }
            *p=0;
            SetDlgItemTextW(w,630,write_text_file(path,out)?TR(L"Export complete."):TR(L"Export failed."));return;
        }
        imported=read_text_file(path,NULL);
        if (!imported) {SetDlgItemTextW(w,630,TR(L"Cannot read the selected file."));return;}
    }
    before=g_personal_vocabulary;
    if (id==625) {
        wchar_t *p=imported+(*imported==0xfeff);
        while (*p && ok) {
            wchar_t *e=p+wcscspn(p,L"\r\n");
            if (*e) *e++=0;
            if (*p) ok=stage_word(p);
            p=e;
        }
        HeapFree(GetProcessHeap(),0,imported);
    } else if (id==624) {
        int count=(int)SendDlgItemMessageW(w,621,LB_GETCOUNT,0,0);
        ok=0;
        for (int i=0;i<count;++i) if (SendDlgItemMessageW(w,621,LB_GETSEL,i,0)>0) {
            SendDlgItemMessageW(w,621,LB_GETTEXT,i,(LPARAM)word);
            ok|=ks_vocab_forget(&g_personal_vocabulary,word);
        }
    } else {
        GetDlgItemTextW(w,620,word,KS_MAX_WORD+1);
        if (id==623) ok=*rename_from && ks_vocab_forget(&g_personal_vocabulary,rename_from);
        if (ok) ok=stage_word(word);
    }
    if (!ok || !save_personal_dictionary()) {
        g_personal_vocabulary=before;
        SetDlgItemTextW(w,630,TR(L"No changes saved. Check selection, file access and limits (1,024 entries, 32 characters each). Double-click to rename."));
        return;
    }
    for (int i=0;i<before.count;++i)
        if (!ks_vocab_trusted(&g_personal_vocabulary,before.entries[i].text))
            clear_word_exceptions(before.entries[i].text);
    rename_from[0]=0;
    SetDlgItemTextW(w,620,L"");studio_words(w);
    SetDlgItemTextW(w,630,TR(L"Dictionary saved. Double-click a word to rename it."));
}

static INT_PTR CALLBACK studio_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    int id=LOWORD(wp),code=HIWORD(wp);
    (void)lp;
#ifndef KS_WIN32SIM
    if(msg==WM_INITDIALOG)native_palette(w,native_dark);
    INT_PTR surface=native_dialog(w,msg,wp,lp,IDOK);
    if(surface)return surface;
#endif
    if (msg==WM_INITDIALOG) {
#ifndef KS_WIN32SIM
        if(locales[ui_index].rtl)SetWindowLongPtrW(w,GWL_EXSTYLE,GetWindowLongPtrW(w,GWL_EXSTYLE)|WS_EX_LAYOUTRTL);
        wchar_t caption[256];
        GetWindowTextW(w,caption,256);SetWindowTextW(w,TR(caption));
        for(HWND child=GetWindow(w,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)){
            if(GetWindowTextW(child,caption,256))SetWindowTextW(child,TR(caption));
        }
#endif
        CheckDlgButton(w,632,persist_feedback);
        rename_from[0]=0;
        for (int i=0;i<7;++i) CheckDlgButton(w,option_ids[i],*options[i]);
        studio_combo(w,631,L"Z\0Y\0J\0U\0",convert_choice);
        studio_combo(w,609,L"Automatic\0First → second\0Second → first\0",selection_direction);
        studio_combo(w,611,L"Use global settings\0Word end only\0Exclude application\0",0);
        studio_combo(w,612,L"Use global settings\0Off\0Careful\0Balanced\0Aggressive\0",0);
        studio_combo(w,613,L"Use global settings\0Automatic\0Prefer second language\0Prefer first language\0",0);
        SendDlgItemMessageW(w,610,CB_LIMITTEXT,127,0);
        studio_profiles(w,g_last_typed_process);studio_select(w,g_last_typed_process);
        SendDlgItemMessageW(w,620,EM_SETLIMITTEXT,KS_MAX_WORD,0);
        studio_words(w);
        SetDlgItemTextW(w,630,diagnostics_mode && *why_last?why_last:
                         TR(L"Double-click a word to rename it. Ctrl or Shift selects multiple entries."));
        return TRUE;
    }
    if (msg==WM_CLOSE) {EndDialog(w,0);return TRUE;}
    if (msg!=WM_COMMAND) return FALSE;
    if (id==IDCANCEL) EndDialog(w,0);
    else if (id==IDOK) {
        int old[7],dir=selection_direction,old_key=convert_choice;
        int choice=(int)SendDlgItemMessageW(w,631,CB_GETCURSEL,0,0);
        if (choice<0 || choice>3) return TRUE;
        if (choice!=old_key) {
            if (g_convert_hotkey_registered) UnregisterHotKey(g_window,ID_HOTKEY_CONVERT);
            convert_choice=choice;
            if (!RegisterHotKey(g_window,ID_HOTKEY_CONVERT,MOD_CONTROL|MOD_WIN|MOD_NOREPEAT,convert_key())) {
                convert_choice=old_key;
                g_convert_hotkey_registered=RegisterHotKey(g_window,ID_HOTKEY_CONVERT,MOD_CONTROL|MOD_WIN|MOD_NOREPEAT,convert_key());
                SetDlgItemTextW(w,630,TR(L"Shortcut unavailable. Choose a different key."));return TRUE;
            }
            g_convert_hotkey_registered=1;
        }
        for (int i=0;i<7;++i) {old[i]=*options[i];*options[i]=IsDlgButtonChecked(w,option_ids[i])==BST_CHECKED;}
        selection_direction=(int)SendDlgItemMessageW(w,609,CB_GETCURSEL,0,0);
        int previous_persist=persist_feedback;
        persist_feedback=adaptive_mode && IsDlgButtonChecked(w,632)==BST_CHECKED;
        if (!studio_save()) {
            persist_feedback=previous_persist;
            for (int i=0;i<7;++i) *options[i]=old[i];
            if (convert_choice!=old_key) {
                UnregisterHotKey(g_window,ID_HOTKEY_CONVERT);
                convert_choice=old_key;
                g_convert_hotkey_registered=RegisterHotKey(g_window,ID_HOTKEY_CONVERT,MOD_CONTROL|MOD_WIN|MOD_NOREPEAT,convert_key());
            }
            selection_direction=dir;SetDlgItemTextW(w,630,TR(L"Options could not be saved."));return TRUE;
        }
        if (!adaptive_mode) memset(&adaptive,0,sizeof(adaptive));
        if (previous_persist!=persist_feedback) {feedback_dirty=1;flush_feedback();}
        if (!diagnostics_mode) memset(why_last,0,sizeof(why_last));
        ++g_settings_generation;
        update_shortcuts_text();
        if(IsWindowVisible(w))EndDialog(w,1);
    } else if (id==605) {
        memset(&adaptive,0,sizeof(adaptive));feedback_dirty=1;flush_feedback();
        SetDlgItemTextW(w,630,feedback_dirty?TR(L"Clear failed on disk."):TR(L"Decisions cleared."));
    } else if (id==610 && code==CBN_SELCHANGE) {
        wchar_t name[128];
        LRESULT ix=SendDlgItemMessageW(w,610,CB_GETCURSEL,0,0);
        if (ix>=0) {SendDlgItemMessageW(w,610,CB_GETLBTEXT,ix,(LPARAM)name);studio_select(w,name);}
    } else if (id==615 || id==616) profile_action(w,id==616);
    else if (id==620 && code==EN_CHANGE) studio_words(w);
    else if (id==621 && code==LBN_DBLCLK) {
        LRESULT ix=SendDlgItemMessageW(w,621,LB_GETCARETINDEX,0,0);
        if (ix>=0 && SendDlgItemMessageW(w,621,LB_GETTEXT,ix,(LPARAM)rename_from)!=LB_ERR)
            SetDlgItemTextW(w,620,rename_from);
    } else if (id>=622 && id<=626) word_action(w,id);
    else if (id==627) open_my_words();
    else return FALSE;
    return TRUE;
}
#endif
