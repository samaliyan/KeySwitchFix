/* Language data is offline. Never interpret a dashboard message as a
   path. Only replace the validated locale in the program's pack folder. */
static int pack_path(int id,wchar_t *folder,wchar_t *path){
    wchar_t file[MAX_PATH],name[32];
    DWORD n=GetModuleFileNameW(NULL,file,MAX_PATH);
    if(!n || n>=MAX_PATH || id<2 || id>=LANG_COUNT)return 0;
    const LANGUAGE_CHOICE *active=find_language_choice(locales[id].code);
    if(active && active->path[0])safe_copy(file,MAX_PATH,active->path);
    wchar_t *end=wcsrchr(file,L'\\');
    if(!end)return 0;
    *end=0;
    swprintf(name,32,L"%ls.kslang",locales[id].code);
    if(active && active->path[0]){
        safe_copy(folder,MAX_PATH,file);
        return path_join(path,MAX_PATH,folder,L"\\",name);
    }
    return path_join(folder,MAX_PATH,file,L"\\",L"languages") &&
           path_join(path,MAX_PATH,folder,L"\\",name);
}
static int change_pack(int id,int remove,const wchar_t *file){
    wchar_t folder[MAX_PATH],path[MAX_PATH],temp[MAX_PATH];
    if(!pack_path(id,folder,path) || language_list_open())return 0;
    if(remove){
        if(!wcscmp(locales[id].code,g_settings.language_first) ||
           !wcscmp(locales[id].code,g_settings.language_second) || (configured&LBITS(id)))return 0;
        for(int i=0;i<set_count;i++)if(sets[i].mask&LBITS(id))return 0;
        return DeleteFileW(path);
    }
    DWORD n=0;
    BYTE *data=read_binary_file(file,0,1,LANGUAGE_PACK_LIMIT,&n);
    if(!data)return 0;
    KS_LANG_PACK pack;
    wchar_t code[8];
    int valid=ks_pack_parse(data,n,&pack) && pack.edit_data;
    if(valid){pack_code(&pack,code);valid=!wcscmp(code,locales[id].code);}
    wchar_t suffix[64];
    swprintf(suffix,64,L".installing-%lu-%lu",GetCurrentProcessId(),GetTickCount());
    if(valid && (CreateDirectoryW(folder,NULL) || GetLastError()==ERROR_ALREADY_EXISTS) &&
       path_join(temp,MAX_PATH,path,L"",suffix)){
        HANDLE h=CreateFileW(temp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(h!=INVALID_HANDLE_VALUE){
            DWORD written=0;
            int ok=WriteFile(h,data,n,&written,NULL) && written==n && FlushFileBuffers(h);
            CloseHandle(h);
            HeapFree(GetProcessHeap(),0,data);
            if(ok && MoveFileExW(temp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return 1;
            DeleteFileW(temp);return 0;
        }
    }
    HeapFree(GetProcessHeap(),0,data);return 0;
}
static int manage_pack(int id,int remove){
    if(id<2 || id>=LANG_COUNT)return 0;
    wchar_t file[MAX_PATH]={0};
    if(remove){
        if(MessageBoxW(dash,locales[id].label[0],L"KeySwitchFix · − .kslang",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return -1;
    }else{
        OPENFILENAMEW f={0};f.lStructSize=sizeof(f);f.hwndOwner=dash;
        f.lpstrFilter=L"KeySwitchFix (*.kslang)\0*.kslang\0";
        f.lpstrFile=file;f.nMaxFile=MAX_PATH;f.lpstrTitle=locales[id].label[0];
        f.Flags=OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
        if(!GetOpenFileNameW(&f))return -1;
    }
    lock_engine();
    int result=change_pack(id,remove,file);
    if(result){
        apply_language_pair();multi_load();dash_found=multi_detect(0);
    }
    unlock_engine();
    return result;
}
