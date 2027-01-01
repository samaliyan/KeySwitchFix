/* Test real file replacement in a disposable tree. Never start the
   installed application or alter its settings. Intercept only process launch. */
#include <windows.h>
#include <wchar.h>
#include <stdio.h>
static int launch_mode;
static BOOL WINAPI capture_launch(LPCWSTR path,LPWSTR command,LPSECURITY_ATTRIBUTES a,
    LPSECURITY_ATTRIBUTES b,BOOL inherit,DWORD flags,LPVOID env,LPCWSTR cwd,LPSTARTUPINFOW si,
    LPPROCESS_INFORMATION pi){
    if(!launch_mode)return CreateProcessW(path,command,a,b,inherit,flags,env,cwd,si,pi);
    if(launch_mode==1 || (launch_mode==2 && !wcsstr(command,L"--ksf-restart ")) ||
       (launch_mode==3 && !wcsstr(command,L" /silent")))return FALSE;
    pi->hThread=CreateEventW(NULL,FALSE,FALSE,NULL);
    pi->hProcess=CreateEventW(NULL,FALSE,FALSE,NULL);
    return TRUE;
}
#define CreateProcessW capture_launch
#define WinMain test_main
#include "../src/app.c"
#undef WinMain
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d error %lu\n",__LINE__,GetLastError());return 1;}}while(0)
int main(void){
    wchar_t root[MAX_PATH],self[MAX_PATH],folder[MAX_PATH],installed[MAX_PATH];
    CHECK(GetCurrentDirectoryW(MAX_PATH,root)<MAX_PATH);
    CHECK(GetModuleFileNameW(NULL,self,MAX_PATH)<MAX_PATH);
    CHECK(wcsstr(self,L"\\Programs\\KeySwitchFix\\KeySwitchFix.exe"));
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",root) && installed_copy(self));
    CHECK(GetFileAttributesW(L"test-only.flag")!=INVALID_FILE_ATTRIBUTES);
    wchar_t profile[MAX_PATH],backup[MAX_PATH],sample[MAX_PATH];
    CHECK(path_join(profile,MAX_PATH,root,L"\\",L"test-profile") && CreateDirectoryW(profile,NULL));
    CHECK(path_join(sample,MAX_PATH,profile,L"\\",L"settings.ini"));
    CHECK(CopyFileW(L"test-only.flag",sample,TRUE));
    int present=0;
    CHECK(snapshot(profile,root,backup,&present) && present==1);
    wcscpy(g_data_directory,profile);
    CHECK(stage_restore(backup));
    CHECK(DeleteFileW(sample) && apply_restore() && GetFileAttributesW(sample)!=INVALID_FILE_ATTRIBUTES);
    g_data_directory[0]=0;
    puts("PASS isolated dashboard backup and restore");
    char json[64000];
    FILE *f=fopen("release.json","rb");CHECK(f);
    size_t n=fread(json,1,sizeof(json)-1,f);json[n]=0;fclose(f);
    DOWNLOAD d={0};
    CHECK(release_item(json,L"KeySwitchFix-Base.exe",&d.item));
    CHECK(!wcscmp(d.item.tag,L"v99.1.2"));
    CHECK(!release_item("{\"tag_name\":\"v2.0\",\"assets\":[]}",L"de.zip",&offer));
    CHECK(!release_item(json,L"../../bad",&offer));
    CHECK(path_join(d.file,MAX_PATH,root,L"\\",d.item.name));
    wcscpy(d.directory,root);
    launch_mode=3;
    CHECK(install_new_version(&d));
    d.item.digest[0]^=1;CHECK(!install_new_version(&d));d.item.digest[0]^=1;
    wcscpy(d.item.tag,L"v1.0");CHECK(!install_new_version(&d));
    wcscpy(d.item.tag,L"v99.1.2");
    CHECK(CopyFileW(L"test-only.flag",L"portable.exe",TRUE));
    launch_mode=1;CHECK(!portable_refresh(&d,L"portable.exe"));
    CHECK(GetFileAttributesW(L"portable.exe")!=INVALID_FILE_ATTRIBUTES);
    launch_mode=2;
    HANDLE lock=verified_file(&d);CHECK(lock!=INVALID_HANDLE_VALUE);
    CHECK(portable_refresh(&d,L"portable.exe"));CloseHandle(lock);
    puts("PASS upgrade command, hash rejection, downgrade rejection, portable rollback and replacement");
    launch_mode=0;
    ZeroMemory(&d,sizeof(d));
    for(int i=2;i<LANG_COUNT;i++){
        wchar_t name[32];
        swprintf(name,32,L"%ls.zip",locales[i].code);
        DOWNLOAD pack={0};pack.locale=i;
        CHECK(release_item(json,name,&pack.item));
        CHECK(path_join(pack.file,MAX_PATH,root,L"\\",name));
        wcscpy(pack.directory,root);
        HANDLE h=verified_file(&pack);
        CHECK(h!=INVALID_HANDLE_VALUE && unpack_language(&pack));CloseHandle(h);
        CHECK(change_pack(i,0,pack.pack));
        CHECK(change_pack(i,0,pack.pack));
        CHECK(pack_path(i,folder,installed));
        CHECK(GetFileAttributesW(installed)!=INVALID_FILE_ATTRIBUTES);
        safe_copy(d.local[i],MAX_PATH,installed);
        CHECK(pack_catalog(&d,json)==NET_CURRENT);
        CHECK((d.current & LBITS(i)) && !(d.available & LBITS(i)));
        *d.local[i]=0;
        CHECK(change_pack(i,1,NULL));
        CHECK(GetFileAttributesW(installed)==INVALID_FILE_ATTRIBUTES);
        printf("PASS %ls\n",locales[i].code);
    }
    return 0;
}
