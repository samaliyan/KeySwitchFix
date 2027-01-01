/* Only GitHub release metadata can supply the version and digest.
   Browser messages supply an operation and a locale ID, never paths or URLs. */
#include <wincrypt.h>
#define STORE_APP L"KeySwitchFix"
#define STORE_PACKS L"KeySwitchFix-Languages"
enum { NET_CHECK, NET_UPDATE, NET_LANGUAGE, NET_CATALOG };
enum { NET_FAIL, NET_CURRENT, NET_FOUND, NET_READY, NET_INVALID, NET_DISK, NET_STOP };
typedef struct {
    wchar_t tag[24],name[64];
    BYTE digest[32];
    DWORD bytes;
} RELEASE_ITEM;
typedef struct {
    int action,locale,result;
    RELEASE_ITEM item;
    wchar_t directory[MAX_PATH],file[MAX_PATH],pack[MAX_PATH];
    wchar_t local[LANG_COUNT][MAX_PATH],receipt[MAX_PATH],record[130];
    unsigned current,available;
    DWORD sizes[LANG_COUNT],http,winerr,started;
    volatile LONG speed;
    HANDLE task;
    volatile LONG progress,cancel;
} DOWNLOAD;
static DOWNLOAD transfer;
static RELEASE_ITEM offer;

/* Walk a bounded GitHub response without treating text in release notes
   or nested uploader records as asset metadata. */
static const char *jspace(const char *p){return p+strspn(p," \n\r\t");}
static const char *jend(const char *p,int depth){
    if(!*p || depth>32)return NULL;
    if(*p=='"'){
        for(++p;*p;p++){
            if(*p=='"')return p+1;
            if(*p=='\\'){if(!p[1])return NULL;p++;}
        }
        return NULL;
    }
    if(*p!='[' && *p!='{'){
        size_t n=strcspn(p," \n\t\r,]}:");
        return n?p+n:NULL;
    }
    char stop=*p=='['?']':'}';
    p=jspace(p+1);
    if(*p==stop)return p+1;
    for(;;){
        if(stop=='}'){
            if(*p!='"' || !(p=jend(p,depth+1)))return NULL;
            p=jspace(p);
            if(*p!=':')return NULL;
            p=jspace(p+1);
        }
        p=jend(p,depth+1);if(!p)return NULL;
        p=jspace(p);
        if(*p==stop)return p+1;
        if(*p!=',')return NULL;
        p=jspace(p+1);
    }
}
static const char *jget(const char *obj,const char *key){
    const char *value=NULL;
    size_t n=strlen(key);
    if(!obj || *obj!='{')return NULL;
    for(const char *p=jspace(obj+1);*p=='"';){
        const char *end=jend(p,0);
        if(!end)return NULL;
        int hit=(size_t)(end-p)==n+2 && !memcmp(p+1,key,n);
        p=jspace(end);
        if(*p!=':')return NULL;
        p=jspace(p+1);
        if(hit){if(value)return NULL;value=p;}
        p=jend(p,0);if(!p)return NULL;
        p=jspace(p);
        if(*p!=',')break;
        p=jspace(p+1);
    }
    return value;
}
static int jmatch(const char *p,const char *s){
    if(!p)return 0;
    const char *end=jend(p,0);
    return end && (size_t)(end-p)==strlen(s) && !memcmp(p,s,strlen(s));
}
static int release_item(const char *json,const wchar_t *name,RELEASE_ITEM *item){
    const char *root=jspace(json),*end=jend(root,0);
    if(!end || *jspace(end) || !jmatch(jget(root,"draft"),"false") ||
       !jmatch(jget(root,"prerelease"),"false"))return 0;
    const char *tag=jget(root,"tag_name"),*assets=jget(root,"assets");
    if(!tag || *tag!='"' || !assets || *assets!='[' || wcslen(name)>=64)return 0;
    size_t len=(size_t)(jend(tag,0)-tag)-2;
    if(len>=24 || !len)return 0;
    for(size_t i=0;i<len;i++)item->tag[i]=(unsigned char)tag[1+i];
    item->tag[len]=0;
    if(!version_newer(item->tag,L"0.0.0"))return 0;
    char target[128];snprintf(target,sizeof(target),"\"%ls\"",name);
    int found=0;
    for(const char *a=jspace(assets+1);*a=='{';){
        if(jmatch(jget(a,"name"),target)){
            const char *sha=jget(a,"digest"),*size=jget(a,"size");
            if(found || !jmatch(jget(a,"state"),"\"uploaded\"") || !sha ||
               strncmp(sha,"\"sha256:",8) || jend(sha,0)-sha!=73 || !size)return 0;
            for(int i=0;i<64;i++){
                const char *hex="0123456789abcdef",*p=strchr(hex,sha[8+i]);
                if(!p)return 0;
                if(i%2)item->digest[i/2]|=(BYTE)(p-hex);
                else item->digest[i/2]=(BYTE)((p-hex)<<4);
            }
            DWORD n=0;
            for(const char *p=size,*stop=jend(size,0);p<stop;p++){
                if(*p<'0'||*p>'9'||n>10000000u)return 0;
                n=n*10+(*p-'0');
            }
            if(!n || n>96000000)return 0;
            wcscpy(item->name,name);item->bytes=n;found=1;
        }
        a=jspace(jend(a,0));if(*a!=',')break;
        a=jspace(a+1);
    }
    return found;
}
static int fetch_bytes(DOWNLOAD *d,const wchar_t *host,const wchar_t *path,
                       char *json,DWORD limit,HANDLE output){
    if(!d->started)d->started=GetTickCount();
    d->http=d->winerr=0;
    HINTERNET session=WinHttpOpen(L"KeySwitchFix/" APP_VERSION,WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);
    if(!session)return 0;
    WinHttpSetTimeouts(session,5000,6000,8000,8000);
    HINTERNET conn=WinHttpConnect(session,host,INTERNET_DEFAULT_HTTPS_PORT,0);
    HINTERNET req=conn?WinHttpOpenRequest(conn,L"GET",path,NULL,NULL,NULL,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH):NULL;
    DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    DWORD disable=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
    DWORD status=0,bytes=sizeof(status),total=0;
    int ok=0;
    if(req && WinHttpSetOption(req,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof(policy)) &&
       WinHttpSetOption(req,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof(disable)) &&
       WinHttpSendRequest(req,WINHTTP_NO_ADDITIONAL_HEADERS,0,NULL,0,0,0) && WinHttpReceiveResponse(req,NULL) &&
       WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,NULL,&status,&bytes,NULL) && status==200){
        BYTE buf[65536];
        DWORD n=0,written=0,start=GetTickCount();
        while(!d->cancel && GetTickCount()-d->started<1800000u && WinHttpReadData(req,buf,sizeof(buf),&n)){
            if(!n){ok=total && (json || total==limit);break;}
            if(n>limit-total)break;
            if(json){
                if(memchr(buf,0,n))break;
                memcpy(json+total,buf,n);json[total+n]=0;
            }else if(!WriteFile(output,buf,n,&written,NULL)||written!=n)break;
            total+=n;
            DWORD elapsed=GetTickCount()-start;
            if(!json && elapsed>=500)InterlockedExchange(&d->speed,(LONG)(1000ull*total/elapsed/1024));
            if(!json)InterlockedExchange(&d->progress,(LONG)(100ull*total/limit));
        }
    }
    if(!ok){
        d->http=status;
        d->winerr=GetTickCount()-d->started>=1800000u?ERROR_TIMEOUT:GetLastError();
    }
    if(req)WinHttpCloseHandle(req);
    if(conn)WinHttpCloseHandle(conn);
    WinHttpCloseHandle(session);
    return ok;
}
static int digest_ok(HANDLE file,const RELEASE_ITEM *item){
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;
    BYTE buf[65536],digest[32];DWORD n=0,len=32,total=0;
    int ok=0;
    if(CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) &&
       CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)){
        while(ReadFile(file,buf,sizeof(buf),&n,NULL)){
            if(!n){
                ok=total==item->bytes && CryptGetHashParam(hash,HP_HASHVAL,digest,&len,0) &&
                   len==32 && !memcmp(digest,item->digest,32);break;
            }
            if(n>item->bytes-total || !CryptHashData(hash,buf,n,0))break;
            total+=n;
        }
    }
    if(hash)CryptDestroyHash(hash);
    if(provider)CryptReleaseContext(provider,0);
    return ok;
}
static HANDLE verified_file(const DOWNLOAD *d){
    HANDLE h=CreateFileW(d->file,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h!=INVALID_HANDLE_VALUE && !digest_ok(h,&d->item)){CloseHandle(h);return INVALID_HANDLE_VALUE;}
    return h;
}
static void discard_download(DOWNLOAD *d){
    if(*d->pack)DeleteFileW(d->pack);
    if(*d->file)DeleteFileW(d->file);
    if(*d->directory)RemoveDirectoryW(d->directory);
}
static int unpack_language(DOWNLOAD *d){
    wchar_t tar[MAX_PATH],cmd[4*MAX_PATH],member[32];
    UINT n=GetSystemDirectoryW(tar,MAX_PATH);
    if(!n || n>=MAX_PATH-10)return 0;
    wcscat(tar,L"\\tar.exe");
    swprintf(member,32,L"%ls.kslang",locales[d->locale].code);
    if(!path_join(d->pack,MAX_PATH,d->directory,L"\\",member))return 0;
    /* No shell, no wildcard and no extraction of paths supplied by the ZIP. */
    swprintf(cmd,4*MAX_PATH,L"\"%ls\" -xf \"%ls\" -C \"%ls\" -- %ls",tar,d->file,d->directory,member);
    STARTUPINFOW si={0};si.cb=sizeof(si);PROCESS_INFORMATION pi;
    if(!CreateProcessW(tar,cmd,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi))return 0;
    CloseHandle(pi.hThread);
    DWORD code=1;
    for(int tick=0;tick<300;tick++){
        if(WaitForSingleObject(pi.hProcess,100)==WAIT_OBJECT_0){GetExitCodeProcess(pi.hProcess,&code);break;}
        if(d->cancel || tick==299){TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,1000);break;}
    }
    CloseHandle(pi.hProcess);
    DWORD attr=GetFileAttributesW(d->pack);
    return !code && attr!=INVALID_FILE_ATTRIBUTES && !(attr&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY));
}
#include "pack_receipts.inc"
/* Compare both the local uncompressed file and the published ZIP. A receipt
   only controls availability in the UI, never download verification. */
static int pack_record(const wchar_t *path,const RELEASE_ITEM *item,wchar_t *out){
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return 0;
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;
    BYTE buf[32768],digest[32];DWORD n,len=32,total=0;int ok=0;
    if(CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) &&
       CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)){
        while(ReadFile(file,buf,sizeof(buf),&n,NULL)){
            if(!n){ok=total && CryptGetHashParam(hash,HP_HASHVAL,digest,&len,0) && len==32;break;}
            if(n>LANGUAGE_PACK_LIMIT-total || !CryptHashData(hash,buf,n,0))break;
            total+=n;
        }
    }
    if(hash)CryptDestroyHash(hash);
    if(provider)CryptReleaseContext(provider,0);
    CloseHandle(file);
    if(ok)for(int i=0;i<64;i++)swprintf(out+i*2,3,L"%02x",(unsigned)(i<32?digest[i]:item->digest[i-32]));
    return ok;
}
static int pack_catalog(DOWNLOAD *d,const char *json){
    for(int i=2;i<LANG_COUNT;i++){
        if(d->cancel)return NET_STOP;
        wchar_t name[32],actual[130],saved[130]={0};
        RELEASE_ITEM item={0};
        swprintf(name,32,L"%ls.zip",locales[i].code);
        if(!release_item(json,name,&item)||item.bytes>16000000)return NET_INVALID;
        d->sizes[i]=item.bytes;
        if(!*d->local[i])continue;
        if(!pack_record(d->local[i],&item,actual))return NET_DISK;
        if(*d->receipt)GetPrivateProfileStringW(L"Packs",locales[i].code,L"",saved,130,d->receipt);
        int same=!wcscmp(saved,actual);
        for(int j=0;j<LANG_COUNT-2;j++)if(!wcscmp(shipped_packs[j].code,locales[i].code) &&
            !wcscmp(actual,shipped_packs[j].receipt))same=1;
        if(same)d->current|=LBITS(i);else d->available|=LBITS(i);
    }
    return NET_CURRENT;
}
static int download_run(DOWNLOAD *d){
    wchar_t path[512],name[64],root[MAX_PATH],guid[48];GUID id;
    int pack=d->action==NET_LANGUAGE;
    const wchar_t *repo=(pack || d->action==NET_CATALOG)?STORE_PACKS:STORE_APP;
    if(pack && (d->locale<2 || d->locale>=LANG_COUNT))return NET_INVALID;
    if(pack)swprintf(name,64,L"%ls.zip",locales[d->locale].code);
    else wcscpy(name,L"KeySwitchFix-Base.exe");
    if(d->action!=NET_UPDATE){
        swprintf(path,512,L"/repos/samaliyan/%ls/releases/latest",repo);
        char *json=malloc(1048577);
        if(!json)return NET_FAIL;
        int got=fetch_bytes(d,L"api.github.com",path,json,1048576,NULL);
        if(got && d->action==NET_CATALOG){
            int status=pack_catalog(d,json);free(json);return status;
        }
        int parsed=got && release_item(json,name,&d->item);
        free(json);
        if(!got)return NET_FAIL;
        if(!parsed || (pack && d->item.bytes>16000000))return NET_INVALID;
        if(!pack)return version_newer(d->item.tag,APP_VERSION)?NET_FOUND:NET_CURRENT;
    }
    if(d->cancel)return NET_STOP;
    if(wcscmp(d->item.name,name) || !version_newer(d->item.tag,L"0.0.0"))return NET_INVALID;
    DWORD count=GetTempPathW(MAX_PATH,root);
    if(!count || count>=MAX_PATH || FAILED(CoCreateGuid(&id)) || !StringFromGUID2(&id,guid,48) ||
       !path_join(d->directory,MAX_PATH,root,L"",guid))return NET_DISK;
    if(!CreateDirectoryW(d->directory,NULL)){d->directory[0]=0;return NET_DISK;}
    if(!path_join(d->file,MAX_PATH,d->directory,L"\\",name))return NET_DISK;
    HANDLE h=CreateFileW(d->file,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return NET_DISK;
    swprintf(path,512,L"/samaliyan/%ls/releases/download/%ls/%ls",repo,d->item.tag,name);
    int ok=fetch_bytes(d,L"github.com",path,NULL,d->item.bytes,h);
    CloseHandle(h);
    if(!ok)return NET_FAIL;
    h=verified_file(d);
    if(h==INVALID_HANDLE_VALUE)return NET_INVALID;
    ok=!pack || (unpack_language(d) && pack_record(d->pack,&d->item,d->record));
    CloseHandle(h);
    return ok?NET_READY:NET_INVALID;
}
static DWORD WINAPI download_worker(LPVOID data){
    DOWNLOAD *d=data;
    d->result=download_run(d);
    if(d->cancel)discard_download(d);
    return 0;
}

/* A portable installation must never turn into a registered installation.
   Use only the verified installer's data resource, without loading its code. */
static struct {
    HANDLE gate,child;
    wchar_t self[MAX_PATH],old[MAX_PATH],stage[MAX_PATH];
} handoff;

static void finish_portable_update(void){
    if(!handoff.child)return;
    SetEvent(handoff.gate);
    /* The original process has released the single-instance mutex and
       all hooks. Only roll back a child that actually exited abnormally. */
    DWORD code=0;
    if(WaitForSingleObject(handoff.child,15000)==WAIT_OBJECT_0 &&
       GetExitCodeProcess(handoff.child,&code) && code!=0 &&
       CopyFileW(handoff.old,handoff.stage,TRUE)){
        if(MoveFileExW(handoff.stage,handoff.self,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            ShellExecuteW(NULL,L"open",handoff.self,L"--show",NULL,SW_SHOWNORMAL);
        else DeleteFileW(handoff.stage);
    }
    CloseHandle(handoff.child);CloseHandle(handoff.gate);
}
static int portable_refresh(const DOWNLOAD *d,const wchar_t *self){
    wchar_t old[MAX_PATH],stage[MAX_PATH],cmd[MAX_PATH+80];
    wchar_t suffix[48],stage_suffix[64];
    swprintf(stage_suffix,64,L".updating-%lu-%lu",GetCurrentProcessId(),GetTickCount());
    swprintf(suffix,48,L".previous-%lu",GetCurrentProcessId());
    if(!path_join(old,MAX_PATH,self,L"",suffix) ||
       !path_join(stage,MAX_PATH,self,L"",stage_suffix))return 0;
    HMODULE module=LoadLibraryExW(d->file,NULL,LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE|LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if(!module)return 0;
    HRSRC res=FindResourceW(module,MAKEINTRESOURCEW(IDR_APP_BINARY),RT_RCDATA);
    DWORD n=res?SizeofResource(module,res):0;
    const BYTE *data=n?LockResource(LoadResource(module,res)):NULL;
    int ok=0;
    if(data && n>1024 && data[0]=='M' && data[1]=='Z'){
        HANDLE h=CreateFileW(stage,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(h!=INVALID_HANDLE_VALUE){
            DWORD written=0;
            ok=WriteFile(h,data,n,&written,NULL) && written==n && FlushFileBuffers(h);
            CloseHandle(h);
            if(!ok)DeleteFileW(stage);
        }
    }
    FreeLibrary(module);
    if(!ok)return 0;
    wchar_t event[80];
    swprintf(event,80,L"Local\\KeySwitchFix.Handoff.%lu",GetCurrentProcessId());
    HANDLE gate=CreateEventW(NULL,TRUE,FALSE,event);
    if(!gate || GetLastError()==ERROR_ALREADY_EXISTS || !MoveFileW(self,old)){
        if(gate)CloseHandle(gate);
        DeleteFileW(stage);return 0;
    }
    if(!MoveFileW(stage,self)){CloseHandle(gate);MoveFileW(old,self);DeleteFileW(stage);return 0;}
    STARTUPINFOW si={0};si.cb=sizeof(si);PROCESS_INFORMATION pi;
    swprintf(cmd,MAX_PATH+80,L"\"%ls\" --ksf-restart %lu",self,GetCurrentProcessId());
    if(!CreateProcessW(self,cmd,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)){
        CloseHandle(gate);
        if(MoveFileW(self,stage) && MoveFileW(old,self))DeleteFileW(stage);
        return 0;
    }
    CloseHandle(pi.hThread);
    handoff.gate=gate;handoff.child=pi.hProcess;
    wcscpy(handoff.self,self);wcscpy(handoff.old,old);wcscpy(handoff.stage,stage);
    return 1;
}
static int installed_copy(const wchar_t *self){
    wchar_t local[MAX_PATH],target[MAX_PATH];
    DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",local,MAX_PATH);
    return n && n<MAX_PATH && path_join(target,MAX_PATH,local,L"\\",L"Programs\\KeySwitchFix\\KeySwitchFix.exe") &&
           !_wcsicmp(self,target);
}
static int update_marker(wchar_t *file){
    return *g_data_directory && path_join(file,MAX_PATH,g_data_directory,L"\\",L"update-result.ini");
}
static void check_upgrade_result(void){
    wchar_t path[MAX_PATH],tag[32],folder[48],temp[MAX_PATH],dir[MAX_PATH],base[MAX_PATH];
    if(!update_marker(path))return;
    if(!GetPrivateProfileStringW(L"Install",L"Expected",L"",tag,32,path))return;
    DWORD n=GetTempPathW(MAX_PATH,temp);
    GUID guid;
    if(n && n<MAX_PATH && GetPrivateProfileStringW(L"Install",L"Folder",L"",folder,48,path)==38 &&
       folder[0]==L'{' && folder[37]==L'}' && !wcspbrk(folder,L"\\/:.") &&
       SUCCEEDED(CLSIDFromString(folder,&guid)) && path_join(dir,MAX_PATH,temp,L"",folder) &&
       !(GetFileAttributesW(dir)&FILE_ATTRIBUTE_REPARSE_POINT) &&
       path_join(base,MAX_PATH,dir,L"\\",L"KeySwitchFix-Base.exe")){
        if(DeleteFileW(base) || GetLastError()==ERROR_FILE_NOT_FOUND)RemoveDirectoryW(dir);
    }
    if(version_newer(tag,APP_VERSION) || !g_keyboard_hook){
        wchar_t message[160];
        swprintf(message,160,L"KeySwitchFix %ls → %ls\n%ls: %ls",tag,APP_VERSION,
                 locales[ui_index].label[9],locales[ui_index].label[19]);
        MessageBoxW(g_window,message,L"KeySwitchFix",MB_ICONWARNING|MB_OK);
    }
    DeleteFileW(path);
}
static int install_new_version(DOWNLOAD *d){
    wchar_t self[MAX_PATH],cmd[MAX_PATH+64];
    DWORD n=GetModuleFileNameW(NULL,self,MAX_PATH);
    if(!n || n>=MAX_PATH || !version_newer(d->item.tag,APP_VERSION) ||
       wcscmp(d->item.name,L"KeySwitchFix-Base.exe"))return 0;
    /* Hold a read-only handle through creation so the checked file cannot
       be replaced between verification and launch. */
    HANDLE lock=verified_file(d);
    if(lock==INVALID_HANDLE_VALUE)return 0;
    int installed=installed_copy(self),ok=0;
    if(installed){
        STARTUPINFOW si={0};si.cb=sizeof(si);PROCESS_INFORMATION pi;
        swprintf(cmd,MAX_PATH+64,L"\"%ls\" /silent",d->file);
        wchar_t marker[MAX_PATH];
        const wchar_t *folder=wcsrchr(d->directory,L'\\');
        int tracked=update_marker(marker);
        if(tracked && (!folder || !WritePrivateProfileStringW(L"Install",L"Folder",folder+1,marker) ||
           !WritePrivateProfileStringW(L"Install",L"Expected",d->item.tag,marker))){
            CloseHandle(lock);return 0;
        }
        ok=CreateProcessW(d->file,cmd,NULL,NULL,FALSE,0,NULL,d->directory,&si,&pi);
        if(ok){CloseHandle(pi.hThread);CloseHandle(pi.hProcess);}
        else if(tracked)DeleteFileW(marker);
    }else ok=portable_refresh(d,self);
    CloseHandle(lock);
    if(ok && !installed){
        discard_download(d);
        PostMessageW(g_window,WM_APP_EXIT,0,0);
    }
    return ok;
}
static void net_report(int status){
    if(!view || !ready61)return;
    wchar_t msg[180];
    swprintf(msg,180,L"NET|%d|%d|%d|%ld|%ls|%lu|%ld|%lu|%lu",transfer.action,transfer.locale,status,
             transfer.progress,offer.tag,offer.bytes,transfer.speed,status==NET_FAIL?transfer.http:0,status==NET_FAIL?transfer.winerr:0);
    view->lpVtbl->PostWebMessageAsString(view,msg);
}
static void net_start(int action,int locale){
    if(transfer.task){net_report(-1);return;}
    if(action==NET_UPDATE && (g_cleanup_step || g_modal_active)){
        transfer.action=NET_UPDATE;net_report(NET_FAIL);return;
    }
    ZeroMemory(&transfer,sizeof(transfer));
    transfer.action=action;transfer.locale=locale;
    if(*g_data_directory)path_join(transfer.receipt,MAX_PATH,g_data_directory,L"\\",L"packs.ini");
    if(action==NET_CATALOG)for(int i=2;i<LANG_COUNT;i++){
        const LANGUAGE_CHOICE *c=find_language_choice(locales[i].code);
        if(c)safe_copy(transfer.local[i],MAX_PATH,c->path);
    }
    if(action==NET_CHECK)ZeroMemory(&offer,sizeof(offer));
    if(action==NET_UPDATE){
        if(!version_newer(offer.tag,APP_VERSION)){net_report(NET_INVALID);return;}
        transfer.item=offer;
    }
    if(!SetTimer(dash,64,200,NULL)){net_report(NET_FAIL);return;}
    transfer.task=CreateThread(NULL,0,download_worker,&transfer,0,NULL);
    if(!transfer.task){KillTimer(dash,64);net_report(NET_FAIL);return;}
    net_report(-1);
}
static void net_poll(void){
    if(!transfer.task)return;
    if(WaitForSingleObject(transfer.task,0)!=WAIT_OBJECT_0){
        static LONG last_pct=-1;
        LONG pct=transfer.progress;
        if(pct!=last_pct){net_report(-1);last_pct=pct;}
        return;
    }
    KillTimer(dash,64);
    CloseHandle(transfer.task);transfer.task=NULL;
    int result=transfer.cancel?NET_STOP:transfer.result;
    if(result==NET_CURRENT && transfer.action==NET_CATALOG && view && ready61){
        wchar_t msg[640];
        int pos=swprintf(msg,640,L"PACKS|%u|%u",transfer.current,transfer.available);
        for(int i=0;i<LANG_COUNT;i++)pos+=swprintf(msg+pos,640-pos,L"|%lu",transfer.sizes[i]);
        view->lpVtbl->PostWebMessageAsString(view,msg);
    }
    if(result==NET_FOUND)offer=transfer.item;
    if(result==NET_CURRENT && transfer.action==NET_CHECK)g_update_version[0]=0;
    if(result==NET_READY && transfer.action==NET_LANGUAGE){
        lock_engine();
        int ok=change_pack(transfer.locale,0,transfer.pack);
        if(ok){
            apply_language_pair();multi_load();dash_found=multi_detect(0);
        }
        unlock_engine();
        if(ok && *transfer.receipt && *transfer.record)
            WritePrivateProfileStringW(L"Packs",locales[transfer.locale].code,transfer.record,transfer.receipt);
        if(!ok)result=NET_DISK;
        dash_sync(L"installed");
    }
    if(result==NET_READY && transfer.action==NET_UPDATE){
        if(!install_new_version(&transfer))result=NET_DISK;
        else {net_report(result);return;}
    }
    discard_download(&transfer);
    net_report(result);
}
