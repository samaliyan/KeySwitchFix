/* Explicit integration test. Fetch public assets only, never run them. */
#define WinMain unused_main
#include "../src/app.c"
#undef WinMain
#define REQUIRE(x) do{if(!(x)){fprintf(stderr,"FAIL %d win32=%lu\n",__LINE__,GetLastError());return 1;}}while(0)
int main(int argc,char **argv){
    if(argc!=2 || (strcmp(argv[1],"--base") && strcmp(argv[1],"--all") && strcmp(argv[1],"--packs")))return 2;
    (void)download_worker;(void)transfer;
    DOWNLOAD d={0};
    int rc;
    if(strcmp(argv[1],"--packs")){
    rc=download_run(&d);
    printf("check %d tag %ls\n",rc,d.item.tag);fflush(stdout);
    REQUIRE(rc==NET_CURRENT||rc==NET_FOUND);
    offer=d.item;d.action=NET_UPDATE;
    rc=download_run(&d);
    printf("base %d %lu\n",rc,d.item.bytes);fflush(stdout);
    REQUIRE(rc==NET_READY);
    d.item.digest[0]^=1;REQUIRE(verified_file(&d)==INVALID_HANDLE_VALUE);
    discard_download(&d);
    if(!strcmp(argv[1],"--base"))return 0;
    }
    for(int i=2;i<LANG_COUNT;i++){
        memset(&d,0,sizeof(d));d.action=NET_LANGUAGE;d.locale=i;
        rc=download_run(&d);
        printf("pack %ls %d %lu\n",locales[i].code,rc,d.item.bytes);fflush(stdout);
        REQUIRE(rc==NET_READY);
        DWORD bytes=0;
        BYTE *data=read_binary_file(d.pack,0,1,LANGUAGE_PACK_LIMIT,&bytes);
        KS_LANG_PACK pack;
        REQUIRE(data && ks_pack_parse(data,bytes,&pack) && pack.edit_data);
        wchar_t code[8];pack_code(&pack,code);
        REQUIRE(!wcscmp(code,locales[i].code));HeapFree(GetProcessHeap(),0,data);
        discard_download(&d);
    }
    return 0;
}
