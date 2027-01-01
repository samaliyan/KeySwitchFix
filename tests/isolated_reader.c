/* Real helper process and timeout with synthetic data. No system clipboard. */
#include <windows.h>
#include <stdio.h>
static HANDLE test_data(UINT format){
    (void)format;
    if(getenv("KSF_STALL_TEST"))Sleep(15000);
    const wchar_t sample[]=L"KSF 🧑‍💻 <code>";
    HGLOBAL h=GlobalAlloc(GMEM_MOVEABLE,sizeof(sample));
    memcpy(GlobalLock(h),sample,sizeof(sample));GlobalUnlock(h);return h;
}
static int opens;
static BOOL fake_open(HWND owner){(void)owner;opens++;return TRUE;}
static BOOL fake_close(void){return TRUE;}
static BOOL fake_available(UINT fmt){return fmt==CF_UNICODETEXT;}
static UINT fake_enum(UINT format){return format?0:CF_UNICODETEXT;}
static BOOL fake_empty(void){abort();}
#define OpenClipboard fake_open
#define CloseClipboard fake_close
#define EmptyClipboard fake_empty
#define IsClipboardFormatAvailable fake_available
#define GetClipboardData test_data
#define EnumClipboardFormats fake_enum
#define GetClipboardSequenceNumber() 99u
#define CountClipboardFormats() 1
#define WinMain ksf_entry
#include "../src/app.c"
#undef WinMain
#define EXPECT(x) do{if(!(x)){printf("FAIL line %d (%lu)\n",__LINE__,GetLastError());return 1;}}while(0)
int main(int argc,char **argv){
    if(argc==4 && !strcmp(argv[1],"--ksf-clip")){
        char args[96];snprintf(args,sizeof(args),"--ksf-clip %s %s",argv[2],argv[3]);
        return ksf_entry(GetModuleHandleW(NULL),NULL,args,0);
    }
    g_instance=GetModuleHandleW(NULL);
    g_window=CreateWindowW(L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,NULL,g_instance,NULL);
    EXPECT(g_window);
    EXPECT(begin_render(1));
    EXPECT(WaitForSingleObject(clip_job.thread,5000)==WAIT_OBJECT_0);
    EXPECT(clip_job.text && !wcscmp(clip_job.text,L"KSF 🧑‍💻 <code>"));
    CloseHandle(clip_job.thread);HeapFree(GetProcessHeap(),0,clip_job.text);ZeroMemory(&clip_job,sizeof(clip_job));
    puts("PASS independent clipboard Unicode read");
    EXPECT(begin_render(0));
    EXPECT(WaitForSingleObject(clip_job.thread,5000)==WAIT_OBJECT_0);
    EXPECT(clip_job.snapshot.valid && !clip_job.snapshot.partial && clip_job.snapshot.count);
    EXPECT(clipboard_snapshot_restore(&clip_job.snapshot,98));
    CloseHandle(clip_job.thread);clipboard_snapshot_free(&clip_job.snapshot);ZeroMemory(&clip_job,sizeof(clip_job));
    puts("PASS newer clipboard preserved");
    EXPECT(SetEnvironmentVariableW(L"KSF_STALL_TEST",L"yes"));
    for(int stage=0;stage<2;stage++){
        DWORD start=GetTickCount();
        EXPECT(begin_render(stage));
        EXPECT(WaitForSingleObject(clip_job.thread,5500)==WAIT_OBJECT_0);
        EXPECT(clip_job.timeout && GetTickCount()-start>=READ_TIMEOUT_MS);
        continue_selection_cleanup();
        EXPECT(g_cleanup_step==(stage?4:0));finish_selection_cleanup();
        printf("PASS stalled owner and recovery stage %d in %lu ms\n",stage,GetTickCount()-start);
    }
    EXPECT(SetEnvironmentVariableW(L"KSF_STALL_TEST",NULL));
    EXPECT(begin_render(1));
    EXPECT(WaitForSingleObject(clip_job.thread,5000)==WAIT_OBJECT_0 && clip_job.text);
    CloseHandle(clip_job.thread);HeapFree(GetProcessHeap(),0,clip_job.text);
    puts("PASS subsequent read");
    EXPECT(change_pack(5,0,L"dist\\languages\\de.kslang"));
    EXPECT(!change_pack(5,0,L"dist\\languages\\fr.kslang"));
    wchar_t path[MAX_PATH],folder[MAX_PATH];EXPECT(pack_path(5,folder,path));
    DWORD size;BYTE *data=read_binary_file(path,0,1,LANGUAGE_PACK_LIMIT,&size);
    KS_LANG_PACK pack;
    EXPECT(data && ks_pack_parse(data,size,&pack));data[size-1]^=1;
    EXPECT(!ks_pack_parse(data,size,&pack));
    EXPECT(change_pack(5,0,L"dist\\languages\\de.kslang"));
    configured=LBITS(5);EXPECT(!change_pack(5,1,NULL));configured=0;
    EXPECT(change_pack(5,1,NULL));
    puts("PASS import, wrong language, corruption, replacement, in-use guard and removal");
    return 0;
}
