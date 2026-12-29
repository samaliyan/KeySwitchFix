/* Round-trip RTF text through a hidden RichEdit.
   Refuse embedded data, field instructions, text mismatches and structural edits. */
#include <richedit.h>
typedef struct { char *bytes; size_t pos,size; } RTF_STREAM;
static DWORD CALLBACK read_rtf(DWORD_PTR cookie,LPBYTE data,LONG n,LONG *used) {
    RTF_STREAM *s=(RTF_STREAM*)cookie;
    size_t take=(size_t)n<s->size-s->pos?(size_t)n:s->size-s->pos;
    memcpy(data,s->bytes+s->pos,take);s->pos+=take;*used=(LONG)take;return 0;
}
static DWORD CALLBACK write_rtf(DWORD_PTR cookie,LPBYTE data,LONG n,LONG *used) {
    RTF_STREAM *s=(RTF_STREAM*)cookie;
    if ((size_t)n>4194304-s->pos) return 1;
    if (s->pos+n>s->size) {
        size_t size=2*(s->pos+n);
        char *p=realloc(s->bytes,size+1);
        if (!p) return 1;
        s->bytes=p;s->size=size;
    }
    memcpy(s->bytes+s->pos,data,n);s->pos+=n;*used=n;
    return 0;
}
/* RichEdit offsets count CRLF as one paragraph break. */
static size_t rtf_lines(wchar_t *out,const wchar_t *in) {
    size_t n=0;
    for (;*in;in++) {
        if (*in==L'\r' && in[1]==L'\n') ++in;
        out[n++]=*in==L'\n'?L'\r':*in;
    }
    out[n]=0;return n;
}
static int rtf_matches(HWND w,wchar_t *buffer,size_t cap,const wchar_t *expected) {
    GETTEXTEX req={(DWORD)(cap*sizeof(wchar_t)),GT_DEFAULT,1200,NULL,NULL};
    LRESULT n=SendMessageW(w,EM_GETTEXTEX,(WPARAM)&req,(LPARAM)buffer);
    return n>=0 && (size_t)n==wcslen(expected) && !wcscmp(buffer,expected);
}
static char *reformat_rtf(char *src,const wchar_t *before,const wchar_t *after) {
    if (!src || !before || !after || strncmp(src,"{\\rtf1",6)) return NULL;
    size_t a=wcslen(before),b=wcslen(after);
    if (!a || !b || a>65536 || b>65536) return NULL;
    for (char *p=src;*p;p++) if (*p=='\\' &&
        (!_strnicmp(p,"\\obj",4) || !_strnicmp(p,"\\field",6) || !_strnicmp(p,"\\pict",5) ||
         !_strnicmp(p,"\\bin",4) || !_strnicmp(p,"\\file",5) || !_strnicmp(p,"\\data",5))) return NULL;
    HMODULE lib=LoadLibraryExW(L"msftedit.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!lib) return NULL;
    HWND w=CreateWindowExW(0,L"RICHEDIT50W",L"",WS_POPUP|ES_MULTILINE,0,0,1,1,NULL,NULL,g_instance,NULL);
    RTF_STREAM input={src,0,strlen(src)},out={0};
    EDITSTREAM in={(DWORD_PTR)&input,0,read_rtf},os={(DWORD_PTR)&out,0,write_rtf};
    size_t cap=(a>b?a:b)+2;
    wchar_t *buf=calloc(cap*3,sizeof(*buf));
    if (!w || !buf) goto done;
    wchar_t *old=buf+cap,*next=old+cap;
    a=rtf_lines(old,before);b=rtf_lines(next,after);
    SendMessageW(w,EM_EXLIMITTEXT,0,131072);
    SendMessageW(w,EM_STREAMIN,SF_RTF,(LPARAM)&in);
    if (in.dwError || !rtf_matches(w,buf,cap,old)) goto done;
    /* Walk from the end so replacements never invalidate earlier offsets.
       Preserve unchanged runs and anchor inserted spaces to their neighbours. */
    DWORD started=GetTickCount();
    while (a || b) {
        if (a && b && old[a-1]==next[b-1]) {--a;--b;continue;}
        if (GetTickCount()-started>750) goto done;
        size_t end=a;
        wchar_t repl[2]={0};
        if (b && (!a || (b>a && b>1 && next[b-2]==old[a-1]))) repl[0]=next[--b];
        else if (a && (!b || (a>b && a>1 && old[a-2]==next[b-1]))) --a;
        else {--a;repl[0]=next[--b];}
        SendMessageW(w,EM_SETSEL,a,end);
        SendMessageW(w,EM_REPLACESEL,FALSE,(LPARAM)repl);
    }
    if (!rtf_matches(w,buf,cap,next)) goto done;
    SendMessageW(w,EM_STREAMOUT,SF_RTF,(LPARAM)&os);
    if (os.dwError || !out.pos) {free(out.bytes);out.bytes=NULL;}
    else out.bytes[out.pos]=0;
done:
    free(buf);
    if (w) DestroyWindow(w);
    FreeLibrary(lib);
    return out.bytes;
}
