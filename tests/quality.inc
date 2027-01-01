static int quality(void){
    FILE *f=fopen("dist/quality.tsv","rb");if(!f)return 2;
    int counts[LANG_COUNT][10]={0};
    char line[256];
    for(int i=0;i<LANG_COUNT;i++){
        LANGUAGE_RUNTIME *r=&inventory[i];
        if(!load_language(locales[i].code,&r->slot))return 3;
        if(r->slot.pack_data)r->slot.profile=&r->slot.pack.profile;
        r->loaded=1;
        if(i>=2){
            if(!pack_index(i).count)return 4;
            for(int m=0;m<=3;m++){
                if(pack_action(i,L"acm",L"cam",m,0) || pack_action(i,L"abcd",L"abdc",m,0) ||
                   pack_action(i,L"Siavash",L"siavash",m,1) || pack_action(i,L"a@b.com",L"test",m,1) ||
                   pack_action(i,L"foo_bar",L"foobar",m,1) || pack_action(i,L"acm",L"cam",m,1)!=(m!=0))return 5;
            }
        }
    }
    while(fgets(line,sizeof(line),f)){
        wchar_t word[40],bad[40],alt[40];
        char *a=strchr(line,'\t'),*b=a?strchr(a+1,'\t'):NULL;
        int i=atoi(line);
        if(!a || !b || i<0 || i>=LANG_COUNT)return 1;
        *b++=0;b[strcspn(b,"\r\n")]=0;
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,a+1,-1,word,40) ||
           !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,b,-1,bad,40))return 1;
        int *v=counts[i];
        v[0]++;
        int short_word=wcslen(word)<5;
        v[1]+=short_word;
        if(spell_test(i,word,alt)){
            v[2]++;
            for(int m=1;m<=3;m++){
                if(i>=2 && pack_action(i,word,alt,m,0)){
                    if(short_word || multi_rank(i,word))return 6;
                    v[2+m]++;
                }
            }
            if(i<2)v[4]++;
        }
        if(!wcscmp(word,bad))continue;
        v[6]++;
        if(spell_test(i,bad,alt)){
            v[wcscmp(alt,word)?8:7]++;
            if(i<2 || pack_action(i,bad,alt,2,0))v[9]++;
        }
    }
    if(ferror(f))return 7;
    fclose(f);
    for(int i=0;i<LANG_COUNT;i++){
        if(counts[i][0]<1000 || !counts[i][1])return 8;
        printf("%ls",locales[i].code);
        for(int k=0;k<10;k++)printf(" %d",counts[i][k]);
        puts("");
    }
    return 0;
}
