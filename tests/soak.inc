/* Exercise the exact product language code on snapshots of actual Windows
   key tables. Never install hooks or activate a layout in this phase. */
typedef struct {
    wchar_t word[34],bad[34],corrected[34],mapped[34];
    int known,suggested,target,rank;
} SOAK_ROW;
static SOAK_ROW cases[LANG_COUNT][1000];
static ULONGLONG awake_ms(void){
    ULONGLONG ticks=0;
    if(!QueryUnbiasedInterruptTime(&ticks))exit(3);
    return ticks/10000;
}
static int exercise_row(int i,SOAK_ROW *r,int init){
    int src=i==3?0:3,rank=0,dst=-1;
    wchar_t out[40]={0},alt[40]={0},bad[40];
    int known=multi_rank(i,r->word),fixed=spell_test(i,r->bad,out);
    if(multi_read(i,src,r->word,bad))dst=multi_best(src,bad,alt,&rank);
    if(init){
        r->known=known;r->suggested=fixed;r->target=dst;r->rank=rank;
        if(fixed)wcscpy(r->corrected,out);
        if(dst>=0)wcscpy(r->mapped,alt);
        return 0;
    }
    return r->known!=known || r->suggested!=fixed || r->target!=dst || r->rank!=rank ||
           (fixed && wcscmp(r->corrected,out)) || (dst>=0 && wcscmp(r->mapped,alt));
}
static int soak(void){
    if(available!=0x3fffffff)return 1;
    puts("BEGIN SOURCE REGRESSION");
    if(benchmark("dist/v6-corpus.tsv",1))return 1;
    puts("BEGIN FLORES-200 DEVTEST");
    if(benchmark("dist/flores-test.tsv",0))return 1;
    FILE *f=fopen("dist/flores-test.tsv","rb");if(!f)return 1;
    char line[300];
    int seen[LANG_COUNT]={0},errors[LANG_COUNT]={0};
    while(fgets(line,sizeof(line),f)){
        char *a=strchr(line,'\t'),*b=a?strchr(a+1,'\t'):NULL;
        int i=atoi(line);
        if(!a || !b || i<0 || i>=LANG_COUNT || seen[i]>=1000)return 1;
        *b++=0;b[strcspn(b,"\r\n")]=0;
        SOAK_ROW *r=&cases[i][seen[i]++];
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,a+1,-1,r->word,34) ||
           !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,b,-1,r->bad,34))return 1;
        exercise_row(i,r,1);
    }
    fclose(f);
    for(int i=0;i<LANG_COUNT;i++)if(seen[i]!=1000)return 1;
    const DWORD duration=getenv("KSF_SOAK")?10800000u:getenv("KSF_SHORT")?300000u:30000u;
    ULONGLONG start=awake_ms(),last=start,prev=start,max_gap=0;
    unsigned rounds=0,failures=0;
    printf("BEGIN SOAK requested_ms=%lu UTC_epoch=%lld\n",duration,(long long)time(NULL));
    sample_process_usage(0,0);
    do{
        unsigned j=rounds%1000;
        for(int i=0;i<LANG_COUNT;i++){
            if(exercise_row(i,&cases[i][j],0)){errors[i]++;failures++;}
        }
        rounds++;
        ULONGLONG now=awake_ms();
        if(now-prev>max_gap)max_gap=now-prev;
        prev=now;
        if(now-last>=60000){
            last=now;DWORD handles=0;GetProcessHandleCount(GetCurrentProcess(),&handles);
            printf("CHECK rounds=%u handles=%lu mismatches=%u max_gap_ms=%llu\n",rounds,handles,failures,max_gap);
            sample_process_usage((DWORD)(now-start),rounds*LANG_COUNT);
        }
        Sleep(50);
    }while(awake_ms()-start<duration);
    DWORD elapsed=(DWORD)(awake_ms()-start);
    sample_process_usage(elapsed,rounds*LANG_COUNT);
    for(int i=0;i<LANG_COUNT;i++)printf("SOAK %ls elapsed_ms=%lu words=%u mismatches=%d\n",locales[i].code,elapsed,rounds,errors[i]);
    printf("END SOAK UTC_epoch=%lld failures=%u max_gap_ms=%llu\n",(long long)time(NULL),failures,max_gap);
    return failures || elapsed<duration || (duration>=300000 && rounds<(unsigned)(duration/108));
}
