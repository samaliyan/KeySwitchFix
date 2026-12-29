/* Exercise Win32 without reading the user's clipboard or listening to their desktop.
   Only exercise the clipboard on a private noninteractive station. Never switch the input desktop. */
#define KS_PRIVATE_DESKTOP_TEST 1
#define WinMain application_entry
#include "../src/app.c"
#undef WinMain
#define VERIFY(x) do { if(!(x)) {fprintf(stderr,"FAIL line %d: %s (%lu)\n",__LINE__,#x,GetLastError());return 1;} }while(0)
int main(void) {
    wchar_t station[64],name[128];
    swprintf(station,64,L"KSF-Private-%lu",GetCurrentProcessId());
    HWINSTA private_station=CreateWindowStationW(station,0,WINSTA_ACCESSCLIPBOARD|WINSTA_CREATEDESKTOP|WINSTA_READATTRIBUTES|WINSTA_ACCESSGLOBALATOMS|WINSTA_ENUMDESKTOPS,NULL);
    int own=0;
    if (private_station) {
        FreeConsole();
        VERIFY(SetProcessWindowStation(private_station));
        VERIFY(GetUserObjectInformationW(GetProcessWindowStation(),UOI_NAME,name,sizeof(name),NULL) &&
               !wcscmp(station,name));
        USEROBJECTFLAGS flags={0};
        VERIFY(GetUserObjectInformationW(private_station,UOI_FLAGS,&flags,sizeof(flags),NULL) &&
               !(flags.dwFlags&WSF_VISIBLE));
        own=1;
    }
    HDESK desktop=CreateDesktopW(station,NULL,NULL,0,GENERIC_ALL,NULL);
    VERIFY(desktop && SetThreadDesktop(desktop));
    VERIFY(GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,name,sizeof(name),NULL) &&
           !wcscmp(station,name));
    g_instance=GetModuleHandleW(NULL);
    InitializeCriticalSection(&engine_lock);
    g_window=CreateWindowExW(0,L"EDIT",L"",0,0,0,300,30,NULL,NULL,g_instance,NULL);
    VERIFY(g_window);
    wcscpy(g_settings.language_first,L"en");wcscpy(g_settings.language_second,L"fa");
    VERIFY(apply_language_pair());
    test_desktop=desktop;
    EnterCriticalSection(&engine_lock);
    install_hooks();
    VERIFY(g_keyboard_hook && g_mouse_hook && input_tid!=GetCurrentThreadId());
    VERIFY(GetThreadDesktop(input_tid)!=NULL);
    for(int n=0;n<5;++n){install_hooks();VERIFY(g_keyboard_hook && g_mouse_hook);}
    stop_input();
    LeaveCriticalSection(&engine_lock);
    puts("PASS private Win32 desktop, native keyboard/mouse hook registration, restart and shutdown");
    DWORD seq=0;
    CLIPBOARD_SNAPSHOT saved={0};
    if (own) {
    seq=GetClipboardSequenceNumber();
    VERIFY(clipboard_set_text(L"Clipboard sentinel",&seq));
    clipboard_snapshot_take(&saved);
    VERIFY(saved.valid && !saved.partial && saved.count);
    }
    const char *html="<html><head><meta charset=\"utf-8\"></head><body><!--StartFragment--><table><tr><td><b>sghl</b></td></tr></table><!--EndFragment--></body></html>";
    const char *fmt="Version:1.0\r\nStartHTML:%010u\r\nEndHTML:%010u\r\nStartFragment:%010u\r\nEndFragment:%010u\r\n";
    char block[1000];
    unsigned h=(unsigned)snprintf(block,sizeof(block),fmt,0u,0u,0u,0u);
    snprintf(block,sizeof(block),fmt,h,h+(unsigned)strlen(html),h+(unsigned)(strstr(html,"<table>")-html),
             h+(unsigned)(strstr(html,"<!--EndFragment")-html));
    strcat(block,html);
    VERIFY(!reformat_html(block,L"other",L"سلام"));
    VERIFY(!reformat_html("StartHTML:9999999999",L"a",L"b"));
    rich.formatted=1;rich.html=_strdup(block);rich.plain=_wcsdup(L"sghl");
    wchar_t selection[20]=L"sghl";KS_SLOT target=KS_SLOT_NONE;
    VERIFY(convert_text_layout(selection,&target) && target==KS_SLOT_B && !wcscmp(selection,L"سلام"));
    if (own) {
    seq=GetClipboardSequenceNumber();
    VERIFY(clipboard_set_text(selection,&seq));
    rich_release(&rich);
    VERIFY(begin_render(1));
    VERIFY(WaitForSingleObject(clip_job.thread,5000)==WAIT_OBJECT_0);
    CloseHandle(clip_job.thread);
    VERIFY(clip_job.text && !wcscmp(clip_job.text,L"سلام"));
    } else {
        reading_rich.html=reformat_html(rich.html,rich.plain,selection);
        rich_release(&rich);
    }
    VERIFY(reading_rich.html && strstr(reading_rich.html,"<b>سلام</b>"));
    size_t start,end;
    VERIFY(html_number(reading_rich.html,"StartHTML:",&start) && html_number(reading_rich.html,"EndHTML:",&end));
    VERIFY(end==strlen(reading_rich.html));
    FILE *f=fopen("dist/converted.html","wb");VERIFY(f);
    VERIFY(fwrite(reading_rich.html+start,1,end-start,f)==end-start);fclose(f);
    rich_release(&reading_rich);
    puts("PASS native translation and formatted CF_HTML bytes");
    if (!own) {puts("SKIP system clipboard (private station unavailable)");return 0;}
    HeapFree(GetProcessHeap(),0,clip_job.text);
    VERIFY(clipboard_snapshot_restore(&saved,seq)==1);
    wchar_t *readback=clipboard_text_copy();
    VERIFY(readback && !wcscmp(readback,L"Clipboard sentinel"));
    HeapFree(GetProcessHeap(),0,readback);clipboard_snapshot_free(&saved);
    puts("PASS native clipboard read/write, UTF-8 formatting, worker and restoration");
    DestroyWindow(g_window);DeleteCriticalSection(&engine_lock);
    return 0;
}
