/* Local-only STA dashboard. Advanced settings request their own section
   on demand, including personal dictionary entries only on My words. */
#include "WebView2.h"
static HWND dash;
/* Queue owned copies on the STA. A window message never contains a pointer. */
enum { DASH_LIMIT=4096 };
static wchar_t dash_queue[32][DASH_LIMIT];
static unsigned dash_read,dash_write;
static int first_document;
static ICoreWebView2Controller *ctl;
static ICoreWebView2 *view;
static int ready61,web_failed;
/* Set for good at exit; web_failed alone is cleared by the next attempt. */
static int web_closed;
static HMODULE loader;
static wchar_t loader_path[MAX_PATH];
static HANDLE loader_file=INVALID_HANDLE_VALUE;
static int pending_page;
static void dashboard_show(void);
static int dash_dark;
static unsigned dash_found;
static const void *ui_resource(int id,DWORD *n){
    HRSRC r=FindResourceW(g_instance,MAKEINTRESOURCEW(id),RT_RCDATA);
    if(!r)return NULL;
    *n=SizeofResource(g_instance,r);
    return LockResource(LoadResource(g_instance,r));
}
/* Keep the verified copy locked until process exit. Use an absolute path,
   exclusive creation and system-only dependency resolution. */
/* Copies left by a crash, a shutdown or a failed load. One that a running
   copy of the program still holds open cannot be deleted, and stays. */
static void sweep_web_loaders(void){
    wchar_t pattern[MAX_PATH],path[MAX_PATH];
    WIN32_FIND_DATAW found;
    HANDLE find;
    if(!g_data_directory[0] || !path_join(pattern,MAX_PATH,g_data_directory,L"\\",L"dashboard-*.dll"))return;
    find=FindFirstFileW(pattern,&found);
    if(find==INVALID_HANDLE_VALUE)return;
    do{
        if(!(found.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) &&
           path_join(path,MAX_PATH,g_data_directory,L"\\",found.cFileName) && wcscmp(path,loader_path))
            DeleteFileW(path);
    }while(FindNextFileW(find,&found));
    FindClose(find);
}
static void drop_web_loader(void){
    if(loader_file!=INVALID_HANDLE_VALUE){CloseHandle(loader_file);loader_file=INVALID_HANDLE_VALUE;}
    if(loader_path[0]){DeleteFileW(loader_path);loader_path[0]=0;}
}
static int load_web_loader_file(void);
static int load_web_loader(void){
    if(loader)return 1;
    sweep_web_loaders();
    if(load_web_loader_file())return 1;
    drop_web_loader();   /* never leave a half-written or unloaded copy */
    return 0;
}
static int load_web_loader_file(void){
    DWORD size=0,n=0;
    const void *bytes=ui_resource(223,&size);
    if(!bytes || !size || !g_data_directory[0])return 0;
    CreateDirectoryW(g_data_directory,NULL);
    wchar_t name[80];
    swprintf(name,80,L"dashboard-%lu-%llu.dll",GetCurrentProcessId(),GetTickCount64());
    if(!path_join(loader_path,MAX_PATH,g_data_directory,L"\\",name))return 0;
    HANDLE file=CreateFileW(loader_path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE){loader_path[0]=0;return 0;}
    int ok=WriteFile(file,bytes,size,&n,NULL) && n==size;
    CloseHandle(file);
    if(!ok)return 0;
    loader_file=CreateFileW(loader_path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(loader_file==INVALID_HANDLE_VALUE || GetFileSize(loader_file,NULL)!=size)return 0;
    void *check=HeapAlloc(GetProcessHeap(),0,size);
    if(!check)return 0;
    ok=ReadFile(loader_file,check,size,&n,NULL) && n==size && !memcmp(check,bytes,size);
    HeapFree(GetProcessHeap(),0,check);
    if(!ok)return 0;
    loader=LoadLibraryExW(loader_path,NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    return loader!=NULL;
}
static int dash_option(const wchar_t *key,int value){
    if(!multi_path[0])return 0;
    CreateDirectoryW(g_data_directory,NULL);
    ks_ensure_unicode_ini(multi_path);
    wchar_t s[32];swprintf(s,32,L"%d",value);
    return WritePrivateProfileStringW(L"Manager",key,s,multi_path);
}
static int shortcut_letter(UINT key){
    return key>='A' && key<='Z' && !wcschr(L"ZYJU",(wchar_t)key);
}
static void load_shortcut_letters(void){
    if(!*multi_path)return;
    UINT a=GetPrivateProfileIntW(L"Manager",L"PauseKey",'K',multi_path);
    UINT b=GetPrivateProfileIntW(L"Manager",L"CleanKey",'X',multi_path);
    if(shortcut_letter(a) && shortcut_letter(b) && a!=b){pause_letter=a;cleanup_letter=b;}
}
static int change_letter(int clean,UINT key){
    UINT *letter=clean?&cleanup_letter:&pause_letter;
    int *active=clean?&g_cleanup_hotkey_registered:&g_toggle_hotkey_registered;
    int id=clean?ID_HOTKEY_CLEANUP:ID_HOTKEY_TOGGLE;
    UINT mods=MOD_CONTROL|MOD_WIN|MOD_NOREPEAT;
    if(!shortcut_letter(key) || key==(clean?pause_letter:cleanup_letter) || g_cleanup_step)return 0;
    if(*active && key==*letter)return 1;
    if(*active && !UnregisterHotKey(g_window,id))return 0;
    int ok=RegisterHotKey(g_window,id,mods,key);
    if(ok && dash_option(clean?L"CleanKey":L"PauseKey",(int)key)){
        *active=1;*letter=key;return 1;
    }
    if(ok)UnregisterHotKey(g_window,id);
    *active=RegisterHotKey(g_window,id,mods,*letter);
    return 0;
}
static void dash_init(void){
    dash_dark=GetPrivateProfileIntW(L"Manager",L"Dark",0,multi_path)!=0;
    no_layout=GetPrivateProfileIntW(L"Manager",L"NoLayout",0,multi_path)!=0;
    no_backspace=GetPrivateProfileIntW(L"Manager",L"NoBackspace",0,multi_path)!=0;
    lang_notice=GetPrivateProfileIntW(L"Manager",L"Notify",0,multi_path)!=0;
}
static void dash_sync(const wchar_t *status){
    if(!view || !ready61)return;
    wchar_t text[12000];
    lock_engine();
    unsigned pair=0;
    for(int i=1;i<=2;i++){
        int id=locale_code(borrowed?original_pair[i].code:g_slots[i].code);
        if(id>=0)pair|=LBITS(id);
    }
    int bits=!!g_settings.enabled+2*!no_layout+4*!!suggest_mode+8*!no_backspace+
        16*!!g_settings.boundary_only+32*!!g_settings.start_with_windows+64*!!lang_notice+128*!!spell_extra+256*confidence_threshold;
    stats_touch_day();
    int n=swprintf(text,12000,L"%d|%d|%d|%u|%u|%u|%d|%d|%ld,%ld,%ld,%ld,%ld,%ld",
        ui_index,dash_dark,bits,configured,dash_found,pair,g_convert_hotkey_registered?convert_choice:-1,!!g_keyboard_hook,
        (long)g_stats.today_layout,(long)g_stats.today_spelling,(long)(g_stats.total_layout+g_stats.total_spelling),
        (long)g_stats.today_keys,(long)g_stats.days_active,(long)ks_stats_seconds_saved(&g_stats)/60);
    unsigned day=local_day();
    for(unsigned j=6;j>0;j--){
        unsigned d=day-j,k=d%7;
        n+=swprintf(text+n,12000-n,L",%u",week_date[k]==d?week_count[k]:0);
    }
    n+=swprintf(text+n,12000-n,L",%u|",(unsigned)(g_stats.today_layout+g_stats.today_spelling));
    for(int i=0;i<set_count;i++)if(!wcspbrk(sets[i].app,L"|;="))
        n+=swprintf(text+n,12000-n,L"%ls=%u;",sets[i].app,sets[i].mask);
    unsigned installed=3;
    for(int i=2;i<LANG_COUNT;i++)if(find_language_choice(locales[i].code))installed|=LBITS(i);
    swprintf(text+n,12000-n,L"|%ls|%u|%lc%lc|%d",status,installed,(wint_t)pause_letter,(wint_t)cleanup_letter,!!g_toggle_hotkey_registered+2*!!g_cleanup_hotkey_registered);
    unlock_engine();
    view->lpVtbl->PostWebMessageAsString(view,text);
}
static int dash_command(const wchar_t *cmd){
    if(!wcscmp(cmd,L"dark")){
        if(!dash_option(L"Dark",!dash_dark))return 0;
        dash_dark=!dash_dark;
        BOOL dark=dash_dark;DwmSetWindowAttribute(dash,20,&dark,sizeof(dark));return 1;
    }
    if(!wcsncmp(cmd,L"ui ",3)){
        wchar_t *end;
        long i=wcstol(cmd+3,&end,10);
        if(*end || end==cmd+3 || i< -1 || i>=LANG_COUNT || !dash_option(L"UI",i+1))return 0;
        ui_index=i<0?locale_id(GetUserDefaultUILanguage()):(int)i;
        if(ui_index<0)ui_index=0;
        LONG_PTR ex=GetWindowLongPtrW(g_window,GWL_EXSTYLE);
        SetWindowLongPtrW(g_window,GWL_EXSTYLE,locales[ui_index].rtl?ex|WS_EX_LAYOUTRTL:ex&~(LONG_PTR)WS_EX_LAYOUTRTL);
        rebuild_for_dpi(g_window,g_monitor_dpi,NULL);
        return 1;
    }
    if(!wcsncmp(cmd,L"shortcut ",9) && wcslen(cmd)==11 && (cmd[9]=='0'||cmd[9]=='1'))
        return change_letter(cmd[9]-'0',cmd[10]);
    if(!wcsncmp(cmd,L"threshold ",10)){
        wchar_t *end;
        long number=wcstol(cmd+10,&end,10);
        if(*end || (number!=75 && number!=90 && number!=100 && number!=101))return 0;
        if(!dash_option(L"Confidence",(int)number))return 0;
        confidence_threshold=(int)number;
        offered.pending=0;
        return 1;
    }
    if(!wcsncmp(cmd,L"mask ",5)){
        wchar_t *end;
        unsigned mask=wcstoul(cmd+5,&end,10);
        if(end==cmd+5 || mask>0x3fffffff || (*end && *end!=L' '))return 0;
        const wchar_t *app=*end?end+1:L"";
        size_t len=wcslen(app);
        if(*end && (len<=4 || len>127 || app[0]==' ' || wcspbrk(app,L"=[]\\/;|\r\n:*?\"<>") ||
            _wcsicmp(app+len-4,L".exe")))return 0;
        if(len && set_count>=64){
            int i=0;while(i<set_count&&_wcsicmp(sets[i].app,app))i++;
            if(i==set_count)return 0;
        }
        dash_found=multi_detect(0);
        unsigned enabled=mask&dash_found;
        if(mask && !(enabled&(enabled-1)))return 0;
        wchar_t old[32],value[32];
        const wchar_t *section=len?L"Apps":L"Manager",*key=len?app:L"Mask";
        CreateDirectoryW(g_data_directory,NULL);ks_ensure_unicode_ini(multi_path);
        GetPrivateProfileStringW(section,key,L"",old,32,multi_path);
        swprintf(value,32,L"%u",mask);
        if(!WritePrivateProfileStringW(section,key,mask?value:NULL,multi_path))return 0;
        engine_reset_for_focus();offered.pending=0;multi_load();
        if(mask && (multi_for(app)!=mask || (available&enabled)!=enabled)){
            WritePrivateProfileStringW(section,key,*old?old:NULL,multi_path);multi_load();return 0;
        }
        update_controls_from_settings();return 1;
    }
    if(wcslen(cmd)!=8 || wcsncmp(cmd,L"toggle ",7))return 0;
    engine_reset_for_focus();offered.pending=0;
    switch(cmd[7]){
    case '0':toggle_enabled(0);return 1;
    case '1':if(!dash_option(L"NoLayout",!no_layout))return 0;no_layout=!no_layout;return 1;
    case '2':suggest_mode=!suggest_mode;if(!studio_save()){suggest_mode=!suggest_mode;return 0;}return 1;
    case '3':if(!dash_option(L"NoBackspace",!no_backspace))return 0;no_backspace=!no_backspace;return 1;
    case '4':g_settings.boundary_only=!g_settings.boundary_only;break;
    case '5':g_settings.start_with_windows=!g_settings.start_with_windows;break;
    case '6':if(!dash_option(L"Notify",!lang_notice))return 0;lang_notice=!lang_notice;return 1;
    case '7':if(!dash_option(L"Spell",!spell_extra))return 0;spell_extra=!spell_extra;return 1;
    default:return 0;
    }
    int ok=save_settings();update_controls_from_settings();return ok && !g_startup_registry_failed;
}

static void resize_dashboard(void){
    if(ctl && dash){
        RECT r;GetClientRect(dash,&r);ctl->lpVtbl->put_Bounds(ctl,r);
        ctl->lpVtbl->NotifyParentWindowPositionChanged(ctl);
    }
}
/* Said in English in every interface language: the catalogs have no such
   sentence yet, and a clear one matters more here than a translated one. */
static void runtime_notice(void){
    static int showing;
    if(showing)return;   /* the tray can ask again while the box is open */
    showing=1;
    if(MessageBoxW(NULL,
        L"The settings window needs the Microsoft Edge WebView2 Runtime, which was not found or did not start.\n\n"
        L"KeySwitchFix keeps correcting your typing without it; only the settings window is unavailable.\n\n"
        L"Open the Microsoft download page now? After installing the runtime, open Settings again from the tray icon.",
        L"KeySwitchFix " APP_VERSION,MB_ICONWARNING|MB_YESNO|MB_SETFOREGROUND|MB_TOPMOST)==IDYES)
        ShellExecuteW(NULL,L"open",L"https://developer.microsoft.com/microsoft-edge/webview2/",NULL,NULL,SW_SHOWNORMAL);
    showing=0;
}
static void dash_fallback(void){
#ifdef KSF_DASH_TEST
    puts("WebView2 fallback");exit(3);
#endif
    web_failed=1;
    int visible=dash?IsWindowVisible(dash):1;
    if(dash){KillTimer(dash,2);ShowWindow(dash,SW_HIDE);}
    if(visible)runtime_notice();
}
#include "advanced.inc"
static void dashboard_route(int page){
    pending_page=page;
    dashboard_show();
    if(ready61 && view){
        pending_page=0;
        dash_sync(page==1?L"languages":page==5?L"updates":L"preferences");
    }
}
#include "pack_manager.inc"
#include "download.inc"
#include "profile_backup.inc"
static void dispatch_dashboard(const wchar_t *cmd){
    const wchar_t *reply=L"";
    if(!wcscmp(cmd,L"ready")){
        ready61=1;KillTimer(dash,2);
        if(transfer.task)SetTimer(dash,64,200,NULL);
        dash_found=multi_detect(0);
        if(g_first_run && !pending_page)reply=L"languages";
        if(pending_page)reply=pending_page==1?L"languages":pending_page==5?L"updates":L"preferences";
        pending_page=0;
    }else if(!wcsncmp(cmd,L"keyboard ",9)){
        int i=locale_code(cmd+9);
        if(i<0 || i>=LANG_COUNT || transfer.task)return;
        if(!(multi_detect(0)&LBITS(i))){
            wchar_t text[256],tip[48];
            swprintf(text,256,L"%ls · Windows\n\n%ls (%ls) ?",locales[ui_index].label[9],locales[i].label[0],locales[i].code);
            if(MessageBoxW(dash,text,L"KeySwitchFix · Windows",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES){dash_sync(L"cancel");return;}
            WORD lang=locales[i].id;
            unsigned klid=lang==0x0c0a?0x040a:lang;
            swprintf(tip,48,L"0x%04x:0x%08x",(unsigned)lang,klid);
            HMODULE input=LoadLibraryExW(L"input.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
            typedef BOOL (WINAPI *AddTip)(LPCWSTR,DWORD);
            AddTip add=input?(AddTip)GetProcAddress(input,"InstallLayoutOrTip"):NULL;
            BOOL ok=add && add(tip,0);
            if(input)FreeLibrary(input);
            if(!ok)reply=L"error";
        }
        dash_found=multi_detect(0);
        reply=(dash_found&LBITS(i))?L"keyboard":L"error";
    }else if(!wcscmp(cmd,L"profile-backup") || !wcscmp(cmd,L"profile-restore")){
        profile_dialog(!wcscmp(cmd,L"profile-restore"));return;
    }else if(!wcscmp(cmd,L"windows-settings")){
        ShellExecuteW(NULL,L"open",L"ms-settings:regionlanguage",NULL,NULL,SW_SHOWNORMAL);return;
    }else if(!wcscmp(cmd,L"release-notes")){
        ShellExecuteW(NULL,L"open",L"https://github.com/samaliyan/KeySwitchFix/releases/latest",NULL,NULL,SW_SHOWNORMAL);return;
    }else if(!wcscmp(cmd,L"catalog")){
        net_start(NET_CATALOG,0);return;
    }else if(!wcscmp(cmd,L"check-release")){
        net_start(NET_CHECK,0);return;
    }else if(!wcscmp(cmd,L"apply-release")){
        net_start(NET_UPDATE,0);return;
    }else if(!wcscmp(cmd,L"stop-download")){
        if(transfer.task)InterlockedExchange(&transfer.cancel,1);
        return;
    }else if(!wcsncmp(cmd,L"fetch-pack ",11)){
        int id=locale_code(cmd+11);
        if(id>=2 && id<LANG_COUNT)net_start(NET_LANGUAGE,id);
        else net_report(NET_INVALID);
        return;
    }else if(!wcsncmp(cmd,L"pack+ ",6) || !wcsncmp(cmd,L"pack- ",6)){
        if(transfer.task){net_report(-1);return;}
        int result=manage_pack(_wtoi(cmd+6),cmd[4]==L'-');
        reply=result<0?L"":result?L"mask":L"error";
    }else if(!wcscmp(cmd,L"hide")){
        ShowWindow(dash,SW_HIDE);return;
    }else if(!wcsncmp(cmd,L"adv ",4)){
        advanced_request(cmd+4);return;
    }else if(!wcscmp(cmd,L"detect")){
        dash_found=multi_detect(0);reply=L"detect";
    }else{
        lock_engine();
        resync_after_contention();
        if(!dash_command(cmd))reply=L"error";
        else if(!wcsncmp(cmd,L"mask ",5))reply=L"mask";
        unlock_engine();
    }
    dash_sync(reply);
}
static LRESULT CALLBACK dash_proc(HWND w,UINT m,WPARAM p,LPARAM l){
    switch(m){
    case WM_CLOSE:ShowWindow(w,SW_HIDE);return 0;
    case WM_SIZE:case WM_MOVE:resize_dashboard();return 0;
    case WM_DPICHANGED:{
        RECT *r=(RECT*)l;
        SetWindowPos(w,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        return 0;
    }
    case WM_GETMINMAXINFO:{
        MINMAXINFO *mm=(MINMAXINFO*)l;mm->ptMinTrackSize.x=410;mm->ptMinTrackSize.y=380;return 0;
    }
    case WM_SETFOCUS:
        if(ctl)ctl->lpVtbl->MoveFocus(ctl,COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        return 0;
    case WM_SHOWWINDOW:
        if(ctl)ctl->lpVtbl->put_IsVisible(ctl,(BOOL)p);
        if(p)SetTimer(w,1,3000,NULL);else KillTimer(w,1);
        return 0;
    case WM_TIMER:
        if(p==64){net_poll();return 0;}
        if(p==2 && !ready61){dash_fallback();return 0;}
        if(p==1 && IsWindowVisible(w)){dash_found=multi_detect(0);dash_sync(L"tick");}
        return 0;
    case WM_APP+88:
        if(dash_read!=dash_write){
            wchar_t copy[DASH_LIMIT];
            wcscpy(copy,dash_queue[dash_read++%32]);
            dispatch_dashboard(copy);
        }
        return 0;
    }
    return DefWindowProcW(w,m,p,l);
}
/* Process-lifetime COM handlers. WebView callbacks never open modal dialogs. */
#define HANDLER(name,T,A,B) \
static HRESULT STDMETHODCALLTYPE name##_qi(T *self,REFIID id,void **out){ \
    if(!out)return E_POINTER;*out=NULL; \
    static const GUID unknown={0,0,0,{0xc0,0,0,0,0,0,0,0x46}}; \
    if(!IsEqualGUID(id,&unknown)&&!IsEqualGUID(id,&IID_##T))return E_NOINTERFACE; \
    *out=self;return S_OK; } \
static ULONG STDMETHODCALLTYPE name##_ref(T *self){(void)self;return 2;} \
static HRESULT STDMETHODCALLTYPE name##_invoke(T*,A,B); \
static T##Vtbl name##_vt={name##_qi,name##_ref,name##_ref,name##_invoke}; \
static T name={&name##_vt}; \
static HRESULT STDMETHODCALLTYPE name##_invoke(T *self,A a,B b)
HANDLER(on_message,ICoreWebView2WebMessageReceivedEventHandler,ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs*){
    (void)self;
    LPWSTR msg=NULL,source=NULL;
    if(a==view && dash && !web_failed && SUCCEEDED(b->lpVtbl->get_Source(b,&source)) && source && !wcscmp(source,L"about:blank") &&
       SUCCEEDED(b->lpVtbl->TryGetWebMessageAsString(b,&msg)) && msg && wcslen(msg)<DASH_LIMIT &&
       dash_write-dash_read<32 && PostMessageW(dash,WM_APP+88,0,0))
        wcscpy(dash_queue[dash_write++%32],msg);
    CoTaskMemFree(msg);CoTaskMemFree(source);return S_OK;
}
HANDLER(on_navigation,ICoreWebView2NavigationStartingEventHandler,ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs*){
    (void)self;(void)a;LPWSTR uri=NULL;
    /* NavigateToString reports a data URI during navigation and about:blank
       as the committed origin. Permit just our initial inline document. */
    if(!first_document || FAILED(b->lpVtbl->get_Uri(b,&uri)) || !uri ||
       (wcscmp(uri,L"about:blank") && wcsncmp(uri,L"data:text/html",14)))
        b->lpVtbl->put_Cancel(b,TRUE);
    first_document=0;
    CoTaskMemFree(uri);return S_OK;
}
HANDLER(on_popup,ICoreWebView2NewWindowRequestedEventHandler,ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs*){
    (void)self;(void)a;b->lpVtbl->put_Handled(b,TRUE);return S_OK;
}
HANDLER(on_controller,ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,HRESULT,ICoreWebView2Controller*){
    (void)self;
    if(!dash || web_failed)return S_OK;
    if(FAILED(a)||!b){dash_fallback();return S_OK;}
    ctl=b;b->lpVtbl->AddRef(b);
    if(FAILED(b->lpVtbl->get_CoreWebView2(b,&view))||!view){dash_fallback();return S_OK;}
    ICoreWebView2Settings *s=NULL;
    if(SUCCEEDED(view->lpVtbl->get_Settings(view,&s))){
        s->lpVtbl->put_AreDevToolsEnabled(s,FALSE);
        s->lpVtbl->put_AreDefaultContextMenusEnabled(s,FALSE);
        s->lpVtbl->put_AreHostObjectsAllowed(s,FALSE);
        s->lpVtbl->put_IsStatusBarEnabled(s,FALSE);
        s->lpVtbl->Release(s);
    }
    EventRegistrationToken token;
    if(FAILED(view->lpVtbl->add_NavigationStarting(view,&on_navigation,&token)) ||
       FAILED(view->lpVtbl->add_NewWindowRequested(view,&on_popup,&token)) ||
       FAILED(view->lpVtbl->add_WebMessageReceived(view,&on_message,&token))){dash_fallback();return S_OK;}
    resize_dashboard();
    b->lpVtbl->put_IsVisible(b,IsWindowVisible(dash));
    first_document=1;
    DWORD n=0;const char *html=ui_resource(222,&n);
    wchar_t *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,(n+1)*sizeof(wchar_t));
    if(!doc || !html || !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,html,n,doc,n) ||
       FAILED(view->lpVtbl->NavigateToString(view,doc)))dash_fallback();
    if(doc)HeapFree(GetProcessHeap(),0,doc);
    return S_OK;
}
HANDLER(on_environment,ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,HRESULT,ICoreWebView2Environment*){
    (void)self;
    if(!web_failed && dash && (FAILED(a)||!b||FAILED(b->lpVtbl->CreateCoreWebView2Controller(b,dash,&on_controller))))dash_fallback();
    return S_OK;
}
#undef HANDLER
/* What a failed attempt left behind: a hidden window, perhaps a controller
   and its browser processes. Done here, at the next attempt, and not in
   dash_fallback, which can run inside a WebView2 callback. */
static void dash_teardown(void){
    ready61=0;first_document=0;dash_read=dash_write=0;
    if(ctl){ctl->lpVtbl->Close(ctl);ctl->lpVtbl->Release(ctl);ctl=NULL;}
    if(view){view->lpVtbl->Release(view);view=NULL;}
    if(dash){KillTimer(dash,2);DestroyWindow(dash);dash=NULL;}
}
static void dashboard_show(void){
    if(web_closed || !g_com_ready){runtime_notice();return;}
    if(web_failed){
        /* Try again each time the user asks: the runtime may have been
           installed since, or the first start was only slow. */
        dash_teardown();
        web_failed=0;
    }
    if(dash){
        dash_found=multi_detect(0);
        ShowWindow(dash,IsIconic(dash)?SW_RESTORE:SW_SHOW);SetForegroundWindow(dash);
        dash_sync(L"");return;
    }
    if(!load_web_loader()){dash_fallback();return;}
    typedef HRESULT (WINAPI *CreateEnvironment)(LPCWSTR,LPCWSTR,ICoreWebView2EnvironmentOptions*,ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*);
    CreateEnvironment create=(CreateEnvironment)(void*)GetProcAddress(loader,"CreateCoreWebView2EnvironmentWithOptions");
    wchar_t folder[MAX_PATH];
    if(!create || !path_join(folder,MAX_PATH,g_data_directory,L"\\",L"Dashboard")){dash_fallback();return;}
    WNDCLASSW c={0};c.lpfnWndProc=dash_proc;c.hInstance=g_instance;c.lpszClassName=L"KeySwitchFix.Dashboard.61";
    c.hIcon=LoadIconW(g_instance,MAKEINTRESOURCEW(IDI_APP));c.hCursor=LoadCursorW(NULL,IDC_ARROW);
    c.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    if(!RegisterClassW(&c) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS){dash_fallback();return;}
    RECT area;work_area_for(NULL,&area);
    int width=min(area.right-area.left,scale(1066)),height=min(area.bottom-area.top,scale(800));
    dash=CreateWindowExW(WS_EX_APPWINDOW,c.lpszClassName,L"KeySwitchFix " APP_VERSION,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        (area.right+area.left-width)/2,(area.bottom+area.top-height)/2,width,height,NULL,NULL,g_instance,NULL);
    if(!dash){dash_fallback();return;}
    BOOL dark=dash_dark;DwmSetWindowAttribute(dash,20,&dark,sizeof(dark));
#ifdef KSF_DASH_TEST
    SetWindowPos(dash,NULL,-20000,-20000,1050,780,SWP_NOACTIVATE|SWP_NOZORDER);
    ShowWindow(dash,SW_SHOWNOACTIVATE);
#else
    ShowWindow(dash,SW_SHOWNORMAL);SetForegroundWindow(dash);
#endif
    /* A cold start of the runtime on a slow disk can take most of a
       minute; giving up earlier reported a missing runtime that was there. */
    SetTimer(dash,2,60000,NULL);
    if(FAILED(create(NULL,folder,NULL,&on_environment)))dash_fallback();
}
static void dashboard_close(void){
    web_failed=web_closed=1;
    if(transfer.task){
        InterlockedExchange(&transfer.cancel,1);
        if(WaitForSingleObject(transfer.task,0)==WAIT_OBJECT_0)discard_download(&transfer);
        CloseHandle(transfer.task);transfer.task=NULL;
    }
    dash_teardown();
    if(loader){FreeLibrary(loader);loader=NULL;}
    drop_web_loader();
}

