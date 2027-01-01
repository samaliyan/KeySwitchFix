/* Isolated native layout test. Requires an idle interactive Windows desktop. */
#include <windows.h>
/* Capture generated input inside our isolated control only. */
static HWND sandbox_editor;
static UINT replay(UINT count,LPINPUT events,int size){
    if(!sandbox_editor || GetForegroundWindow()!=sandbox_editor || size!=sizeof(INPUT))return 0;
    for(UINT i=0;i<count;i++){
        KEYBDINPUT *k=&events[i].ki;
        if(k->dwFlags&KEYEVENTF_KEYUP)continue;
        SendMessageW(sandbox_editor,WM_CHAR,k->dwFlags&KEYEVENTF_UNICODE?k->wScan:k->wVk,1);
    }
    return count;
}
/* Only the test target doubles as a foreign editor. Production intentionally
   ignores its own windows. Keep this identity override local to the harness. */
static DWORD harness_pid(void){return sandbox_editor?0:GetCurrentProcessId();}
#define GetCurrentProcessId() harness_pid()
#define SendInput replay
#define WinMain app_entry
#define KSF_TEST_MANAGER
#include "../src/app.c"
#undef WinMain
#undef GetCurrentProcessId
static const wchar_t *samples[]={
 L"hello world people",L"سلام مردم ایران",L"العالم كتاب الناس",L"привет работа время",
 L"merhaba dünya insanlar",L"hallo menschen arbeit",L"bonjour monde travail",L"hola mundo trabajo",
 L"ciao mondo lavoro",L"mundo trabalho pessoas",L"wereld mensen werk",L"świat ludzie praca",
 L"привіт світ робота",L"κόσμος άνθρωποι και",L"שלום עולם עבודה",L"хора свят работа",
 L"lume oameni lucru",L"svět práce lidé",L"världen människor arbete",L"verden mennesker arbejde",
 L"verden mennesker arbeid",L"maailma ihmiset työ",L"világ emberek munka",L"људи свет посао",
 L"svijet ljudi posao",L"دنیا لوگ کام",L"azərbaycan şəhəri rayonu",L"հայաստան մարդիկ աշխարհ",
 L"საქართველო ქალაქი თბილისი",L"दुनिया लोग काम"};
static int spell_test(int id,const wchar_t *input,wchar_t *out){
    if(id>=2)return multi_spell(id,input,out);
    KS_SPELL_RESULT result={0};
    if(!ks_spell_correct(input,KS_SPELL_BALANCED,id?&g_persian_spelling:&g_english_spelling,
        &g_spelling_ignore,&result) || !result.should_correct)return 0;
    wcscpy(out,result.replacement);return 1;
}
#include <psapi.h>
static void sample_process_usage(DWORD elapsed,unsigned runs){
    PROCESS_MEMORY_COUNTERS_EX pm={0};FILETIME start,end,kernel,user;
    GetProcessTimes(GetCurrentProcess(),&start,&end,&kernel,&user);
    ULARGE_INTEGER k,u;memcpy(&k,&kernel,8);memcpy(&u,&user,8);
    if(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS *)&pm,sizeof(pm)))
        printf("PERF elapsed_ms=%lu runs=%u private_kib=%llu working_kib=%llu cpu_ms=%llu\n",elapsed,runs,
            (unsigned long long)pm.PrivateUsage/1024,(unsigned long long)pm.WorkingSetSize/1024,
            (unsigned long long)(k.QuadPart+u.QuadPart)/10000);
    fflush(stdout);
}
static int benchmark(const char *path,int stress){
    FILE *f=fopen(path,"rb");if(!f)return 1;
    char line[256];
    int tally[LANG_COUNT][10]={0};
    active_languages=available;
    while(fgets(line,sizeof(line),f)){
        wchar_t word[40],bad[40],alt[40],wrong[40];
        char *a=strchr(line,'\t'),*b=a?strchr(a+1,'\t'):NULL;
        int i=atoi(line);
        if(!a || !b || i<0 || i>=LANG_COUNT)return 1;
        *b++=0;b[strcspn(b,"\r\n")]=0;
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,a+1,-1,word,40) ||
           !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,b,-1,bad,40))return 1;
        /* Compare canonical Greek text while also testing raw casefolded input. */
        if(i==13 && word[wcslen(word)-1]==0x03c3){
            if(stress && !multi_rank(i,word))return 1;
            word[wcslen(word)-1]=0x03c2;
            if(bad[wcslen(bad)-1]==0x03c3)bad[wcslen(bad)-1]=0x03c2;
        }
        int *t=tally[i];t[0]++;
        t[1]+=multi_rank(i,word)>0;
        t[2]+=spell_test(i,word,alt);
        if(wcscmp(bad,word)){
            t[3]++;
            if(spell_test(i,bad,alt))t[wcscmp(alt,word)?5:4]++;
        }
        int src=i==3?0:3,rank;
        if(multi_read(i,src,word,wrong)){
            t[6]++;
            if(multi_best(src,wrong,alt,&rank)>=0 && rank>=2)t[wcscmp(alt,word)?8:7]++;
        }
        if(multi_best(i,word,alt,&rank)>=0 && rank>=2)t[9]++;
    }
    fclose(f);
    for(int i=0;i<LANG_COUNT;i++){
        int *t=tally[i];
        if(t[0]!=1000)return 1;
        printf("CORPUS %ls count=%d known=%d spellFP=%d mutated=%d fixed=%d wrongFix=%d mapped=%d restored=%d wrongLayout=%d layoutFP=%d\n",
            locales[i].code,t[0],t[1],t[2],t[3],t[4],t[5],t[6],t[7],t[8],t[9]);
    }
    if(!stress || getenv("KSF_SOAK") || getenv("KSF_SHORT"))return 0;
    DWORD start=GetTickCount(),last=start;unsigned runs=0;
    sample_process_usage(0,0);
    while(GetTickCount()-start<180000){
        for(int i=0;i<LANG_COUNT;i++){
            wchar_t word[64],out[64],wrong[64];int rank;
            wcscpy(word,samples[i]);*wcschr(word,L' ')=0;
            int src=i==3?0:3;
            if(multi_read(i,src,word,wrong))multi_best(src,wrong,out,&rank);
            wchar_t tmp=word[2];word[2]=word[1];word[1]=tmp;
            spell_test(i,word,out);
            runs++;
        }
        if(GetTickCount()-last>=30000){last=GetTickCount();sample_process_usage(last-start,runs);}
        Sleep(15);
    }
    sample_process_usage(GetTickCount()-start,runs);
    return 0;
}
#include <time.h>
#include "soak.inc"
#include "pairs.inc"
#include "quality.inc"
int main(int argc,char **argv){
    if(argc!=2)return 2;
    int offline=!strcmp(argv[1],"--cached-layouts");
    if(strcmp(argv[1],"--quality") && !offline && strcmp(argv[1],"--allow-desktop"))return 2;
    setvbuf(stdout,NULL,_IONBF,0);
    InitializeCriticalSection(&engine_lock);
    InitCommonControls();
    DisableProcessWindowsGhosting();
    g_instance=GetModuleHandleW(NULL);
    if (!load_bloom_resource(IDR_EN_BLOOM, &g_english_bloom) ||
        !load_bloom_resource(IDR_FA_BLOOM, &g_persian_bloom) ||
        !load_bloom_resource(IDR_EN_COMMON_BLOOM, &g_english_common_bloom) ||
        !load_bloom_resource(IDR_FA_COMMON_BLOOM, &g_persian_common_bloom) ||
        !load_bloom_resource(IDR_EN_FREQUENT_BLOOM, &g_english_frequent_bloom) ||
        !load_bloom_resource(IDR_FA_FREQUENT_BLOOM, &g_persian_frequent_bloom) ||
        !load_bloom_resource(IDR_EN_PREFIX_BLOOM, &g_english_prefix_bloom) ||
        !load_bloom_resource(IDR_FA_PREFIX_BLOOM, &g_persian_prefix_bloom) ||
        !load_bloom_resource(IDR_EN_COMMON_PREFIX, &g_english_common_prefix_bloom) ||
        !load_bloom_resource(IDR_FA_COMMON_PREFIX, &g_persian_common_prefix_bloom)) {
        return 2;
    }
    load_spelling_lexicons();
    wchar_t cwd[MAX_PATH],tmp[64];
    if(!GetCurrentDirectoryW(MAX_PATH,cwd))return 2;
    swprintf(tmp,64,L"dist\\v6-test-%lu-%lu",GetCurrentProcessId(),GetTickCount());
    if(!path_join(g_data_directory,MAX_PATH,cwd,L"\\",tmp) || !CreateDirectoryW(g_data_directory,NULL))return 2;
    wcscpy(g_settings.language_first,L"en");wcscpy(g_settings.language_second,L"fa");
    if(!apply_language_pair())return 2;
    multi_load();
    if(configured || set_count || borrowed)return 2;
    if(!strcmp(argv[1],"--quality")){
        multi_drop();int result=quality();
        multi_drop();release_language_pair();RemoveDirectoryW(g_data_directory);return result;
    }
    if(offline){
        FILE *map=fopen("dist/windows-v6.map","rb");if(!map)return 2;
        for(int i=0;i<LANG_COUNT;i++){
            LANGUAGE_RUNTIME *r=&inventory[i];
            if(fread(r->keys,sizeof(r->keys),1,map)!=1 || fread(r->dead,sizeof(r->dead),1,map)!=1 ||
                !load_language(locales[i].code,&r->slot))return 2;
            if(r->slot.pack_data)r->slot.profile=&r->slot.pack.profile;
            r->loaded=1;available|=LBITS(i);
        }
        fclose(map);configured=available;active_languages=available;
        int errors=getenv("KSF_PAIRS")?all_pairs():soak();
        multi_drop();release_language_pair();RemoveDirectoryW(g_data_directory);
        return errors;
    }
    HKL prior[128],added[30],initial=GetKeyboardLayout(0);
    int count=GetKeyboardLayoutList(128,prior),added_n=0,fail=0;
    HWND editor=CreateWindowExW(0,L"EDIT",L"KeySwitchFix • layout verification",
        WS_OVERLAPPEDWINDOW|WS_VISIBLE|ES_AUTOHSCROLL,80,80,580,105,NULL,NULL,g_instance,NULL);
    if(!editor || count<1)return 2;
    SetForegroundWindow(editor);SetFocus(editor);
    for(int i=0;i<LANG_COUNT;i++){
        wchar_t code[16];swprintf(code,16,L"%08x",i==7?0x040a:locales[i].id);
        HKL h=LoadKeyboardLayoutW(code,KLF_NOTELLSHELL);
        if(!h){printf("%ls load error %lu\n",locales[i].code,GetLastError());fail++;continue;}
        int own=1;
        for(int j=0;j<count;j++)if(h==prior[j])own=0;
        if(own)added[added_n++]=h;
        multi_map(i,h);
        LANGUAGE_RUNTIME *r=&inventory[i];
        if(!load_language(locales[i].code,&r->slot)){fail++;continue;}
        r->slot.last_layout=h;
        if(r->slot.pack_data)r->slot.profile=&r->slot.pack.profile;
        r->loaded=1;available|=LBITS(i);
    }
    configured=available;printf("Windows mask %08x\n",multi_detect(0));
    for(int i=0;i<LANG_COUNT;i++){
        LANGUAGE_RUNTIME *r=&inventory[i];
        if(!r->loaded)continue;
        ActivateKeyboardLayout(r->layout,0);
        int matched=!composition_layout(r->layout) && GetKeyboardLayout(0)==r->layout && locale_id(LOWORD((ULONG_PTR)r->layout))==i;
        int keys=0,known=0,spell=0,converted=0,valid=0;
        wchar_t buf[160],readback[160],*ctx=NULL;
        wcscpy(buf,samples[i]);
        for(wchar_t *word=wcstok_s(buf,L" ",&ctx);word;word=wcstok_s(NULL,L" ",&ctx)){
            wchar_t out[KS_MAX_WORD+1],bad[KS_MAX_WORD+1],alt[KS_MAX_WORD+1];
            known+=multi_rank(i,word)>0;
            valid+=!spell_test(i,word,out);
            wcscpy(bad,word);bad[1]=word[2];bad[2]=word[1];
            if(spell_test(i,bad,out) && !wcscmp(word,out))spell++;
            else printf("MISS spelling %ls index=%d existing=%d\n",locales[i].code,known,multi_rank(i,bad));
            int src=i==3?0:3,rank=0;
            active_languages=available;
            if(multi_read(i,src,word,bad) && multi_best(src,bad,alt,&rank)==i &&
               rank>=2 && !wcscmp(word,alt)){
                converted++;
            }else printf("MISS layout %ls index=%d\n",locales[i].code,known);
        }
        SetWindowTextW(editor,L"");
        for(int sc=16;sc<=25;sc++)if(r->keys[sc]){
            SendMessageW(editor,WM_CHAR,r->keys[sc],1);buf[keys++]=r->keys[sc];}
        buf[keys]=0;GetWindowTextW(editor,readback,160);
        int ok=matched && keys>=8 && !wcscmp(buf,readback) && known==3 && valid==3;
        printf("%ls %s hkl=%04x edit=%d known=%d/3 unchanged=%d/3 spell=%d/3 multi=%d/3\n",
            locales[i].code,ok?"PASS":"FAIL",LOWORD((ULONG_PTR)r->layout),keys,known,valid,spell,converted);
        fail+=!ok;
    }

    for(int i=0;i<LANG_COUNT && !getenv("KSF_INPUT_ONLY");i++){
        MSG event;
        while(PeekMessageW(&event,NULL,0,0,PM_REMOVE)){TranslateMessage(&event);DispatchMessageW(&event);}
        printf("DIALOG %d\n",i);
        ui_index=i;
        HWND dialog=CreateDialogParamW(g_instance,MAKEINTRESOURCEW(850),NULL,manager_proc,0);
        wchar_t title[128];
        if(!dialog){fail++;puts("Dialog creation failed");break;}
        GetWindowTextW(dialog,title,128);
        SendMessageW(dialog,WM_COMMAND,857,0);
        int ok=!wcscmp(title,locales[i].label[1]) &&
            !!(GetWindowLongPtrW(dialog,GWL_EXSTYLE)&WS_EX_LAYOUTRTL)==locales[i].rtl &&
            SendDlgItemMessageW(dialog,851,CB_GETCOUNT,0,0)==31 &&
            SendDlgItemMessageW(dialog,852,LB_GETSELCOUNT,0,0)==30;
        if(!ok){printf("FAIL dialog %ls\n",locales[i].code);fail++;}
        DestroyWindow(dialog);
        HWND studio=CreateDialogParamW(g_instance,MAKEINTRESOURCEW(580),NULL,studio_proc,0);
        if(!studio){fail++;continue;}
        GetDlgItemTextW(studio,622,title,128);
        if(wcscmp(title,TR(L"Add")) || SendDlgItemMessageW(studio,612,CB_GETCOUNT,0,0)!=5)fail++;
        DestroyWindow(studio);
    }
    if(!getenv("KSF_INPUT_ONLY"))printf("Cumulative failures after 30 UI checks: %d\n",fail);
    ks_ensure_unicode_ini(multi_path);
    WritePrivateProfileStringW(L"Manager",L"Mask",L"1073741823",multi_path);
    WritePrivateProfileStringW(L"Apps",L"Test.exe",L"3",multi_path);
    multi_load();
    int profile_ok=multi_for(L"TEST.exe")==3 && multi_for(L"rest.exe")==0x3fffffff && available==0x3fffffff;
    if(!profile_ok)fail++;
    printf("%s profile override and global fallback\n",profile_ok?"PASS":"FAIL");
    int bound=0,passed=0;
    int guards=0;
    if(combine_mark(L'e',spacing_mark(0xb4))==L'é' && combine_mark(L'u',0x308)==L'ü' &&
       combine_mark(L'ο',0x301)==L'ό' && !combine_mark(L'!',0x301))guards++;
    if(composition_layout((HKL)(UINT_PTR)0xe0010411))guards++;
    for(int q=0;q<8;q++){
        UINT ev[]={VK_PACKET,VK_PROCESSKEY,VK_CONVERT,VK_NONCONVERT,VK_IME_ON,VK_IME_OFF,VK_MODECHANGE,VK_KANA};
        KBDLLHOOKSTRUCT packet={0};packet.vkCode=ev[q];packet.dwExtraInfo=INPUT_MARKER+1;
        g_word_count=3;g_word_untrusted=0;
        if(!keyboard_hook_body(0,WM_KEYDOWN,(LPARAM)&packet) && !g_word_count && g_word_untrusted)guards++;
    }
    printf("Composition checks %d/10\n",guards);
    if(guards!=10)fail++;
    /* Preserve the foreground window through the transition to hook tests.
       Recreating it can transfer focus to another application. */
    ShowWindow(editor,SW_SHOW);
    SetWindowTextW(editor,L"KeySwitchFix input verification");
    ime_hook=SetWinEventHook(EVENT_OBJECT_IME_SHOW,EVENT_OBJECT_IME_CHANGE,NULL,ime_event,
                            GetCurrentProcessId(),GetCurrentThreadId(),WINEVENT_OUTOFCONTEXT);
    if(!ime_hook)fail++;
    sandbox_editor=editor;
    g_settings.enabled=1;
    ShowWindow(editor,SW_SHOW);SetForegroundWindow(editor);SetFocus(editor);
    for(int n=0;n<200 && GetForegroundWindow()!=editor;n++){
        MSG msg;
        while(PeekMessageW(&msg,NULL,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        Sleep(50);
    }
    for(int i=0;i<LANG_COUNT;i++){
        MSG event;
        while(PeekMessageW(&event,NULL,0,0,PM_REMOVE)){TranslateMessage(&event);DispatchMessageW(&event);}
        HKL h=inventory[i].layout;
        if(!h)continue;
        ActivateKeyboardLayout(h,0);
        int ime_ok=1;
        for(int phase=0;phase<2;phase++){
            NotifyWinEvent(phase?EVENT_OBJECT_IME_HIDE:EVENT_OBJECT_IME_SHOW,editor,OBJID_CLIENT,CHILDID_SELF);
            for(int retry=0;retry<100 && ime_active(editor)==phase;retry++){
                while(PeekMessageW(&event,NULL,0,0,PM_REMOVE)){TranslateMessage(&event);DispatchMessageW(&event);}
                Sleep(1);
            }
            if(ime_active(editor)==phase)ime_ok=0;
            if(!phase){
                KBDLLHOOKSTRUCT key={0};key.vkCode='Q';key.scanCode=16;
                g_word_count=3;
                if(keyboard_hook_body(0,WM_KEYDOWN,(LPARAM)&key) || g_word_count || !g_word_untrusted)ime_ok=0;
                keyboard_hook_body(0,WM_KEYUP,(LPARAM)&key);
            }
        }
        printf("IME events %ls %s\n",locales[i].code,ime_ok?"PASS":"FAIL");
        if(!ime_ok)fail++;
        KS_SLOT slot=foreground_language(editor);
        if(slot_valid(slot) && locale_code(g_slots[slot].code)==i)bound++;
        engine_reset_for_focus();
        wchar_t expected[32]={0},seen[64];
        int n=0;
        SetWindowTextW(editor,L"");
        for(int sc=16;sc<=25 && GetForegroundWindow()==editor;sc++){
            wchar_t c=inventory[i].keys[sc];
            if(!ks_is_letter(c))continue;
            KBDLLHOOKSTRUCT k={0};k.vkCode=MapVirtualKeyExW(sc,MAPVK_VSC_TO_VK_EX,h);
            k.scanCode=sc;k.time=GetTickCount();expected[n++]=c;
            if(!keyboard_hook_body(0,WM_KEYDOWN,(LPARAM)&k))SendMessageW(editor,WM_CHAR,c,1);
            keyboard_hook_body(0,WM_KEYUP,(LPARAM)&k);
        }
        GetWindowTextW(editor,seen,64);
        int good=n>=5 && !wcscmp(expected,seen) && GetForegroundWindow()==editor && g_word_count>0;
        printf("KEYPATH %ls chars=%d buffered=%d %s\n",locales[i].code,n,g_word_count,good?"PASS":"FAIL");
        if(!good)printf("DIAG length=%d fg=%d same=%d\n",(int)wcslen(seen),GetForegroundWindow()==editor,!wcscmp(expected,seen));
        passed+=good;
    }
    printf("Live foreground source matches %d/30\n",bound);
    if(bound!=30 || passed!=30)fail++;
    if(ime_hook)UnhookWinEvent(ime_hook);
    sandbox_editor=NULL;
    ActivateKeyboardLayout(initial,0);
    for(int j=added_n-1;j>=0;j--)UnloadKeyboardLayout(added[j]);
    DestroyWindow(editor);
    HKL after[128];int n=GetKeyboardLayoutList(128,after);
    printf("Layouts before=%d after=%d\n",count,n);
    for(int i=0;i<count;i++){int found=0;for(int j=0;j<n;j++)found|=after[j]==prior[i];if(!found)fail++;}
    if(n!=count)fail++;
    puts("DESKTOP RELEASED");fflush(stdout);
    if(available==0x3fffffff && n==count){
        FILE *map=fopen("dist/windows-v6.map","wb");
        if(map){
            for(int i=0;i<LANG_COUNT;i++){
                if(fwrite(inventory[i].keys,sizeof(inventory[i].keys),1,map)!=1 ||
                    fwrite(inventory[i].dead,sizeof(inventory[i].dead),1,map)!=1)fail++;
            }
            if(fclose(map))fail++;
        }else fail++;
    }
    if(getenv("KSF_BENCH"))fail+=benchmark("dist/v6-corpus.tsv",1);
    DeleteFileW(multi_path);multi_load();
    if(borrowed || configured || available || wcscmp(g_slots[1].code,L"en") || wcscmp(g_slots[2].code,L"fa"))fail++;
    RemoveDirectoryW(g_data_directory);
    multi_drop();release_language_pair();
    printf("Total failures %d\n",fail);
    return fail || n!=count;
}
