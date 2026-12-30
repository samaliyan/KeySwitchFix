/* Isolated native layout test. Requires an idle interactive Windows desktop. */
#define WinMain app_entry
#include "../src/app.c"
#undef WinMain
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
int main(int argc,char **argv){
    if(argc!=2 || strcmp(argv[1],"--allow-desktop"))return 2;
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
        int matched=GetKeyboardLayout(0)==r->layout && locale_id(LOWORD((ULONG_PTR)r->layout))==i;
        int keys=0,known=0,spell=0,converted=0,valid=0;
        wchar_t buf[160],readback[160],*ctx=NULL;
        wcscpy(buf,samples[i]);
        for(wchar_t *word=wcstok_s(buf,L" ",&ctx);word;word=wcstok_s(NULL,L" ",&ctx)){
            wchar_t out[KS_MAX_WORD+1],bad[KS_MAX_WORD+1],alt[KS_MAX_WORD+1];
            known+=multi_rank(i,word)>0;
            valid+=!spell_test(i,word,out);
            wcscpy(bad,word);bad[1]=word[2];bad[2]=word[1];
            if(spell_test(i,bad,out) && !wcscmp(word,out))spell++;
            int src=i==3?0:3,rank=0;
            active_languages=available;
            if(multi_read(i,src,word,bad) && multi_best(src,bad,alt,&rank)==i &&
               rank>=2 && !wcscmp(word,alt)){
                converted++;
            }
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

    for(int i=0;i<LANG_COUNT;i++){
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
    }
    printf("Cumulative failures after 30 UI checks: %d\n",fail);
    ks_ensure_unicode_ini(multi_path);
    WritePrivateProfileStringW(L"Manager",L"Mask",L"1073741823",multi_path);
    WritePrivateProfileStringW(L"Apps",L"Test.exe",L"3",multi_path);
    multi_load();
    int profile_ok=multi_for(L"TEST.exe")==3 && multi_for(L"rest.exe")==0x3fffffff && available==0x3fffffff;
    if(!profile_ok)fail++;
    printf("%s profile override and global fallback\n",profile_ok?"PASS":"FAIL");
    int bound=0;
    for(int i=0;i<LANG_COUNT;i++){
        HKL h=inventory[i].layout;
        if(!h)continue;
        ActivateKeyboardLayout(h,0);
        KS_SLOT slot=foreground_language(editor);
        if(slot_valid(slot) && locale_code(g_slots[slot].code)==i)bound++;
    }
    printf("Live foreground source matches %d/30\n",bound);
    if(bound!=30)fail++;
    DeleteFileW(multi_path);multi_load();
    if(borrowed || configured || available || wcscmp(g_slots[1].code,L"en") || wcscmp(g_slots[2].code,L"fa"))fail++;
    RemoveDirectoryW(g_data_directory);
    ActivateKeyboardLayout(initial,0);
    for(int i=added_n-1;i>=0;i--)UnloadKeyboardLayout(added[i]);
    DestroyWindow(editor);multi_drop();release_language_pair();
    HKL after[128];int n=GetKeyboardLayoutList(128,after);
    printf("Layouts before=%d after=%d\n",count,n);
    for(int i=0;i<count;i++){int found=0;for(int j=0;j<n;j++)found|=after[j]==prior[i];if(!found)fail++;}
    printf("Total failures %d\n",fail);
    return fail || n!=count;
}
