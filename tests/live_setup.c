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
        for(int i=0;i<LANG_COUNT;i++){
            test_locale=locales[i].id;
            HWND dlg=CreateDialogParamW(g_instance,MAKEINTRESOURCEW(IDD_INSTALLER),NULL,installer_dialog_proc,0);
            wchar_t caption[128];
            CHECK(dlg && setup_language()==i);
            GetDlgItemTextW(dlg,IDC_INSTALL,caption,128);
            CHECK(!wcscmp(caption,locales[i].label[9]));
            CHECK(!!(GetWindowLongPtrW(dlg,GWL_EXSTYLE)&WS_EX_LAYOUTRTL)==locales[i].rtl);
            CHECK(*SETUP_LABEL(22,L"") && *SETUP_LABEL(23,L""));
            DestroyWindow(dlg);
        }
        puts("PASS 30 Setup dialog languages, direction and uninstall prompts");
    }
    test_locale=0x0409;
    CHECK(perform_install(NULL,0));
    CHECK(g_shortcuts_created && !*g_install_problems);
    swprintf(pack,MAX_PATH,L"%ls\\de.kslang",g_languages_directory);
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
