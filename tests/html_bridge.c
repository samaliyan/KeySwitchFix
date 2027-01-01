#include <windows.h>
#include <stdio.h>
#include <wchar.h>
static HINSTANCE g_instance;
#include "../src/rich.inc"
__declspec(dllexport) int convert_html(const char *src,const wchar_t *before,const wchar_t *after,char *out,size_t cap){
    char *data=reformat_html(src,before,after);
    if(!data)return 0;
    size_t len=strlen(data);
    if(len<cap)memcpy(out,data,len+1);
    free(data);
    return len<cap;
}
