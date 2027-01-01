/* The low-level hooks run on a separate message pump. Never wait for a
   dashboard, clipboard, file or COM operation on the UI thread. A key
   passed through during contention invalidates the current caret model. */
#ifndef KS_WIN32SIM
static HANDLE input_thread, input_ready;
static DWORD input_tid;
static int detached_input;
static volatile LONG missed_release;
static void resync_after_contention(void) {
    if (InterlockedExchange(&missed_release,0)) resync_modifiers();
    if (InterlockedExchange(&missed_input,0)) {
        /* Keys passed through unseen: a key-down swallowed before them may
           have lost its key-up, and must not swallow a later one. */
        ZeroMemory(g_suppressed_at,sizeof(g_suppressed_at));
        ++g_key_serial; ++g_click_serial;
        engine_reset_for_focus();
        g_word_untrusted=1;
        offered.pending=0;
        g_facts.computed_at=0;
        g_facts.settings_generation=0;
        resync_modifiers();
    }
}
static LRESULT CALLBACK on_key(int code,WPARAM wp,LPARAM lp) {
    if (code<0 || ((const KBDLLHOOKSTRUCT*)lp)->dwExtraInfo==INPUT_MARKER)
        return CallNextHookEx(NULL,code,wp,lp);
    int locked=TryEnterCriticalSection(&engine_lock);
    if (!locked && (wp==WM_KEYDOWN || wp==WM_SYSKEYDOWN)) {
        /* The UI thread holds the lock for a timer tick or a message: a
           few milliseconds. A key the engine must swallow (Tab, Esc or F8
           on a suggestion, Backspace for Undo) would otherwise reach the
           application. Wait briefly, far inside the hook time-out, before
           letting the key through untouched. */
        int attempt;
        for (attempt=0;attempt<4 && !locked;++attempt) {
            Sleep(1);
            locked=TryEnterCriticalSection(&engine_lock);
        }
    }
    if (!locked) {
        /* WM_HOTKEY can be dispatched before its key-up events. Releasing
           these keys does not move the caret. Never discard a real press. */
        DWORD vk=((const KBDLLHOOKSTRUCT*)lp)->vkCode;
        /* The hook is alive: the watchdog must not take a busy UI thread
           for a detached hook and reinstall it. */
        g_last_hook_tick=GetTickCount();
        if ((wp==WM_KEYUP || wp==WM_SYSKEYUP) &&
            (vk==VK_CONTROL || vk==VK_LCONTROL || vk==VK_RCONTROL ||
             vk==VK_LWIN || vk==VK_RWIN || vk=='X' || vk=='Z' || vk=='Y' || vk=='J' || vk=='U'))
            InterlockedExchange(&missed_release,1);
        else InterlockedExchange(&missed_input,1);
        return CallNextHookEx(NULL,code,wp,lp);
    }
    resync_after_contention();
    LRESULT result=keyboard_hook_proc(code,wp,lp);
    LeaveCriticalSection(&engine_lock);
    return result ? result : CallNextHookEx(NULL,code,wp,lp);
}
static LRESULT CALLBACK on_mouse(int code,WPARAM wp,LPARAM lp) {
    if (code<0) return CallNextHookEx(NULL,code,wp,lp);
    if (!TryEnterCriticalSection(&engine_lock)) {
        if (wp==WM_LBUTTONDOWN || wp==WM_RBUTTONDOWN || wp==WM_MBUTTONDOWN || wp==WM_XBUTTONDOWN)
            InterlockedExchange(&missed_input,1);
        return CallNextHookEx(NULL,code,wp,lp);
    }
    resync_after_contention();
    LRESULT result=mouse_hook_proc(code,wp,lp);
    LeaveCriticalSection(&engine_lock);
    return result ? result : CallNextHookEx(NULL,code,wp,lp);
}
#ifdef KS_PRIVATE_DESKTOP_TEST
static HDESK test_desktop;
#endif
static DWORD WINAPI pump_input(LPVOID unused) {
    MSG msg;
    (void)unused;
#ifdef KS_PRIVATE_DESKTOP_TEST
    if (!SetThreadDesktop(test_desktop)) {SetEvent(input_ready);return 1;}
#endif
    PeekMessageW(&msg,NULL,0,0,PM_NOREMOVE);
    g_keyboard_hook=SetWindowsHookExW(WH_KEYBOARD_LL,on_key,g_instance,0);
    g_mouse_hook=SetWindowsHookExW(WH_MOUSE_LL,on_mouse,g_instance,0);
    SetEvent(input_ready);
    while (GetMessageW(&msg,NULL,0,0)>0) {
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    if (g_keyboard_hook && !UnhookWindowsHookEx(g_keyboard_hook) && GetLastError()==ERROR_INVALID_HOOK_HANDLE)
        detached_input=1;
    if (g_mouse_hook && !UnhookWindowsHookEx(g_mouse_hook) && GetLastError()==ERROR_INVALID_HOOK_HANDLE)
        detached_input=1;
    return 0;
}
static void stop_input(void) {
    if (!input_thread) return;
    PostThreadMessageW(input_tid,WM_QUIT,0,0);
    WaitForSingleObject(input_thread,INFINITE);
    CloseHandle(input_thread);
    input_thread=NULL;g_keyboard_hook=g_mouse_hook=NULL;
}
static int install_hooks(void) {
    detached_input=0;
    stop_input();
    input_ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    if (input_ready) {
        input_thread=CreateThread(NULL,0,pump_input,NULL,0,&input_tid);
        if (input_thread) WaitForSingleObject(input_ready,INFINITE);
        CloseHandle(input_ready);
    }
    g_last_hook_tick=g_last_keyboard_tick=g_last_mouse_tick=GetTickCount();
    clear_word();clear_history();g_undo.valid=0;
    return detached_input;
}
static void CALLBACK focus_event_proc(HWINEVENTHOOK h,DWORD event,HWND w,LONG obj,
                                      LONG child,DWORD tid,DWORD tick) {
    lock_engine();
    process_focus_event(h,event,w,obj,child,tid,tick);
    unlock_engine();
}
#else
#define focus_event_proc process_focus_event
#endif
