/* Measure the same held-out tokens with every possible source layout.
   Group identical text with unmappable input as multi_read rejects both. */
static int all_pairs(void){
    if(getenv("KSF_FRESH") && benchmark("dist/flores-fresh.tsv",0))return 2;
    if(!getenv("KSF_FRESH") && benchmark("dist/flores-test.tsv",0))return 2;
    FILE *f=fopen(getenv("KSF_FRESH")?"dist/flores-fresh.tsv":"dist/flores-test.tsv","rb");
    if(!f)return 2;
    char line[300];
    FILE *fixtures=fopen("tests/v6_cases.tsv","rb");
    if(!fixtures)return 2;
    while(fgets(line,sizeof(line),fixtures)){
        wchar_t w[300],ans[KS_MAX_WORD+1],*ctx=NULL;
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,line,-1,w,300))return 2;
        wchar_t *dst=wcstok_s(w,L"\t",&ctx);
        wchar_t *source=wcstok_s(NULL,L"\t",&ctx);
        int src=source?locale_code(source):-1;
        wchar_t *raw=wcstok_s(NULL,L"\t",&ctx);
        wchar_t *expect=wcstok_s(NULL,L"\t\r\n",&ctx);
        if(!dst || src<0 || !raw || !expect || wcslen(raw)>KS_MAX_WORD)return 2;
        int rank=0;
        if(multi_best(src,raw,ans,&rank)<0 || rank<2 || wcscmp(ans,expect)){
            printf("FIXTURE MISS %ls\n",dst);
            fclose(fixtures);fclose(f);return 1;
        }
    }
    fclose(fixtures);
    int tally[LANG_COUNT][LANG_COUNT][6]={0},simple[LANG_COUNT][3]={0};
    while(fgets(line,sizeof(line),f)){
        int i=atoi(line);
        char *a=strchr(line,'\t'),*b=a?strchr(a+1,'\t'):NULL;
        if(!a || !b || i<0 || i>=LANG_COUNT)return 2;
        *b++=0;b[strcspn(b,"\r\n")]=0;
        wchar_t word[34],bad[34],wrong[KS_MAX_WORD+1],answer[KS_MAX_WORD+1];
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,a+1,-1,word,34) ||
           !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,b,-1,bad,34))return 2;
        if(spell_test(i,word,answer) && (i<2 || edit_quality(word,answer)==4))simple[i][0]++;
        if(wcscmp(word,bad) && spell_test(i,bad,answer) && (i<2 || edit_quality(bad,answer)==4))
            simple[i][wcscmp(answer,word)?2:1]++;
        for(int j=0;j<LANG_COUNT;j++)if(i!=j){
            int *r=tally[i][j],rank;
            r[0]++;
            if(!multi_read(i,j,word,wrong)){r[2]++;continue;}
            r[1]++;
            if(multi_best(j,wrong,answer,&rank)<0 || rank<2){r[3]++;continue;}
            r[wcscmp(answer,word)?5:4]++;
        }
    }
    fclose(f);
    for(int i=0;i<LANG_COUNT;i++){
        printf("FILTER %ls fp=%d correct=%d wrong=%d\n",locales[i].code,simple[i][0],simple[i][1],simple[i][2]);
        for(int j=0;j<LANG_COUNT;j++)if(i!=j){
            int *r=tally[i][j];
            if(r[0]!=1000 || r[0]!=r[1]+r[2] || r[1]!=r[3]+r[4]+r[5])return 1;
            printf("PAIR %ls->%ls total=%d mapped=%d unchangedOrUnavailable=%d skipped=%d recovered=%d wrong=%d\n",
                locales[j].code,locales[i].code,r[0],r[1],r[2],r[3],r[4],r[5]);
        }
    }
    return 0;
}
