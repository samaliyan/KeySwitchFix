/* Test bridge for an explicitly authorized desktop run. No hooks installed. */
#define WinMain app_entry
#include "../src/app.c"
#undef WinMain
static CLIPBOARD_SNAPSHOT original;
static DWORD seq;
static int changed;
__declspec(dllexport) int start_test(void) {
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        (LPCWSTR)&original,&g_instance)) return 0;
    g_window=CreateWindowExW(0,L"STATIC",L"",0,0,0,1,1,HWND_MESSAGE,NULL,g_instance,NULL);
    wcscpy(g_settings.language_first,L"en");wcscpy(g_settings.language_second,L"fa");
    if (!g_window || !apply_language_pair()) return 0;
    clipboard_snapshot_take(&original);
    seq=original.sequence;
    return original.valid && !original.partial && seq==GetClipboardSequenceNumber();
}
__declspec(dllexport) int convert_test(int rtf) {
    if (!original.valid || original.partial || seq!=GetClipboardSequenceNumber()) return 0;
    rich.formatted=1;rich.plain=_wcsdup(L"sghl");
    if (rtf) rich.rtf=_strdup("{\\rtf1\\ansi\\uc1\\b sghl}");
    else {
        const char *html="<html><body><!--StartFragment--><b>sghl</b><!--EndFragment--></body></html>";
        const char *fmt="Version:1.0\r\nStartHTML:%010u\r\nEndHTML:%010u\r\nStartFragment:%010u\r\nEndFragment:%010u\r\n";
        char block[512];
        unsigned h=(unsigned)snprintf(block,sizeof(block),fmt,0u,0u,0u,0u);
        snprintf(block,sizeof(block),fmt,h,h+(unsigned)strlen(html),h+(unsigned)(strstr(html,"<b>")-html),
                 h+(unsigned)(strstr(html,"<!--EndFragment")-html));
        strcat(block,html);rich.html=_strdup(block);
    }
    changed=1;
    int ok=clipboard_set_text(L"sghl",&seq);
    rich_release(&rich);
    if (!ok) return 2;
    if (!begin_render(1) || WaitForSingleObject(clip_job.thread,5000)!=WAIT_OBJECT_0) return 3;
    CloseHandle(clip_job.thread);
    wchar_t *text=clip_job.text;
    ZeroMemory(&clip_job,sizeof(clip_job));
    rich=reading_rich;memset(&reading_rich,0,sizeof(reading_rich));
    KS_SLOT target=KS_SLOT_NONE;
    wchar_t selection[64]=L"sghl";
    ok=text && !wcscmp(text,selection) && rich.formatted && convert_text_layout(selection,&target)
       && target==KS_SLOT_B && !wcscmp(selection,L"سلام");
    if (text) HeapFree(GetProcessHeap(),0,text);
    if (!ok) return 4;
    ok=clipboard_set_text(selection,&seq);
    rich_release(&rich);
    return ok?1:5;
}
__declspec(dllexport) int restore_test(void) {
    if (!changed) return 1;
    if (GetClipboardSequenceNumber()!=seq) {
        if (GetClipboardOwner()!=g_window) return 2;
        seq=GetClipboardSequenceNumber();
    }
    if (clipboard_snapshot_restore(&original,seq)!=1) return 0;
    CLIPBOARD_SNAPSHOT check={0};
    for (int attempt=0;attempt<5;++attempt) {
        clipboard_snapshot_take(&check);
        if (check.valid && !check.partial) break;
        Sleep(40);
    }
    int ok=check.valid && !check.partial;
    for (int i=0;i<original.count;i++) {
        int found=0;
        for (int j=0;j<check.count;j++) if (original.format[i]==check.format[j] &&
            check.size[j]>=original.size[i] && !memcmp(original.data[i],check.data[j],original.size[i])) found=1;
        if (!found) ok=0;
    }
    clipboard_snapshot_free(&check);clipboard_snapshot_free(&original);
    changed=0;
    return ok?1:3;
}

__declspec(dllexport) int from_selection(void) {
    if (!original.valid || original.partial || seq==GetClipboardSequenceNumber()) return 0;
    HWND owner=GetClipboardOwner();
    if (!begin_render(1) || WaitForSingleObject(clip_job.thread,5000)!=WAIT_OBJECT_0) return 3;
    CloseHandle(clip_job.thread);
    wchar_t *text=clip_job.text;
    ZeroMemory(&clip_job,sizeof(clip_job));
    rich=reading_rich;memset(&reading_rich,0,sizeof(reading_rich));
    if (!text || owner!=GetClipboardOwner() ||
        (wcscmp(text,L"sghl") && wcscmp(text,L"sghl\r\n") && wcscmp(text,L"sghl\n"))) return 4;
    seq=GetClipboardSequenceNumber();changed=1;
    KS_SLOT target=KS_SLOT_NONE;
    wchar_t selection[64];
    wcscpy(selection,text);HeapFree(GetProcessHeap(),0,text);
    int ok=convert_text_layout(selection,&target) && target==KS_SLOT_B && !wcsncmp(selection,L"سلام",4);
    if (!ok) return 5;
    if (rich.html) {
        size_t a,b;
        if (html_number(rich.html,"StartFragment:",&a) && html_number(rich.html,"EndFragment:",&b) &&
            b<=strlen(rich.html) && a<b) {
            int inside=0;unsigned spaces=0,letters=0;
            for (size_t z=a;z<b;z++) {
                if(rich.html[z]=='<') inside=1;
                if(!inside) {if(strchr(" \r\n\t",rich.html[z])) spaces++;else letters++;}
                if(rich.html[z]=='>') inside=0;
            }
            printf("HTML text units %u whitespace %u plain %zu\n",letters,spaces,wcslen(selection));
        }
    }
    ok=clipboard_set_text(selection,&seq);
    rich_release(&rich);
    return ok?1:6;
}
