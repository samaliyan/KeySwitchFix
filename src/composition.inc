/* Never advance an IME's state in a keyboard hook. Selection commands work
   on committed text. Treat unrecognized composition as opaque. */
/* ImmIsIME can report TRUE for ordinary layouts on TSF-enabled systems.
   Only legacy IME handles/files identify an entire layout as composing.
   Handle TSF packet and process keys separately in the hook. */
static UINT (WINAPI *ime_file)(HKL,LPWSTR,UINT);
static void init_composition(void){
    static HMODULE lib;
    if(!lib)lib=LoadLibraryExW(L"imm32.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(lib)ime_file=(UINT (WINAPI *)(HKL,LPWSTR,UINT))(void *)GetProcAddress(lib,"ImmGetIMEFileNameW");
}
static int composition_layout(HKL layout){
    static HKL last;
    static int result;
    if(!layout)return 0;
    if(((ULONG_PTR)layout&0xf0000000u)==0xe0000000u)return 1;
    if(layout!=last){
        wchar_t file[MAX_PATH];
        result=ime_file && ime_file(layout,file,MAX_PATH)>0;
        last=layout;
    }
    return result;
}
static wchar_t spacing_mark(wchar_t c){
    static const wchar_t from[]=L"\x0060´^~¯˘˙¨˚˝ˇ¸˛΄ˆ˜";
    static const wchar_t to[]={0x300,0x301,0x302,0x303,0x304,0x306,0x307,
        0x308,0x30a,0x30b,0x30c,0x327,0x328,0x301,0x302,0x303};
    if(c>=0x300 && c<=0x36f)return c;
    const wchar_t *p=c?wcschr(from,c):NULL;
    return p?to[p-from]:0;
}
static wchar_t combine_mark(wchar_t base,wchar_t mark){
    wchar_t pair[]={base,mark},out[4];
    if(!base || !mark || FoldStringW(MAP_PRECOMPOSED,pair,2,out,4)!=1)return 0;
    return out[0];
}
static int combining_unit(wchar_t c){
    return (c>=0x300 && c<=0x36f) || (c>=0x1ab0 && c<=0x1aff) ||
           (c>=0x1dc0 && c<=0x1dff) || (c>=0xfe20 && c<=0xfe2f);
}
