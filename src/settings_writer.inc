/* A single writer serializes immutable snapshots. Only the most recent
   pending version matters. No hook-owned fields are read while writing. */
#define WM_SETTINGS_FAILED (WM_APP + 46)
static int write_settings_snapshot(const SETTINGS *cfg) {
    wchar_t number[16];
    int ok=1;
    /* Names in the excluded-apps list may use any alphabet (4.4). */
    ks_ensure_unicode_ini(g_settings_path);
    swprintf(number, 16, L"%d", cfg->enabled);
    ok &= WritePrivateProfileStringW(L"General", L"Enabled", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->sensitivity);
    ok &= WritePrivateProfileStringW(L"General", L"Sensitivity", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->language_mode);
    ok &= WritePrivateProfileStringW(L"General", L"LanguageMode", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->start_with_windows);
    ok &= WritePrivateProfileStringW(L"General", L"StartWithWindows", number, g_settings_path);
    ok &= WritePrivateProfileStringW(L"General", L"ExcludedProcesses", cfg->excluded, g_settings_path);
    swprintf(number, 16, L"%d", cfg->spelling);
    ok &= WritePrivateProfileStringW(L"Spelling", L"Level", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->spelling_last_level);
    ok &= WritePrivateProfileStringW(L"Spelling", L"LastLevel", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->personal_dictionary);
    ok &= WritePrivateProfileStringW(L"Spelling", L"PersonalDictionary", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->digits);
    ok &= WritePrivateProfileStringW(L"Typing", L"Digits", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->punctuation);
    ok &= WritePrivateProfileStringW(L"Typing", L"Punctuation", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->persian_letters);
    ok &= WritePrivateProfileStringW(L"Typing", L"PersianLetters", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->auto_capitalize);
    ok &= WritePrivateProfileStringW(L"Typing", L"Capitalize", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->snippets);
    ok &= WritePrivateProfileStringW(L"Typing", L"Snippets", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->learn_writing);
    ok &= WritePrivateProfileStringW(L"Memory", L"LearnWriting", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->vocab_it);
    ok &= WritePrivateProfileStringW(L"Vocabulary", L"IT", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->boundary_only);
    ok &= WritePrivateProfileStringW(L"General", L"EndOfWordOnly", number, g_settings_path);
    swprintf(number, 16, L"%d", cfg->check_updates);
    ok &= WritePrivateProfileStringW(L"General", L"CheckUpdates", number, g_settings_path);
    ok &= WritePrivateProfileStringW(L"Languages", L"First", cfg->language_first, g_settings_path);
    ok &= WritePrivateProfileStringW(L"Languages", L"Second", cfg->language_second, g_settings_path);
    return ok;
}
#ifndef KS_WIN32SIM
static SRWLOCK settings_lock=SRWLOCK_INIT;
static HANDLE settings_worker;
static int queued_save;
static SETTINGS queued_settings;
static DWORD WINAPI save_loop(LPVOID context) {
    HWND owner=(HWND)context;
    for (;;) {
        SETTINGS copy;
        AcquireSRWLockExclusive(&settings_lock);
        if (!queued_save) {
            CloseHandle(settings_worker);
            settings_worker=NULL;
            ReleaseSRWLockExclusive(&settings_lock);
            return 0;
        }
        copy=queued_settings;queued_save=0;
        ReleaseSRWLockExclusive(&settings_lock);
        if (!write_settings_snapshot(&copy)) PostMessageW(owner,WM_SETTINGS_FAILED,0,0);
    }
}
static void drain_settings(void) {
    HANDLE done=NULL;
    AcquireSRWLockExclusive(&settings_lock);
    if (settings_worker) DuplicateHandle(GetCurrentProcess(),settings_worker,GetCurrentProcess(),&done,
                                         SYNCHRONIZE,FALSE,0);
    ReleaseSRWLockExclusive(&settings_lock);
    if (done) {WaitForSingleObject(done,INFINITE);CloseHandle(done);}
}
#endif
static int save_settings(void) {
    ++g_settings_generation;
    g_startup_registry_failed=!update_startup_registry();
    if (!g_settings_path[0]) return 0;
#ifndef KS_WIN32SIM
    AcquireSRWLockExclusive(&settings_lock);
    queued_settings=g_settings;queued_save=1;
    if (!settings_worker) settings_worker=CreateThread(NULL,0,save_loop,g_window,0,NULL);
    if (settings_worker) {
        ReleaseSRWLockExclusive(&settings_lock);
        return 1;
    }
    queued_save=0;
    ReleaseSRWLockExclusive(&settings_lock);
#endif
    return write_settings_snapshot(&g_settings);
}
