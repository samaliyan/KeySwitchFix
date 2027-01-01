/* Never advance an IME's state in a keyboard hook. Selection commands work
   on committed text. Treat unrecognized composition as opaque. */
/* ImmIsIME can report TRUE for ordinary layouts on TSF-enabled systems.
   Only legacy IME handles/files identify an entire layout as composing.
   Handle TSF packet and process keys separately in the hook. */
static UINT (WINAPI *ime_file)(HKL,LPWSTR,UINT);
static void init_composition(void){
    static HMODULE lib;
    if(!lib)lib=LoadLibraryExW(L"imm32.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(lib)ime_file=(UINT (WINAPI *)(HKL,LPWSTR,UINT))(void *)GetProcAddress(lib,"ImmGetIMEFileNameW");
}
static int composition_layout(HKL layout){
    static HKL last;
    static int result;
    if(!layout)return 0;
    if(((ULONG_PTR)layout&0xf0000000u)==0xe0000000u)return 1;
    if(layout!=last){
        wchar_t file[MAX_PATH];
        result=ime_file && ime_file(layout,file,MAX_PATH)>0;
        last=layout;
    }
    return result;
}
static wchar_t spacing_mark(wchar_t c){
    static const wchar_t from[]=L"\x0060´^~¯˘˙¨˚˝ˇ¸˛΄ˆ˜";
    static const wchar_t to[]={0x300,0x301,0x302,0x303,0x304,0x306,0x307,
        0x308,0x30a,0x30b,0x30c,0x327,0x328,0x301,0x302,0x303};
    if(c>=0x300 && c<=0x36f)return c;
    const wchar_t *p=c?wcschr(from,c):NULL;
    return p?to[p-from]:0;
}
static wchar_t combine_mark(wchar_t base,wchar_t mark){
    wchar_t pair[]={base,mark},out[4];
    if(!base || !mark || FoldStringW(MAP_PRECOMPOSED,pair,2,out,4)!=1)return 0;
    return out[0];
}
static int combining_unit(wchar_t c){
    return (c>=0x300 && c<=0x36f) || (c>=0x1ab0 && c<=0x1aff) ||
           (c>=0x1dc0 && c<=0x1dff) || (c>=0xfe20 && c<=0xfe2f);
}

/* WinEvents arrive on the message-loop thread. Never attach to a foreign
   input queue or query the contents of the composition. */
static HWINEVENTHOOK ime_hook;
static HWND ime_owner,ime_popup;
static DWORD ime_thread;
static int ime_active(HWND foreground){
    if(!ime_owner)return 0;
    if(!IsWindow(ime_popup) || GetWindowThreadProcessId(ime_owner,NULL)!=ime_thread){
        ime_owner=ime_popup=NULL;
        return 0;
    }
    return foreground==ime_owner;
}
static void ime_event_locked(DWORD event,HWND window,DWORD thread);
/* A WinEvent callback runs inside GetMessage, outside the window procedure:
   it must take the engine lock itself, like focus_event_proc. */
static void CALLBACK ime_event(HWINEVENTHOOK hook,DWORD event,HWND window,
        LONG object,LONG child,DWORD thread,DWORD when){
    (void)hook;(void)object;(void)child;(void)when;
    if(!window)return;
#ifndef KS_WIN32SIM
    lock_engine();
    ime_event_locked(event,window,thread);
    unlock_engine();
#else
    ime_event_locked(event,window,thread);
#endif
}
static void ime_event_locked(DWORD event,HWND window,DWORD thread){
    if(event==EVENT_OBJECT_IME_HIDE){
        if(window!=ime_popup)return;
        ime_owner=ime_popup=NULL;
    }else{
        HWND fg=GetForegroundWindow();
        DWORD pid=0,owner_pid=0;
        if(!fg || !IsWindow(window))return;
        DWORD owner=GetWindowThreadProcessId(fg,&owner_pid);
        GetWindowThreadProcessId(window,&pid);
        if(!owner || (thread!=owner && pid!=owner_pid && GetAncestor(window,GA_ROOTOWNER)!=fg))return;
        if(ime_owner==fg && ime_popup==window)return;
        ime_owner=fg;ime_popup=window;ime_thread=owner;
    }
    ++g_key_serial;
    offered.pending=0;
    if(g_engine_depth){
        g_engine_interrupted=g_engine_key_interrupted=1;
    }else{
        engine_reset_for_focus();
        g_word_untrusted=1;
    }
}
