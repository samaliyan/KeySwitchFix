/* The same native WebView2 host, without an input hook or tray. */
#define KSF_DASH_TEST
#define WinMain app_entry
#include "../src/app.c"
#undef WinMain
int main(void){
    DisableProcessWindowsGhosting();
    InitializeCriticalSection(&engine_lock);
    g_instance=GetModuleHandleW(NULL);
    g_com_ready=SUCCEEDED(CoInitializeEx(NULL,COINIT_APARTMENTTHREADED));
    InitCommonControls();
    if(!GetCurrentDirectoryW(MAX_PATH,g_data_directory))return 2;
    wcscpy(g_settings.language_first,L"en");wcscpy(g_settings.language_second,L"fa");
    if(!apply_language_pair())return 2;
    g_window=CreateWindowExW(0,L"STATIC",L"",WS_POPUP,0,0,840,540,NULL,NULL,g_instance,NULL);
    if(!g_window)return 2;
    create_ui(g_window);
    multi_load();dash_init();
    dashboard_show();
    DWORD start=GetTickCount();
    MSG ev;
    int extended=getenv("KSF_UI_SOAK")!=NULL;
    while(extended || GetTickCount()-start<30000){
        while(PeekMessageW(&ev,NULL,0,0,PM_REMOVE)){TranslateMessage(&ev);DispatchMessageW(&ev);}
        if(extended && GetFileAttributesW(L"done.signal")!=INVALID_FILE_ATTRIBUTES)break;
        if(extended && GetTickCount()-start>14400000)return 4;
        if(!extended && ready61){puts("PASS WebView2 ready");break;}
        Sleep(20);
    }
    /* Closing the controller clears ready61. Record it before shutdown. */
    int initialized=ready61;
    dashboard_close();destroy_ui(g_window);DestroyWindow(g_window);
    CoUninitialize();
    return !initialized;
}
