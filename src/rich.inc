/* CF_HTML has absolute byte offsets. Only replace text nodes when their
   Unicode sequence agrees with the plain-text clipboard, retaining markup.
   A mismatch cancels the paste. No browser or HTML interpreter runs here. */
#ifndef KS_WIN32SIM
#include <stdlib.h>
#include "rtf.inc"
typedef struct { char *html,*rtf; wchar_t *plain; int formatted; } RICH_COPY;
static RICH_COPY rich;
static void rich_release(RICH_COPY *r) {
    free(r->rtf);free(r->html); free(r->plain);memset(r,0,sizeof(*r));
}
static void capture_markup(RICH_COPY *r,const wchar_t *text) {
    UINT html=RegisterClipboardFormatW(L"HTML Format");
    UINT rtf=RegisterClipboardFormatW(L"Rich Text Format");
    if (!text || !html || !rtf) return;
    r->formatted=IsClipboardFormatAvailable(html) || IsClipboardFormatAvailable(rtf);
    if (!r->formatted) return;
    UINT formats[]={html,rtf};
    for (int i=0;i<2;++i) {
        if (!IsClipboardFormatAvailable(formats[i])) continue;
        HANDLE h=GetClipboardData(formats[i]);
        SIZE_T n=h?GlobalSize(h):0;
        if (!n || n>4u*1024u*1024u) continue;
        const char *src=GlobalLock(h);
        if (!src) continue;
        char *data=malloc(n+1);
        if (data) { memcpy(data,src,n);data[n]=0; }
        GlobalUnlock(h);
        if (i) r->rtf=data; else r->html=data;
    }
    r->plain=_wcsdup(text);
}
static int html_number(const char *src,const char *label,size_t *value) {
    const char *p=strstr(src,label);
    if (!p || p-src>1024) return 0;
    p+=strlen(label);
    size_t v=0;
    if (*p<'0'||*p>'9') return 0;
    while (*p>='0' && *p<='9') {
        v=v*10+(unsigned)(*p++-'0');
        if (v>40000000) return 0;
    }
    *value=v;return 1;
}
/* Decode one scalar or a named reference (sometimes two scalars). */
static int html_units(const char *p,size_t left,wchar_t units[5],size_t *bytes){
    if(*p=='&'){
        size_t n=1;
        while(n<left && n<34 && p[n]!=';')++n;
        if(n<left && n<34 && p[n]==';'){
            *bytes=n+1;
            if(p[1]=='#'){
                unsigned value=0,base=10;
                size_t i=2;
                if(p[i]=='x'||p[i]=='X'){base=16;i++;}
                for(;i<n;i++){
                    const char *digits="0123456789abcdef";
                    char c=p[i];
                    if(c>='A'&&c<='F')c+='a'-'A';
                    const char *d=strchr(digits,c);
                    if(!d || (unsigned)(d-digits)>=base)return 0;
                    value=value*base+(unsigned)(d-digits);
                    if(value>0x10ffff)return 0;
                }
                if(!value || (value>=0xd800 && value<=0xdfff))return 0;
                if(value<65536){units[0]=(wchar_t)value;return 1;}
                value-=65536;units[0]=0xd800+(value>>10);units[1]=0xdc00+(value&1023);return 2;
            }
            static const struct {const char *name;wchar_t value[5];} names[]={
#include "entities.inc"
            };
            size_t lo=0,hi=sizeof(names)/sizeof(names[0]);
            char key[35];memcpy(key,p+1,n);key[n]=0;
            while(lo<hi){
                size_t mid=(lo+hi)/2;
                int cmp=strcmp(key,names[mid].name);
                if(!cmp){wcscpy(units,names[mid].value);return (int)wcslen(units);}
                if(cmp<0)hi=mid;else lo=mid+1;
            }
        }
    }
    unsigned char b=(unsigned char)*p;
    *bytes=b<128?1:b<224?2:b<240?3:4;
    return *bytes>left?0:MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,p,(int)*bytes,units,4);
}
static char *reformat_html(const char *src,const wchar_t *before,const wchar_t *after) {
    size_t start,end,frag,stop,i,j=0,k=0;
    if (!src || !before || !after || !html_number(src,"StartHTML:",&start) ||
        !html_number(src,"EndHTML:",&end) || !html_number(src,"StartFragment:",&frag) ||
        !html_number(src,"EndFragment:",&stop) || start>frag || frag>=stop ||
        stop>end || end>strlen(src)) return NULL;
    const char *fmt="Version:1.0\r\nStartHTML:%010u\r\nEndHTML:%010u\r\nStartFragment:%010u\r\nEndFragment:%010u\r\n";
    char header[160];
    int h=snprintf(header,sizeof(header),fmt,0u,0u,0u,0u);
    int table=strstr(src+start,"<table")!=NULL || strstr(src+start,"<TABLE")!=NULL;
    size_t cap=end+160+8*wcslen(after);
    char *out=malloc(cap);
    if (!out) return NULL;
    size_t used=(size_t)h+frag-start,first=used;
    memcpy(out+h,src+start,frag-start);
    for (i=frag;i<stop;) {
        if (src[i]=='<') {
            size_t mark=i++;char quote=0;
            while (i<stop) {
                char c=src[i++];
                if (quote) { if (c==quote) quote=0; }
                else if (c=='\''||c=='"') quote=c;
                else if (c=='>') break;
            }
            if (src[i-1]!='>') goto bad;
            memcpy(out+used,src+mark,i-mark);used+=i-mark;continue;
        }
        /* Excel indents tags between rows. These runs are markup whitespace,
           not characters from the cell. Keep the bytes and the original style. */
        if (table && (i==frag || src[i-1]=='>')) {
            size_t ws=i;
            while (ws<stop && strchr(" \r\n\t",src[ws])) ++ws;
            if (ws>i && (ws==stop || src[ws]=='<') && before[j]!=L' ') {
                memcpy(out+used,src+i,ws-i);used+=ws-i;i=ws;continue;
            }
        }
        /* Office folds long text nodes at spaces, using CRLF plus optional
           indentation. Only consume a fold if both plain versions agree. */
        if((src[i]=='\r' || src[i]=='\n') && before[j]==L' ' && after[k]==L' '){
            size_t ws=i;
            while(ws<stop && strchr("\r\n\t ",src[ws]))++ws;
            if(ws<stop && src[ws]!='<' && before[j+1]!=L' '){
                out[used++]=' ';i=ws;++j;++k;continue;
            }
        }
        if ((src[i]=='\r' ||src[i]=='\n') && before[j]!=src[i]) {out[used++]=src[i++];continue;}
        if (!before[j] || !after[k]) goto bad;
        wchar_t units[5]={0};size_t bytes=0;
        int count=html_units(src+i,stop-i,units,&bytes);
        if(!count)goto bad;
        i+=bytes;
        for(int u=0;u<count;u++){
            wchar_t ch=units[u];
            if(ch==160 && before[j]==L' ')ch=L' ';
            if(!before[j] || !after[k] || ch!=before[j++])goto bad;
            if ((after[k]==0x200c || after[k]==L' ') && ch!=after[k] && after[k+1]==ch) {
                if(after[k++]==0x200c){memcpy(out+used,"&#8204;",7);used+=7;}
                else out[used++]=' ';
            }
            wchar_t c=after[k];
            int width=1;
            if(ch>=0xd800 && ch<=0xdbff){
                if(++u>=count || before[j++]!=units[u] || c<0xd800 || c>0xdbff)goto bad;
                width=2;
            }
            if(c==L'<' || c==L'>' || c==L'&' || c==160){
                int n=snprintf(out+used,cap-used,"&#%u;",(unsigned)c);
                if(n<0 || (size_t)n>=cap-used)goto bad;
                used+=(size_t)n;
            }else{
                int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,after+k,width,out+used,4,NULL,NULL);
                if(!n)goto bad;
                used+=(size_t)n;
            }
            k+=width;
        }
    }
    if (table && (!wcscmp(before+j,L"\r\n") || !wcscmp(before+j,L"\n")) &&
        !wcscmp(before+j,after+k)) { j+=wcslen(before+j); k+=wcslen(after+k); }
    if (before[j] || after[k]) goto bad;
    memcpy(out+used,src+stop,end-stop);
    out[used+end-stop]=0;
    snprintf(header,sizeof(header),fmt,(unsigned)h,(unsigned)(used+end-stop),(unsigned)first,(unsigned)used);
    memcpy(out,header,(size_t)h);return out;
bad:
    free(out);return NULL;
}
static HGLOBAL rich_handle(const wchar_t *text,UINT *format) {
    char *data=reformat_html(rich.html,rich.plain,text);
    if (data) *format=RegisterClipboardFormatW(L"HTML Format");
    else {
        data=reformat_rtf(rich.rtf,rich.plain,text);
        *format=RegisterClipboardFormatW(L"Rich Text Format");
    }
    if (!data || !*format) { free(data);return NULL; }
    size_t bytes=strlen(data)+1;
    HGLOBAL h=GlobalAlloc(GMEM_MOVEABLE,bytes);
    void *p=h?GlobalLock(h):NULL;
    if (p) {memcpy(p,data,bytes);GlobalUnlock(h);}
    else if (h) {GlobalFree(h);h=NULL;}
    free(data);return h;
}
#endif
