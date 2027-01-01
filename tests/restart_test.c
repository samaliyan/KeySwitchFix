/* Portable restart test. Only a noninteractive probe can be installed
   by this test, inside its own fresh temporary directory. */
#define WinMain unused_app_entry
#include "../src/app.c"
#undef WinMain
int main(int argc,char **argv){
    wchar_t exe[MAX_PATH];
    if(!GetModuleFileNameW(NULL,exe,MAX_PATH) ||
       !wcsstr(exe,L"\\dist\\ksf-probe-") || !wcsstr(exe,L"\\probe.exe") ||
       GetFileAttributesW(L"fixture.flag")==INVALID_FILE_ATTRIBUTES)return 2;
    if(argc==3 && !strcmp(argv[1],"--ksf-restart")){
        DWORD pid=(DWORD)strtoul(argv[2],NULL,10);
        HANDLE parent=OpenProcess(SYNCHRONIZE,FALSE,pid);
        if(parent){
            if(WaitForSingleObject(parent,10000)!=WAIT_OBJECT_0)return 3;
            CloseHandle(parent);
        }
        FILE *s=fopen("restarted.txt","w");
        if(!s)return 4;
        fprintf(s,"%lu",pid);fclose(s);return 0;
    }
    DOWNLOAD d={0};
    if(argc!=1 || !GetFullPathNameW(L"fixture.exe",MAX_PATH,d.file,NULL))return 5;
    HMODULE m=LoadLibraryExW(d.file,NULL,LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE|LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if(!m)return 6;
    HRSRC res=FindResourceW(m,MAKEINTRESOURCEW(IDR_APP_BINARY),RT_RCDATA);
    DWORD size=res?SizeofResource(m,res):0;
    const BYTE *data=res?LockResource(LoadResource(m,res)):NULL;
    DWORD original_size=0;
    BYTE *original=read_binary_file(exe,0,1,96000000,&original_size);
    if(!original || !data || size!=original_size || memcmp(original,data,size))return 7;
    FreeLibrary(m);HeapFree(GetProcessHeap(),0,original);
    return portable_refresh(&d,exe)?0:8;
}
