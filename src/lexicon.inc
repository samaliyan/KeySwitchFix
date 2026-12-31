/* Memory-mapped, read-only deletion index. A matching signature is just a
   shortlist: verify each candidate against the actual UTF-16 input. */
typedef struct {const BYTE *entries,*words;DWORD count,bytes;} EDIT_INDEX;
static EDIT_INDEX indexes[LANG_COUNT];
static DWORD lex32(const BYTE *p){DWORD n;memcpy(&n,p,4);return n;}
static void lex_init(void){
    if(indexes[2].entries)return;
    HRSRC res=FindResourceW(g_instance,MAKEINTRESOURCEW(221),RT_RCDATA);
    if(!res)return;
    DWORD size=SizeofResource(g_instance,res);
    const BYTE *p=LockResource(LoadResource(g_instance,res));
    if(!p || size<8+12*28 || memcmp(p,"KSX1",4) || lex32(p+4)!=28)return;
    for(int i=0;i<28;i++){
        const BYTE *q=p+8+i*12;
        DWORD start=lex32(q+4),len=lex32(q+8);
        if(start>size || len>size-start || len<4 || (start&1))continue;
        DWORD count=lex32(p+start);
        if(count>(len-4)/8)continue;
        wchar_t code[]={q[0],q[1],0};
        int id=locale_code(code);
        if(id>=2)indexes[id]=(EDIT_INDEX){p+start+4,p+start+4+8*count,count,len-4-8*count};
    }
}
static DWORD lex_hash(const wchar_t *s,int skip){
    DWORD h=2166136261u;
    for(int i=0;s[i];i++)if(i!=skip)h=(h^(DWORD)s[i])*16777619u;
    return h;
}
static DWORD lex_start(const EDIT_INDEX *ix,DWORD h){
    DWORD a=0,b=ix->count;
    while(a<b){
        DWORD m=a+(b-a)/2;
        if(lex32(ix->entries+m*8)<h)a=m+1;else b=m;
    }
    return a;
}
static const wchar_t *lex_word(const EDIT_INDEX *ix,DWORD row,int *rank){
    DWORD off=lex32(ix->entries+row*8+4);
    if((off&1) || off>ix->bytes || ix->bytes-off<4)return NULL;
    const wchar_t *s=(const wchar_t *)(ix->words+off);
    *rank=s[0];
    size_t n=(ix->bytes-off)/2-1;
    return wmemchr(s+1,0,n>25?25:n)?s+1:NULL;
}
static int edit_quality(const wchar_t *a,const wchar_t *b){
    while(*a && *a==*b){a++;b++;}
    if(!*a && !*b)return 0;
    if(*a && *b && a[1] && a[1]==*b && b[1]==*a && !wcscmp(a+2,b+2))return 4;
    if(*a && *b && !wcscmp(a+1,b+1))return 1;
    if(*a && !wcscmp(a+1,b))return 2;
    if(*b && !wcscmp(a,b+1))return 2;
    return 0;
}
static int lex_spell(int id,const wchar_t *word,wchar_t *out){
    const EDIT_INDEX *ix=&indexes[id];
    int n=(int)wcslen(word),top=0,second=0;
    const wchar_t *winner=NULL;
    if(!ix->count || n<3 || n>24)return 0;
    for(int skip=-1;skip<n;skip++){
        DWORD h=lex_hash(word,skip);
        for(DWORD j=lex_start(ix,h);j<ix->count && lex32(ix->entries+8*j)==h;j++){
            int rank;
            const wchar_t *s=lex_word(ix,j,&rank);
            if(!s || s==winner)continue;
            int q=edit_quality(word,s);
            if(!q || (n<5 && q<4))continue;
            int score=q*100+(rank<250?40:rank<2000?20:0);
            if(score>top){second=top;top=score;winner=s;}
            else if(score>second)second=score;
        }
    }
    if(!winner || (second && top-second<100) || (top<400 && second))return 0;
    /* Reject weak short substitutions only after scoring. Removing
       competitors early can promote an ambiguous runner-up. */
    if(n<6 && edit_quality(word,winner)==1)return 0;
    /* Preserve unfamiliar inflections and names. A real-word stem plus
       a different prefix or suffix is poor evidence for a typo. */
    if(edit_quality(word,winner)!=4){
        int m=(int)wcslen(winner);
        if(word[0]!=winner[0] || word[n-1]!=winner[m-1])return 0;
        if(n!=m){
            const wchar_t *longer=n>m?word:winner;
            int j=0;
            while(word[j] && word[j]==winner[j])++j;
            if(!j || longer[j]!=longer[j-1])return 0;
        }
    }
    wcscpy(out,winner);return 1;
}
static int lex_accent(int id,const wchar_t *word,wchar_t *out){
    const EDIT_INDEX *ix=&indexes[id];
    DWORD h=lex_hash(word,-1);
    const wchar_t *winner=NULL;
    if(id!=13 || wcslen(word)<3)return 0;
    for(DWORD j=lex_start(ix,h);j<ix->count && lex32(ix->entries+8*j)==h;j++){
        int rank;const wchar_t *s=lex_word(ix,j,&rank);
        if(!s || wcslen(s)!=wcslen(word))continue;
        wchar_t folded[KS_MAX_WORD+1];wcscpy(folded,s);
        for(int k=0;folded[k];k++){
            const wchar_t *acc=L"άέήίόύώϊϋ",*pos=wcschr(acc,folded[k]);
            if(pos)folded[k]=L"αεηιουωιυ"[pos-acc];
        }
        if(wcscmp(folded,word))continue;
        if(winner && wcscmp(winner,s))return 0;
        winner=s;
    }
    if(!winner)return 0;
    wcscpy(out,winner);return 1;
}
