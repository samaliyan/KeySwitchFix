static void manager_select(HWND w,unsigned mask) {
    for(int i=0;i<LANG_COUNT;i++)SendDlgItemMessageW(w,852,LB_SETSEL,!!(mask&LBITS(i)),i);
}
static INT_PTR CALLBACK manager_proc(HWND w,UINT m,WPARAM p,LPARAM l) {
    (void)l;
    const wchar_t *const *t=locales[ui_index].label;
#ifndef KS_WIN32SIM
    if(m==WM_INITDIALOG)native_palette(w,native_dark);
    INT_PTR surface=native_dialog(w,m,p,l,IDOK);
    if(surface)return surface;
#endif
    if(m==WM_INITDIALOG){
        if(!language_list_open())scan_languages();
        if(locales[ui_index].rtl)SetWindowLongPtrW(w,GWL_EXSTYLE,GetWindowLongPtrW(w,GWL_EXSTYLE)|WS_EX_LAYOUTRTL);
        SetWindowTextW(w,t[1]);
        SetDlgItemTextW(w,853,t[2]);SetDlgItemTextW(w,854,t[7]);SetDlgItemTextW(w,856,t[3]);
        SetDlgItemTextW(w,857,t[4]);SetDlgItemTextW(w,858,t[8]);
        SetDlgItemTextW(w,IDOK,t[5]);SetDlgItemTextW(w,IDCANCEL,t[6]);
        SendDlgItemMessageW(w,855,EM_SETLIMITTEXT,127,0);
        SendDlgItemMessageW(w,855,0x1501,0,(LPARAM)L"example.exe");
        SendDlgItemMessageW(w,851,CB_ADDSTRING,0,(LPARAM)t[15]);
        unsigned found=multi_detect(0);
        for(int i=0;i<LANG_COUNT;i++){
            wchar_t line[160];
            SendDlgItemMessageW(w,851,CB_ADDSTRING,0,(LPARAM)locales[i].label[0]);
            swprintf(line,160,L"%ls  (%ls)     %ls",locales[i].label[0],locales[i].code,
                t[(found&LBITS(i)) && (i<2 || find_language_choice(locales[i].code))?18:19]);
            SendDlgItemMessageW(w,852,LB_ADDSTRING,0,(LPARAM)line);
        }
        SendDlgItemMessageW(w,851,CB_SETCURSEL,GetPrivateProfileIntW(L"Manager",L"UI",0,multi_path),0);
        CheckDlgButton(w,858,spell_extra?BST_CHECKED:BST_UNCHECKED);
        manager_select(w,configured);return TRUE;
    }
    if(m!=WM_COMMAND)return FALSE;
    wchar_t app[128],value[32];GetDlgItemTextW(w,855,app,128);
    switch(LOWORD(p)){
    case 855:if(HIWORD(p)==EN_CHANGE)manager_select(w,multi_for(app));return TRUE;
    case 857:manager_select(w,multi_detect(0));return TRUE;
    case IDCANCEL:EndDialog(w,0);return TRUE;
    case IDOK:{
        unsigned mask=0;
        for(int i=0;i<LANG_COUNT;i++)if(SendDlgItemMessageW(w,852,LB_GETSEL,i,0)>0)mask|=LBITS(i);
        size_t n=wcslen(app);
        if(n && (n<=4 || _wcsicmp(app+n-4,L".exe") || wcspbrk(app,L"=[]\\/;\r\n") || app[0]==' ')){
            MessageBoxW(w,L"example.exe",t[7],MB_ICONWARNING);return TRUE;
        }
        unsigned enabled=mask&multi_detect(0);
        if(mask && !(enabled&(enabled-1))){
            MessageBoxW(w,TR(L"Select at least two available Windows keyboards, or clear all to restore the previous pair or default."),t[3],MB_ICONWARNING);return TRUE;
        }
        CreateDirectoryW(g_data_directory,NULL);ks_ensure_unicode_ini(multi_path);
        swprintf(value,32,L"%u",mask);
        int ok=WritePrivateProfileStringW(n?L"Apps":L"Manager",n?app:L"Mask",mask?value:NULL,multi_path);
        swprintf(value,32,L"%d",(int)SendDlgItemMessageW(w,851,CB_GETCURSEL,0,0));
        ok=ok && WritePrivateProfileStringW(L"Manager",L"UI",value,multi_path) &&
           WritePrivateProfileStringW(L"Manager",L"Spell",IsDlgButtonChecked(w,858)==BST_CHECKED?L"1":L"0",multi_path);
        multi_load();
        if(!ok || (mask && (multi_for(app)!=mask || (enabled&available)!=enabled))){
            MessageBoxW(w,TR(L"Check settings folder and language packs."),t[1],MB_ICONWARNING);return TRUE;
        }
        EndDialog(w,1);return TRUE;
    }}
    return FALSE;
}
