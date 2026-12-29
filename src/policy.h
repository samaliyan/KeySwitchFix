/* Pure, bounded policies shared by the Windows engine and regression tests. */
#ifndef KS_POLICY_H
#define KS_POLICY_H
#include "core.h"
#include <wchar.h>
#include <string.h>

typedef struct {
    wchar_t app[128], word[KS_MAX_WORD+1];
    int score;
} KS_FEEDBACK;
typedef struct { KS_FEEDBACK entries[128]; unsigned cursor; } KS_ADAPT;
static inline int ks_feedback(KS_ADAPT *a, const wchar_t *app, const wchar_t *word, int delta) {
    unsigned i;
    if (!app || !*app || !word || !*word || wcslen(app)>=128 ||
        wcslen(word)>KS_MAX_WORD || wcspbrk(word,L" \r\n\t")) return 0;
    for (i=0;i<128;++i)
        if (!wcscmp(a->entries[i].app,app) && !wcscmp(a->entries[i].word,word)) break;
    if (i==128) {
        if (!delta) return 0;
        i=a->cursor++ % 128;
        wcscpy(a->entries[i].app,app);
        wcscpy(a->entries[i].word,word);
        a->entries[i].score=0;
    }
    a->entries[i].score+=delta;
    if (a->entries[i].score>12) a->entries[i].score=12;
    if (a->entries[i].score< -30) a->entries[i].score= -30;
    return a->entries[i].score;
}

/* Protect technical runs, including internal capitals and common initialisms. */
static inline int ks_technical(const wchar_t *s) {
    int upper=0, lower=0;
    const wchar_t *p=s;
    for (;*p;++p) {
        if (*p>=L'A' && *p<=L'Z') {
            if (lower) return 1;
            ++upper;
        } else if (*p>=L'a' && *p<=L'z') ++lower;
        else if ((*p>=L'0' && *p<=L'9') || wcschr(L"_@:/\\#=+",*p)) return 1;
    }
    if (upper>=2 && upper+lower<=12) return 1;
    if (p-s>=2 && p-s<=8 && upper+lower==p-s) {
        wchar_t key[12]; int i;
        key[0]=L' ';
        for (i=0;s[i];++i) key[i+1]=ks_to_lower(s[i]);
        key[i+1]=L' ';key[i+2]=0;
        return wcsstr(L" ai api sql http https dns vpn tcp ssh html css js git json xml sdk cpu gpu ui ux "
                      L"pdf zip aws url ip cli csv sql db ram ssl php html docker linux redis mysql npm node "
                      L"azure excel python java nginx github gitlab oauth jwt yaml vscode ssh tls utf regex ",key)!=NULL;
    }
    return 0;
}

static inline int ks_fa_letter(wchar_t c) {
    return (c>=0x0621 && c<=0x063a) || (c>=0x0641 && c<=0x064a) ||
        c==0x067e || c==0x0686 || c==0x0698 || c==0x06a9 || c==0x06af || c==0x06cc;
}
/* Productive inflection on known stems rather than blindly splitting می. */
static inline int ks_fa_boundary(wchar_t c) {
    return !c || wcschr(L" \t\r\n،,؛.!؟?:()[]«»",c)!=NULL;
}
static inline size_t ks_fa_verb(const wchar_t *p) {
    static const wchar_t *const stems[]={
        L"رو",L"رفت",L"خور",L"خورد",L"نویس",L"نوشت",L"خوان",L"خواند",L"شود",L"شد",
        L"خواه",L"خواست",L"دان",L"دانست",L"توان",L"توانست",L"کن",L"کرد",L"شو",L"آی",
        L"آمد",L"فهم",L"فهمید",L"گوی",L"گفت",L"بین",L"دید",L"بر",L"برد",L"گیر",L"گرفت",
        L"ساز",L"ساخت",L"خر",L"خرید",L"ده",L"داد",L"پرس",L"پرسید",L"شنو",L"شنید",L"رس",
        L"رسید",L"گذار",L"گذاشت",L"مان",L"ماند",L"زن",L"زد",L"دار",L"داشت",L"افت",L"افتاد",
        L"گرد",L"گشت",L"پذیر",L"پذیرفت",L"یاب",L"یافت",L"پرداز",L"پرداخت",NULL};
    static const wchar_t *const endings[]={L"یم",L"ید",L"ند",L"م",L"ی",L"د",NULL};
    for (int i=0;stems[i];++i) {
        size_t n=wcslen(stems[i]);
        if (wcsncmp(stems[i],p,n)) continue;
        for (int j=0;endings[j];++j) {
            size_t k=wcslen(endings[j]);
            if (!wcsncmp(p+n,endings[j],k) && ks_fa_boundary(p[n+k])) return n+k;
        }
    }
    return 0;
}
static inline int ks_fa_suffix(const wchar_t *p) {
    static const wchar_t *const endings[]={L"ها",L"های",L"هایی",L"هایم",L"هایت",L"هایش",
        L"هایمان",L"هایتان",L"هایشان",L"تر",L"ترین",NULL};
    for(int i=0;endings[i];++i) {
        size_t n=wcslen(endings[i]);
        if (!wcsncmp(p,endings[i],n) && ks_fa_boundary(p[n])) return 1;
    }
    return 0;
}
static inline int ks_fa_edit(const wchar_t *src, wchar_t *out, size_t cap) {
    static const wchar_t *const forms[][2]={
        {L"میروم",L"می‌روم"},{L"میرفت",L"می‌رفت"},{L"میرود",L"می‌رود"},
        {L"میشود",L"می‌شود"},{L"میخواهم",L"می‌خواهم"},{L"نمیخواهم",L"نمی‌خواهم"},
        {L"نمیدانم",L"نمی‌دانم"},{L"میتوانم",L"می‌توانم"},{L"نمیتوانم",L"نمی‌توانم"},
        {L"نرم افزار",L"نرم‌افزار"},{L"برنامه نویسی",L"برنامه‌نویسی"},
        {L"سخت افزار",L"سخت‌افزار"},{L"خانه ی",L"خانه‌ی"},{L"می خواهم",L"می‌خواهم"},
        {L"می روم",L"می‌روم"},{L"نمی خواهم",L"نمی‌خواهم"},{NULL,NULL}};
    const wchar_t *p=src;
    size_t n=0;
    while (*p) {
        int i;
        if (!cap || n+2>=cap) return -1;
        if ((p==src || ks_fa_boundary(p[-1])) && ks_fa_letter(*p)) {
            size_t pre=!wcsncmp(p,L"نمی",3)?3:!wcsncmp(p,L"می",2)?2:0;
            if (pre) {
                const wchar_t *root=p+pre+(p[pre]==L' ');
                size_t len=ks_fa_verb(root);
                if (len) {
                    if (n+pre+1+len>=cap) return -1;
                    wmemcpy(out+n,p,pre);n+=pre;out[n++]=0x200c;
                    wmemcpy(out+n,root,len);n+=len;p=root+len;continue;
                }
            }
            for (i=0;forms[i][0];++i) {
                size_t len=wcslen(forms[i][0]), r=wcslen(forms[i][1]);
                if (!wcsncmp(p,forms[i][0],len) && ks_fa_boundary(p[len])) {
                    if (n+r>=cap) return -1;
                    wmemcpy(out+n,forms[i][1],r); n+=r;p+=len;break;
                }
            }
            if (forms[i][0]) continue;
        }
        if (*p==L' ' && n>=2 && ks_fa_letter(out[n-1]) && ks_fa_letter(out[n-2]) &&
            ks_fa_suffix(p+1)) out[n++]=0x200c;
        else {
            if (n && ks_fa_letter(*p) && wcschr(L"؛،؟",out[n-1])) out[n++]=L' ';
            out[n++]=*p;
        }
        ++p;
    }
    if (n>=cap) return -1;
    out[n]=0;
    return wcscmp(src,out)!=0;
}

/* Match a complete JSON key and a closed, bounded ASCII tag, even after long metadata. */
static inline int ks_release_tag(const char *json,wchar_t tag[24]) {
    const char *p=json;
    tag[0]=0;
    while ((p=strstr(p,"\"tag_name\""))!=NULL) {
        int n=0;
        if (p!=json && p[-1]=='\\') {++p;continue;}
        p+=10; p+=strspn(p," \t\r\n");
        if (*p!=':') continue;
        ++p;p+=strspn(p," \t\r\n");
        if (*p!='"') return 0;
        ++p;
        while (*p && *p!='"' && n<23) {
            if (!(*p>='0' && *p<='9') && *p!='.' && (n || (*p!='v' && *p!='V'))) return 0;
            tag[n++]=(wchar_t)*p++;
        }
        tag[n]=0;
        return n && *p=='"';
    }
    return 0;
}
#endif
