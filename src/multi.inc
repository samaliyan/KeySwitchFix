/* Cached inventory. The UI owns file I/O. The input thread only binds an
   already loaded source/target pair for the legacy correction and undo code. */
#include "locales.h"
#define LBITS(i) (1u<<(i))
typedef struct {
    SLOT_STATE slot;
    HKL layout;
    wchar_t keys[512],dead[512];
    int loaded;
} LANGUAGE_RUNTIME;
static LANGUAGE_RUNTIME inventory[LANG_COUNT];
static SLOT_STATE original_pair[3];
static int borrowed,spell_extra;
static unsigned configured,available,requested_languages;
static wchar_t multi_path[MAX_PATH];
static struct {wchar_t app[128];unsigned mask;} sets[64];
static int set_count;
static int locale_id(WORD id) {
    for(int i=0;i<LANG_COUNT;i++) if(locales[i].id==id)return i;
    if(id==0x281a || id==0x1c1a)return 23;
    for(int i=0;i<LANG_COUNT;i++) if(PRIMARYLANGID(locales[i].id)==PRIMARYLANGID(id) &&
            PRIMARYLANGID(id)!=0x1a)return i;
    return -1;
}
static int locale_code(const wchar_t *code) {
    for(int i=0;i<LANG_COUNT;i++) if(!wcscmp(code,locales[i].code))return i;
    return -1;
}
#include "lexicon.inc"
static void multi_restore(void) {
    if(!borrowed)return;
    for(int s=1;s<=2;s++) {g_slots[s]=original_pair[s];bind_slot_lexicons((KS_SLOT)s);}
    borrowed=0;++g_pair_generation;
    engine_reset_for_focus();clear_intent();g_layout_request_at=0;
}
static void multi_drop(void) {
    multi_restore();
    for(int i=0;i<LANG_COUNT;i++)if(inventory[i].slot.pack_data)
        HeapFree(GetProcessHeap(),0,inventory[i].slot.pack_data);
    memset(inventory,0,sizeof(inventory));available=active_languages=requested_languages=0;
}
#include "composition.inc"
static void multi_map(int i,HKL layout) {
    LANGUAGE_RUNTIME *r=&inventory[i];
    r->layout=layout;
    memset(r->keys,0,sizeof(r->keys));memset(r->dead,0,sizeof(r->dead));
    for(unsigned sc=2;sc<=0x56;sc++)for(int shift=0;shift<4;shift++) {
        if(sc>0x35 && sc!=0x56)continue;
        BYTE state[256]={0};wchar_t out[8]={0};
        UINT vk=MapVirtualKeyExW(sc,MAPVK_VSC_TO_VK_EX,layout);
        if(!vk || vk>=256 || sc==0x0e || sc==0x0f || sc==0x1c || sc==0x1d || sc==0x2a)continue;
        if(shift&1)state[VK_SHIFT]=0x80;
        if(shift&2)state[VK_CONTROL]=state[VK_MENU]=state[VK_RMENU]=0x80;
        int chars=ToUnicodeEx(vk,sc,state,out,8,4,layout);
        if(chars==1 && out[0]>=32)r->keys[sc+128*shift]=out[0];
        else if(chars<0)r->dead[sc+128*shift]=spacing_mark(out[0]);
        if(i==13 && sc==0x27 && !shift && chars<0)r->dead[sc]=0x301;
    }
}
static unsigned multi_detect(unsigned wanted) {
    HKL hkls[128];unsigned found=0;
    int count=GetKeyboardLayoutList(128,hkls);
    for(int j=0;j<count;j++){
        int i=locale_id(LOWORD((ULONG_PTR)hkls[j]));
        if(i<0 || (found&LBITS(i)))continue;
        found|=LBITS(i);
        if(wanted&LBITS(i))multi_map(i,hkls[j]);
    }
    return found;
}
static unsigned multi_for(const wchar_t *app) {
    for(int n=0;n<set_count;n++)if(!_wcsicmp(app,sets[n].app))return sets[n].mask;
    return configured;
}
static void multi_load(void) {
    wchar_t entries[12000];
    init_composition();
    multi_drop();set_count=0;configured=0;
    if(!g_data_directory[0] || !path_join(multi_path,MAX_PATH,g_data_directory,L"\\",L"languages-v6.ini"))return;
    int ui=(int)GetPrivateProfileIntW(L"Manager",L"UI",0,multi_path);
    ui_index=ui>0 && ui<=LANG_COUNT?ui-1:locale_id(GetUserDefaultUILanguage());
    if(ui_index<0)ui_index=0;
    confidence_threshold=GetPrivateProfileIntW(L"Manager",L"Confidence",90,multi_path);
    if(confidence_threshold!=75 && confidence_threshold!=100 && confidence_threshold!=101)confidence_threshold=90;
    spell_extra=GetPrivateProfileIntW(L"Manager",L"Spell",0,multi_path)!=0;
    configured=GetPrivateProfileIntW(L"Manager",L"Mask",0,multi_path)&0x3fffffff;
    unsigned wanted=configured;
    GetPrivateProfileSectionW(L"Apps",entries,12000,multi_path);
    for(wchar_t *p=entries;*p && set_count<64;p+=wcslen(p)+1){
        wchar_t *eq=wcschr(p,L'=');
        if(!eq || eq==p || eq-p>=128)continue;
        unsigned mask=(unsigned)wcstoul(eq+1,NULL,10)&0x3fffffff;
        if(!mask)continue;
        wmemcpy(sets[set_count].app,p,eq-p);sets[set_count].app[eq-p]=0;
        sets[set_count++].mask=mask;wanted|=mask;
    }
    unsigned found=multi_detect(wanted);
    for(int i=0;i<LANG_COUNT;i++)if(wanted&found&LBITS(i)){
        LANGUAGE_RUNTIME *r=&inventory[i];
        if(!load_language(locales[i].code,&r->slot))continue;
        r->slot.last_layout=r->layout;
        if(r->slot.pack_data)r->slot.profile=&r->slot.pack.profile;
        r->loaded=1;available|=LBITS(i);
    }
}
static void multi_bind(int slot,int id) {
    if(!borrowed){original_pair[1]=g_slots[1];original_pair[2]=g_slots[2];borrowed=1;}
    g_slots[slot]=inventory[id].slot;bind_slot_lexicons((KS_SLOT)slot);++g_pair_generation;
}
static int multi_target(HWND top,HKL layout) {
    if(!configured && !set_count)return 1;
    wchar_t app[MAX_PATH]={0};
    if(set_count)query_process_basename(top,app,MAX_PATH);
    unsigned mask=multi_for(app);
    int id=locale_id(LOWORD((ULONG_PTR)layout));
    requested_languages=mask;
    active_languages=mask&available;
    if(!mask){multi_restore();return 1;}
    if(id<0 || inventory[id].layout!=layout || !(active_languages&LBITS(id)) || !(active_languages & (active_languages-1)))return 0;
    int a=locale_code(g_slots[1].code),b=locale_code(g_slots[2].code);
    if(borrowed && (id==a || id==b) && (active_languages&LBITS(a)) && (active_languages&LBITS(b)))return 1;
    int other=0;while(other==id || !(active_languages&LBITS(other)))++other;
    multi_bind(1,id);multi_bind(2,other);
    engine_reset_for_focus();clear_intent();g_layout_request_at=0;return 1;
}
static int multi_rank(int id,const wchar_t *word) {
    wchar_t form[KS_MAX_WORD+1];
    if(id<0 || !inventory[id].loaded)return 0;
    SLOT_STATE *r=&inventory[id].slot;
    int len=ks_lookup_form(r->profile,word,form);
    if(!len)return 0;
    /* Uppercase and Unicode casefold both use ordinary sigma at word end. */
    if(id==13 && form[len-1]==0x03c3)form[len-1]=0x03c2;
    const KS_BLOOM *all=id==0?&g_english_bloom:id==1?&g_persian_bloom:&r->pack.words;
    const KS_BLOOM *common=id==0?&g_english_common_bloom:id==1?&g_persian_common_bloom:&r->pack.common;
    const KS_BLOOM *freq=id==0?&g_english_frequent_bloom:id==1?&g_persian_frequent_bloom:&r->pack.frequent;
    if(!ks_bloom_contains(all,form)){
        if(id<=1 && ks_spell_known(word,id?&g_persian_spelling:&g_english_spelling))return 2;
        return 0;
    }
    return ks_bloom_contains(freq,form)?3:ks_bloom_contains(common,form)?2:1;
}
static int multi_read(int src,int dst,const wchar_t *word,wchar_t *out) {
    if(src<0 || dst<0 || src==dst || !inventory[src].loaded || !inventory[dst].loaded)return 0;
    unsigned keys[KS_MAX_WORD*2],count=0;
    for(int j=0;word[j];j++){
        if(j>=KS_MAX_WORD)return 0;
        const wchar_t *pos=wmemchr(inventory[src].keys,word[j],512);
        if(pos)keys[count++]=(unsigned)(pos-inventory[src].keys);
        else {
            wchar_t parts[4];
            if(FoldStringW(MAP_COMPOSITE,word+j,1,parts,4)!=2 || !parts[1])return 0;
            const wchar_t *dead=wmemchr(inventory[src].dead,parts[1],512);
            pos=wmemchr(inventory[src].keys,parts[0],512);
            if(!dead || !pos)return 0;
            keys[count++]=(unsigned)(dead-inventory[src].dead);
            keys[count++]=(unsigned)(pos-inventory[src].keys);
        }
    }
    unsigned written=0;
    for(unsigned j=0;j<count;j++){
        unsigned key=keys[j];
        wchar_t c=inventory[dst].keys[key],mark=inventory[dst].dead[key];
        if(mark){
            if(++j>=count)return 0;
            c=combine_mark(inventory[dst].keys[keys[j]],mark);
        }
        if(!c || written>=KS_MAX_WORD)return 0;
        out[written++]=c;
    }
    out[written]=0;
    return wcscmp(word,out)!=0;
}
/* Agreement on text is useful even when more than one layout can type it. */
static int multi_best(int src,const wchar_t *word,wchar_t *out,int *rank) {
    wchar_t tmp[KS_MAX_WORD+1];
    int best=-1,score=0,tie=0;
    *rank=0;
    if(src<0 || !(active_languages&LBITS(src)) || multi_rank(src,word))return -1;
    for(int i=0;i<LANG_COUNT;i++)if((active_languages&LBITS(i)) && multi_read(src,i,word,tmp)){
        int n=multi_rank(i,tmp);
        /* Do not turn punctuation or leading marks into dictionary hits
           through a lossy language-specific lookup normalization. */
        if(n && !ks_is_letter(tmp[0]))continue;
        if(n && wcspbrk(tmp,L"/\\@#"))continue;
        /* A character may be produced by several scan codes. Reject a
           lossy reverse map before ranking it, including AltGr aliases. */
        if(n || i==13){
            wchar_t back[KS_MAX_WORD+1];
            if(!multi_read(i,src,tmp,back) || wcscmp(back,word))continue;
        }
        if(!n && lex_accent(i,tmp,tmp))n=multi_rank(i,tmp);
        if(!n)continue;
        /* A common (but not frequent) word cannot override a conflicting
           dictionary reading. A unique frequent reading can break this tie. */
        if(n==3 && score<3)tie=0;
        else if(score && (score<3 || n==3) && wcscmp(out,tmp))tie=1;
        if(n>score){score=n;best=i;wcscpy(out,tmp);}
    }
    /* A short, low-confidence conversion between competing layouts
       is unsafe when the text itself is well-formed in the source. */
    if(score==2 && wcslen(word)==3 && (active_languages&(active_languages-1)) &&
       ks_is_letter(word[0]) && ks_is_letter(word[1]) && ks_is_letter(word[2]))tie=1;
    *rank=score;
    return tie?-1:best;
}
/* Prefer indexed single edits, then fall back to pack-only common forms. */
static int multi_spell(int id,const wchar_t *word,wchar_t *out) {
    size_t n=wcslen(word);int found=0;
    if(id<2 || n<3 || n>KS_MAX_WORD || multi_rank(id,word))return 0;
    if(lex_spell(id,word,out) && multi_rank(id,out)>=2)return 1;
    if(n<4 || pack_index(id).count)return 0;
    for(size_t j=1;j<n;j++){
        wchar_t tmp[KS_MAX_WORD+1];wcscpy(tmp,word);
        if(tmp[j]==tmp[j-1])wmemmove(tmp+j,tmp+j+1,n-j);
        else {tmp[j-1]=word[j];tmp[j]=word[j-1];}
        if(multi_rank(id,tmp)<3)continue;
        if(found && wcscmp(tmp,out))return 0;
        wcscpy(out,tmp);found=1;
    }
    return found;
}
/* Do not silently change short words, identifiers or capitalized names.
   Even a unique swap needs a frequent destination for shorter inputs. */
static int pack_action(int id,const wchar_t *word,const wchar_t *target,int mode,int suggest){
    size_t n=wcslen(word);
    if(!mode || n<3 || ks_technical(word))return 0;
    for(size_t i=0;i<n;i++)
        if(ks_to_lower(word[i])!=word[i] || wcschr(L"0123456789_@./:#\\-+",word[i]))return 0;
    if(suggest)return 1;
    if(n<5)return 0;
    int rank=multi_rank(id,target);
    if(rank<2 || ((n<8 || mode==1) && rank<3))return 0;
    return edit_quality(word,target)==4 || (mode==KS_SPELL_AGGRESSIVE && n>=8 && rank==3);
}
static int multi_boundary(HWND w,UINT key) {
    KS_DECISION d={0};
    KS_SLOT src=g_word_language;
    int id=locale_code(g_slots[src].code),rank=0;
    if(id<0 || g_word_count<3 || key!=VK_SPACE || is_protected_field(w) || spelling_skipped_process(w))return 0;
    tokens_to_language(g_word,g_word_count,src,d.original);
    if(ks_technical(d.original) || slot_word_known(src,d.original) ||
        ks_ignore_list_contains(&g_spelling_ignore,d.original))return 0;
    int dst=no_layout?-1:multi_best(id,d.original,d.replacement,&rank);
    d.source_slot=src;d.key_count=g_word_count;d.should_correct=1;
    if(dst>=0 && rank>=2 && g_word_count>=4){
        d.target_slot=KS_OTHER_SLOT(src);d.confidence=rank==3?94:78;
        if(wcscmp(g_slots[d.target_slot].code,locales[dst].code)) {
            clear_history();clear_intent();multi_bind(d.target_slot,dst);
        }
        return apply_decision(w,&d,g_word_count,key,0)?1:-1;
    }
    if(dst<0 && !rank && spell_extra && !focus_facts(w)->no_spelling && !focus_facts(w)->autocorrect_app && profile_spell()!=KS_SPELL_OFF && multi_spell(id,d.original,d.replacement)){
        if(!pack_action(id,d.original,d.replacement,profile_spell(),suggest_mode))return 0;
        int simple=edit_quality(d.original,d.replacement)==4 && wcslen(d.original)>=5;
        d.target_slot=src;d.confidence=simple?72:50;
        if(!allow_decision(w,&d,key,0,1) || !send_replacement(w,g_word_count,d.replacement,key,0,src))return -1;
        store_undo(w,&d,key,0);g_undo.spelling=1;stats_count_correction(d.original,1);
        explain(&d,1,TR(L"Spelling"));return 1;
    }
    return 0;
}
