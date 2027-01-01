/* Native integration. Unique disk tree, real .lnk files, no shell registration.
   Registry calls in the installer see only the private test key. */
#define COBJMACROS
#include <windows.h>
#include <stdio.h>
static HKEY isolated;
static HKEY user_root(void) { return HKEY_CURRENT_USER; }
#undef HKEY_CURRENT_USER
#define HKEY_CURRENT_USER isolated
static WORD test_locale;
static WORD test_ui_language(void){return test_locale;}
#define GetUserDefaultUILanguage test_ui_language
#define WinMain setup_entry
#include "../src/installer.c"
#undef WinMain
#define CHECK(x) do {if (!(x)) {fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);return 1;}}while(0)
static int exercise(void) {
    wchar_t cwd[MAX_PATH],root[MAX_PATH],pack[MAX_PATH];
    CHECK(GetCurrentDirectoryW(MAX_PATH,cwd)>0 && wcslen(cwd)<150);
    swprintf(root,MAX_PATH,L"%ls\\dist\\installation-%lu-%lu",cwd,GetCurrentProcessId(),GetTickCount());
    CHECK(CreateDirectoryW(root,NULL));
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",root));
    CHECK(SetEnvironmentVariableW(L"TEMP",root) && SetEnvironmentVariableW(L"TMP",root));
    DWORD count=GetTempPathW(MAX_PATH,pack);
    CHECK(count && count<MAX_PATH && wcsncmp(root,pack,wcslen(root))==0 && pack[wcslen(root)]==L'\\');
    build_paths();
    CHECK(g_paths_ok && wcsncmp(root,g_install_directory,wcslen(root))==0 &&
          wcsncmp(root,g_data_directory,wcslen(root))==0);
    swprintf(g_desktop_shortcut,MAX_PATH,L"%ls\\test-desktop.lnk",root);
    swprintf(g_start_menu_shortcut,MAX_PATH,L"%ls\\test-menu.lnk",root);
    g_instance=GetModuleHandleW(NULL);g_silent_install=1;
    if(!GetEnvironmentVariableW(L"KSF_HOTKEY_TEST",NULL,0)){
        wchar_t ini[MAX_PATH];
        CHECK(CreateDirectoryW(g_data_directory,NULL) || GetLastError()==ERROR_ALREADY_EXISTS);
        CHECK(ks_path_join(ini,MAX_PATH,g_data_directory,L"\\",L"languages-v6.ini"));
        for(int dark=0;dark<2;dark++)for(int i=0;i<LANG_COUNT;i++){
            CHECK(WritePrivateProfileStringW(L"Manager",L"Dark",dark?L"1":L"0",ini));
            test_locale=locales[i].id;
            HWND dlg=CreateDialogParamW(g_instance,MAKEINTRESOURCEW(IDD_INSTALLER),NULL,installer_dialog_proc,0);
            wchar_t caption[128];
            CHECK(dlg && setup_language()==i);
            CHECK(native_contrast || native_dark==dark);
            CHECK(setup_heading);
            HDC screen=GetDC(dlg),mem=CreateCompatibleDC(screen);
            RECT area;GetClientRect(dlg,&area);
            HBITMAP image=CreateCompatibleBitmap(screen,area.right,area.bottom);
            HGDIOBJ prev=SelectObject(mem,image);
            SendMessageW(dlg,WM_PRINT,(WPARAM)mem,PRF_CLIENT|PRF_CHILDREN|PRF_ERASEBKGND);
            CHECK(native_contrast || GetPixel(mem,4,4)==PAPER);
            SelectObject(mem,prev);DeleteObject(image);DeleteDC(mem);ReleaseDC(dlg,screen);
            GetDlgItemTextW(dlg,IDC_INSTALL,caption,128);
            CHECK(!wcscmp(caption,locales[i].label[9]));
            CHECK(!!(GetWindowLongPtrW(dlg,GWL_EXSTYLE)&WS_EX_LAYOUTRTL)==locales[i].rtl);
            CHECK(*SETUP_LABEL(22,L"") && *SETUP_LABEL(23,L""));
            DestroyWindow(dlg);
        }
        CHECK(DeleteFileW(ini));
        puts("PASS 30 Setup dialog languages, direction and uninstall prompts");
    }
    test_locale=0x0409;
#ifdef KSF_BASE
    wchar_t previous[MAX_PATH];
    DWORD old_length=GetEnvironmentVariableW(L"KSF_BASE_FIXTURE",previous,MAX_PATH);
    if(old_length){
        CHECK(old_length<MAX_PATH);
        g_instance=LoadLibraryExW(previous,NULL,LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE|LOAD_LIBRARY_AS_IMAGE_RESOURCE);
        CHECK(g_instance);
    }
#endif
    CHECK(perform_install(NULL,0));
    CHECK(g_shortcuts_created && !*g_install_problems);
    swprintf(pack,MAX_PATH,L"%ls\\de.kslang",g_languages_directory);
#ifdef KSF_BASE
    CHECK(GetFileAttributesW(pack)==INVALID_FILE_ATTRIBUTES);
    CHECK(GetFileAttributesW(g_app_path)!=INVALID_FILE_ATTRIBUTES);
    CHECK(CreateDirectoryW(g_languages_directory,NULL) || GetLastError()==ERROR_ALREADY_EXISTS);
    CHECK(CopyFileW(L"dist\\languages\\de.kslang",pack,TRUE));
    if(old_length){
        FreeLibrary(g_instance);
        g_instance=GetModuleHandleW(NULL);
        CHECK(GetFileAttributesW(g_app_path)!=INVALID_FILE_ATTRIBUTES);
    }
    CHECK(WritePrivateProfileStringW(L"Test",L"Sentinel",L"17",g_settings_path));
    CHECK(perform_install(NULL,startup_default()) && !*g_install_problems);
    CHECK(GetPrivateProfileIntW(L"Test",L"Sentinel",0,g_settings_path)==17);
    CHECK(GetFileAttributesW(pack)!=INVALID_FILE_ATTRIBUTES);
    puts("PASS Base upgrade preserved settings and installed languages");
    CHECK(perform_uninstall(1,0));
    puts("PASS base installation without language files, shortcuts and removal");
    return 0;
#endif
    CHECK(GetFileAttributesW(pack)!=INVALID_FILE_ATTRIBUTES);
    CHECK(GetFileAttributesW(g_app_path)!=INVALID_FILE_ATTRIBUTES);
    CHECK(GetFileAttributesW(g_uninstaller_path)!=INVALID_FILE_ATTRIBUTES);
    puts("PASS native installation including shortcuts and packs");
    if (GetEnvironmentVariableW(L"KSF_HOTKEY_TEST",NULL,0)) {
        CHECK(WritePrivateProfileStringW(L"General",L"StartWithWindows",L"0",g_settings_path));
        printf("ROOT installation-%lu-",GetCurrentProcessId());
        const wchar_t *part=wcsrchr(root,L'-');
        CHECK(part!=NULL);
        printf("%ls\n",part+1);
        return 0;
    }
    HWND picker=CreateDialogParamW(g_instance,MAKEINTRESOURCEW(909),NULL,choose_packs,0);
    CHECK(picker && SendDlgItemMessageW(picker,910,LB_GETCOUNT,0,0)==28);
    DestroyWindow(picker);
    selected_packs=1u<<5;
    CHECK(install_language_packs() && GetFileAttributesW(pack)!=INVALID_FILE_ATTRIBUTES);
    wchar_t other[MAX_PATH];swprintf(other,MAX_PATH,L"%ls\\fr.kslang",g_languages_directory);
    CHECK(GetFileAttributesW(other)==INVALID_FILE_ATTRIBUTES);
    selected_packs=~0u;
    CHECK(install_language_packs() && GetFileAttributesW(other)!=INVALID_FILE_ATTRIBUTES);
    puts("PASS selective German install and restoring offline languages");
    CHECK(WritePrivateProfileStringW(L"Test",L"Sentinel",L"17",g_settings_path));
    CHECK(perform_install(NULL,0) && !*g_install_problems);
    CHECK(GetPrivateProfileIntW(L"Test",L"Sentinel",0,g_settings_path)==17);
    puts("PASS native upgrade preserved settings");
    CHECK(perform_uninstall(1,0));
    CHECK(GetFileAttributesW(g_app_path)==INVALID_FILE_ATTRIBUTES &&
          GetFileAttributesW(pack)==INVALID_FILE_ATTRIBUTES &&
          GetFileAttributesW(g_desktop_shortcut)==INVALID_FILE_ATTRIBUTES &&
          GetFileAttributesW(g_start_menu_shortcut)==INVALID_FILE_ATTRIBUTES &&
          GetFileAttributesW(g_uninstaller_path)==INVALID_FILE_ATTRIBUTES);
    CHECK(GetPrivateProfileIntW(L"Test",L"Sentinel",0,g_settings_path)==17);
    puts("PASS native uninstall and retention");
    CHECK(perform_install(NULL,0) && perform_uninstall(1,1));
    CHECK(GetFileAttributesW(g_settings_path)==INVALID_FILE_ATTRIBUTES);
    puts("PASS reinstall and purge in isolated tree");
    return 0;
}
int main(void) {
    wchar_t key[128]; DWORD disposition;
    swprintf(key,128,L"Software\\KeySwitchFixNativeTest-%lu-%lu",GetCurrentProcessId(),GetTickCount());
    CHECK(RegCreateKeyExW(user_root(),key,0,NULL,0,KEY_ALL_ACCESS,NULL,&isolated,&disposition)==ERROR_SUCCESS);
    CHECK(disposition==REG_CREATED_NEW_KEY);
    int rc=exercise();
    RegCloseKey(isolated);
    CHECK(RegDeleteTreeW(user_root(),key)==ERROR_SUCCESS);
    return rc;
}
