/* Real Windows resources and isolated storage. Never starts WinMain or a hook. */
#define WinMain unused_entry
#include "../src/app.c"
#undef WinMain
#define CHECK(condition) do {if (!(condition)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#condition);return 1;}} while(0)
int main(void) {
    wchar_t cwd[MAX_PATH],value[128];
    HWND dlg;
    g_instance=GetModuleHandleW(NULL);
    char *converted=reformat_rtf("{\\rtf1\\ansi\\b sghl}",L"sghl",L"سلام");
    CHECK(converted && strstr(converted,"\\b"));
    char *roundtrip=reformat_rtf(converted,L"سلام",L"sghl");
    CHECK(roundtrip);
    free(converted);free(roundtrip);
    CHECK(!reformat_rtf("{\\rtf1\\ansi\\b sghl}",L"nope",L"سلام"));
    CHECK(!reformat_rtf("{\\rtf1\\object sghl}",L"sghl",L"سلام"));
    converted=reformat_rtf("{\\rtf1\\ansi\\b sghl\\par test}",L"sghl\r\ntest",L"سلام!\r\nt est");
    CHECK(converted);
    roundtrip=reformat_rtf(converted,L"سلام!\nt est",L"سلام\nx");
    CHECK(roundtrip);free(converted);free(roundtrip);
    char long_rtf[5100]="{\\rtf1\\ansi ";
    wchar_t long_word[5001];
    size_t off=strlen(long_rtf);
    memset(long_rtf+off,'a',5000);strcpy(long_rtf+off+5000,"}");
    wmemset(long_word,L'a',5000);long_word[5000]=0;
    converted=reformat_rtf(long_rtf,long_word,long_word);CHECK(converted);free(converted);
    {
        const char *header="StartHTML:%010u\r\nEndHTML:%010u\r\nStartFragment:%010u\r\nEndFragment:%010u\r\n";
        char html[512];const char *body="<b>first\r\n  second\r\nthird</b>";
        unsigned start=(unsigned)snprintf(html,512,header,0,0,0,0),end=start+(unsigned)strlen(body);
        snprintf(html,512,header,start,end,start,end);strcat(html,body);
        char *fixed=reformat_html(html,L"first second third",L"FIRST SECOND THIRD");
        CHECK(fixed && strstr(fixed,"<b>FIRST SECOND THIRD</b>"));free(fixed);
        CHECK(!reformat_html(html,L"first xsecond third",L"FIRST SECOND THIRD"));
    }
    {
        const char *fmt="StartHTML:%010u\r\nEndHTML:%010u\r\nStartFragment:%010u\r\nEndFragment:%010u\r\n";
        char html[1024];
        const char *body="<a href=\"https://example.org/\"><b>x&lt;&gt;&quot;&#39;&amp;&nbsp;👩‍💻&#x1f600;&#128512;&NotEqualTilde;</b></a>";
        unsigned start=(unsigned)snprintf(html,sizeof(html),fmt,0,0,0,0),stop=start+(unsigned)strlen(body);
        snprintf(html,sizeof(html),fmt,start,stop,start,stop);strcat(html,body);
        const wchar_t *before=L"x<>\"'& 👩‍💻😀😀\u2242\u0338";
        const wchar_t *after=L"X<>\"'& 👩‍💻😀😀\u2242\u0338";
        char *fixed=reformat_html(html,before,after);
        CHECK(fixed && strstr(fixed,"<a href=\"https://example.org/\"><b>X") && strstr(fixed,"👩‍💻😀😀"));
        char *back=reformat_html(fixed,after,before);CHECK(back);free(back);free(fixed);
        wchar_t units[5];size_t bytes;
        CHECK(!html_units("&#xD800;",8,units,&bytes));
        CHECK(!html_units("&#1114112;",10,units,&bytes));
        CHECK(!html_units("\xf0\x9f",2,units,&bytes));
        CHECK(!reformat_html(html,L"wrong",after));
    }
    puts("RTF conversion, reverse conversion and rejection checks passed.");
    CHECK(GetCurrentDirectoryW(MAX_PATH,cwd)>0);
    CHECK(path_join(g_data_directory,MAX_PATH,cwd,L"\\",L"dist\\v5-test"));
    CHECK(CreateDirectoryW(g_data_directory,NULL) || GetLastError()==ERROR_ALREADY_EXISTS);
    CHECK(path_join(g_settings_path,MAX_PATH,g_data_directory,L"\\",L"test.ini"));
    CHECK(path_join(g_personal_dictionary_path,MAX_PATH,g_data_directory,L"\\",L"words.txt"));
    g_settings.personal_dictionary=1;
    studio_load();
    profile_count=0;
    dlg=CreateDialogParamW(g_instance,MAKEINTRESOURCEW(580),NULL,studio_proc,0);
    CHECK(dlg && !IsWindowVisible(dlg));
    for (int id=601;id<=616;++id) CHECK(GetDlgItem(dlg,id));
    for (int id=620;id<=627;++id) CHECK(GetDlgItem(dlg,id));
    CHECK(SendDlgItemMessageW(dlg,612,CB_GETCOUNT,0,0)==5);
    SetDlgItemTextW(dlg,610,L"demo.exe");
    SendDlgItemMessageW(dlg,611,CB_SETCURSEL,1,0);
    SendDlgItemMessageW(dlg,612,CB_SETCURSEL,3,0);
    profile_action(dlg,0);
    CHECK(profile_count==1);
    suggest_mode=1;selection_direction=2;CHECK(studio_save());
    profile_count=0;suggest_mode=0;selection_direction=0;studio_load();
    CHECK(profile_count==1 && suggest_mode && selection_direction==2);
    select_profile(L"DEMO.exe");
    CHECK(active_profile.layout==1 && profile_spell()==2);
    SetDlgItemTextW(dlg,620,L"ÄPFEL");word_action(dlg,622);
    CHECK(ks_vocab_trusted(&g_personal_vocabulary,L"äpfel"));
    ks_ignore_list_add(&g_spelling_ignore,L"Äpfel");
    CHECK(forget_kept_word(L"ÄPFEL") && !g_spelling_ignore.count);
    SetDlgItemTextW(dlg,620,L"کلید");word_action(dlg,622);
    load_personal_dictionary();
    CHECK(ks_vocab_trusted(&g_personal_vocabulary,L"کلید"));
    CHECK(!forget_kept_word(L"absent"));
    CHECK(write_text_file(g_personal_dictionary_path,L"alpha\n123456789012345678901234567890123\n"));
    load_personal_dictionary();
    CHECK(dictionary_overflow && !save_personal_dictionary());
    wchar_t *unchanged=read_text_file(g_personal_dictionary_path,NULL);
    CHECK(unchanged && wcsstr(unchanged,L"123456789012345678901234567890123"));
    HeapFree(GetProcessHeap(),0,unchanged);
    CHECK(write_text_file(g_personal_dictionary_path,L""));
    load_personal_dictionary();
    for (int i=0;i<KS_VOCAB_CAPACITY;++i) {
        swprintf(value,128,L"word%d",i);CHECK(stage_word(value));
    }
    wcscpy(value,L"overflow");
    CHECK(!stage_word(value) && ks_vocab_trusted(&g_personal_vocabulary,L"word0"));
    CHECK(GetDlgItem(dlg,631) && SendDlgItemMessageW(dlg,631,CB_GETCOUNT,0,0)==4);
    convert_choice=2;CHECK(studio_save());convert_choice=0;profile_count=0;studio_load();
    CHECK(convert_key()=='J');
    convert_choice=0;CHECK(studio_save());
    for (int i=0;i<100;++i) {
        AcquireSRWLockExclusive(&settings_lock);
        queued_settings.enabled=i;queued_save=1;
        if (!settings_worker) settings_worker=CreateThread(NULL,0,save_loop,NULL,0,NULL);
        CHECK(settings_worker);
        ReleaseSRWLockExclusive(&settings_lock);
    }
    drain_settings();
    CHECK(GetPrivateProfileStringW(L"General",L"Enabled",L"",value,128,g_settings_path));
    CHECK(!wcscmp(value,L"99"));
    CHECK(!clipboard_format_copyable(CF_BITMAP) && !clipboard_format_copyable(CF_PRIVATEFIRST));
    CHECK(clipboard_format_copyable(CF_UNICODETEXT));
    CHECK(GetDlgItem(dlg,632));
    CHECK(path_join(feedback_path,MAX_PATH,g_data_directory,L"\\",L"decisions.bin"));
    persist_feedback=1;
    CHECK(ks_feedback(&adaptive,L"writer.exe",L"سلام",-12)==-12 && feedback_file(0));
    memset(&adaptive,0,sizeof(adaptive));
    CHECK(feedback_file(1) && ks_feedback(&adaptive,L"writer.exe",L"سلام",0)==-12);
    persist_feedback=0;CHECK(feedback_file(0));
    CHECK(GetFileAttributesW(feedback_path)==INVALID_FILE_ATTRIBUTES);
    puts("DPAPI roundtrip and deletion passed.");
    CHECK(DestroyWindow(dlg));
    puts("Windows V5 dialog, profile, dictionary and concurrent storage tests passed.");
    return 0;
}
