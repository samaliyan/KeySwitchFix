/* Fixed members only. No executable, language pack, startup registration,
   clipboard data or learned history is accepted in a settings snapshot. */
#include <shlobj.h>
static const wchar_t *profile_members[]={L"settings.ini",L"preferences-v5.txt",
    L"languages-v6.ini",L"personal-dictionary.txt",L"snippets.txt"};
enum { MEMBER_COUNT=5 };
static wchar_t restore_source[MAX_PATH];

static int profile_copy(const wchar_t *source,const wchar_t *to,int *mask){
    *mask=0;
    for(int i=0;i<MEMBER_COUNT;i++){
        wchar_t a[MAX_PATH],b[MAX_PATH];
        WIN32_FILE_ATTRIBUTE_DATA attr;
        if(!path_join(a,MAX_PATH,source,L"\\",profile_members[i]) ||
           !path_join(b,MAX_PATH,to,L"\\",profile_members[i]))return 0;
        if(!GetFileAttributesExW(a,GetFileExInfoStandard,&attr)){
            if(GetLastError()!=ERROR_FILE_NOT_FOUND)return 0;
            continue;
        }
        if((attr.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) ||
           attr.nFileSizeHigh || attr.nFileSizeLow>16u*1024*1024 || !CopyFileW(a,b,TRUE))return 0;
        *mask|=1<<i;
    }
    return 1;
}
static int snapshot(const wchar_t *source,const wchar_t *root,wchar_t *folder,int *mask){
    GUID id;wchar_t name[64]=L"KeySwitchFix-";
    if(FAILED(CoCreateGuid(&id)) || !StringFromGUID2(&id,name+13,48) ||
       !path_join(folder,MAX_PATH,root,L"\\",name) || !CreateDirectoryW(folder,NULL))return 0;
    return profile_copy(source,folder,mask);
}
static int stage_restore(const wchar_t *folder){
    wchar_t stage[MAX_PATH];
    int mask=0;
    if(!snapshot(folder,g_data_directory,stage,&mask) || !mask)return 0;
    wcscpy(restore_source,stage);
    return 1;
}
static int apply_restore(void){
    wchar_t old[MAX_PATH],dst[MAX_PATH],src[MAX_PATH];
    int prior=0,changed=0;
    if(!snapshot(g_data_directory,g_data_directory,old,&prior))return 0;
    for(int i=0;i<MEMBER_COUNT;i++){
        if(!path_join(src,MAX_PATH,restore_source,L"\\",profile_members[i]) ||
           !path_join(dst,MAX_PATH,g_data_directory,L"\\",profile_members[i]))break;
        if(GetFileAttributesW(src)==INVALID_FILE_ATTRIBUTES){
            if(GetLastError()!=ERROR_FILE_NOT_FOUND)break;
        }else{
            if(!MoveFileExW(src,dst,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))break;
            changed|=1<<i;
        }
        if(i==MEMBER_COUNT-1){RemoveDirectoryW(restore_source);return changed!=0;}
    }
    for(int i=0;i<MEMBER_COUNT;i++)if(changed&(1<<i)){
        path_join(dst,MAX_PATH,g_data_directory,L"\\",profile_members[i]);
        if(prior&(1<<i)){
            path_join(src,MAX_PATH,old,L"\\",profile_members[i]);
            CopyFileW(src,dst,FALSE);
        }else DeleteFileW(dst);
    }
    return 0;
}
static void profile_dialog(int restore){
    if(!g_paths_ok || g_cleanup_step || transfer.task || g_modal_active)return;
    BROWSEINFOW info={0};
    info.hwndOwner=dash;
    info.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
    info.lpszTitle=restore?L"KeySwitchFix · Import":L"KeySwitchFix · Export";
    g_modal_active=1;
    LPITEMIDLIST id=SHBrowseForFolderW(&info);
    wchar_t path[MAX_PATH],folder[MAX_PATH],message[640];
    int ok=1,mask=0;
    if(id){
        ok=SHGetPathFromIDListW(id,path);
        CoTaskMemFree(id);
        if(ok && restore){
            swprintf(message,640,L"%ls\n\n%ls",path,ui_index==1?
                L"تنظیمات، واژه‌نامه و میانبرهای موجود در این پوشه جایگزین شوند؟ برنامه بسته می‌شود. فقط از پوشهٔ مورد اعتماد استفاده کنید.":
                L"Replace matching preferences, dictionary and snippets from this trusted folder? KeySwitchFix will exit. Open it again to use the restored settings.");
            if(MessageBoxW(dash,message,L"KeySwitchFix",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES){
                ok=stage_restore(path);
                if(ok)PostMessageW(g_window,WM_APP_EXIT,0,0);
            }
        }else if(ok){
            ok=snapshot(g_data_directory,path,folder,&mask) && mask;
            if(ok)MessageBoxW(dash,folder,L"KeySwitchFix",MB_OK);
        }
        if(!ok)MessageBoxW(dash,TR(L"Settings could not be saved."),L"KeySwitchFix",MB_ICONWARNING);
    }
    g_modal_active=0;
}
