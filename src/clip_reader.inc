/* The child receives only an unnamed mapping. No clipboard bytes travel
   through files, command lines or window messages. Never kill a UI thread. */
#define READ_TIMEOUT_MS 3000u
typedef struct {
    DWORD sequence, count, format[CLIPBOARD_SNAPSHOT_MAX], size[CLIPBOARD_SNAPSHOT_MAX];
    int formatted;
    BYTE payload[32u*1024*1024];
} CLIP_WIRE;

static int reader_main(const char *args) {
    unsigned long long handle;
    int read_text;
    if(sscanf(args,"%llu %d",&handle,&read_text)!=2)return 2;
    CLIP_WIRE *wire=MapViewOfFile((HANDLE)(UINT_PTR)handle,FILE_MAP_WRITE,0,0,sizeof(CLIP_WIRE));
    if(!wire)return 2;
    CLIPBOARD_SNAPSHOT snapshot={0};
    if(read_text){
        wchar_t *text=clipboard_text_copy();
        if(!text)return 3;
        snapshot.data[0]=text;
        snapshot.size[0]=(wcslen(text)+1)*sizeof(wchar_t);
        snapshot.data[1]=reading_rich.html;
        snapshot.data[2]=reading_rich.rtf;
        for(int i=1;i<=2;i++)if(snapshot.data[i])snapshot.size[i]=strlen(snapshot.data[i])+1;
        snapshot.count=3;
        wire->formatted=reading_rich.formatted;
    }else{
        clipboard_snapshot_take(&snapshot);
        if(!snapshot.valid || snapshot.partial)return 3;
    }
    wire->sequence=snapshot.sequence;
    wire->count=snapshot.count;
    size_t offset=0;
    for(int i=0;i<snapshot.count;i++){
        size_t n=snapshot.size[i];
        if(n>sizeof(wire->payload)-offset)return 4;
        wire->size[i]=(DWORD)n;
        wire->format[i]=snapshot.format[i];
        if(n)memcpy(wire->payload+offset,snapshot.data[i],n);
        offset+=n;
    }
    UnmapViewOfFile(wire);
    return 0;
}

static int decode_reader(const CLIP_WIRE *wire){
    const BYTE *p=wire->payload;
    size_t remaining=sizeof(wire->payload);
    if(wire->count>CLIPBOARD_SNAPSHOT_MAX || (clip_job.reading && wire->count!=3))return 0;
    for(DWORD i=0;i<wire->count;i++){
        DWORD n=wire->size[i];
        if(n>remaining)return 0;
        if(!clip_job.reading){
            CLIPBOARD_SNAPSHOT *s=&clip_job.snapshot;
            if(!n || !(s->data[i]=HeapAlloc(GetProcessHeap(),0,n)))return 0;
            memcpy(s->data[i],p,n);
            s->size[i]=n;s->format[i]=wire->format[i];s->count++;
        }else if(!i){
            if(n<2 || n%2 || p[n-1] || p[n-2])return 0;
            clip_job.text=HeapAlloc(GetProcessHeap(),0,n);
            if(!clip_job.text)return 0;
            memcpy(clip_job.text,p,n);
            reading_rich.formatted=wire->formatted;
            if(wire->formatted && !(reading_rich.plain=_wcsdup(clip_job.text)))return 0;
        }else if(n){
            if(p[n-1])return 0;
            char *str=_strdup((const char *)p);
            if(!str)return 0;
            if(i==1)reading_rich.html=str;else reading_rich.rtf=str;
        }
        remaining-=n;p+=n;
    }
    clip_job.snapshot.sequence=wire->sequence;
    clip_job.snapshot.valid=!clip_job.reading;
    return 1;
}

static DWORD WINAPI render_clipboard(LPVOID unused){
    (void)unused;
    SECURITY_ATTRIBUTES security={sizeof(security),NULL,TRUE};
    HANDLE map=CreateFileMappingW(INVALID_HANDLE_VALUE,&security,PAGE_READWRITE,0,sizeof(CLIP_WIRE),NULL);
    if(!map)return 1;
    STARTUPINFOEXW si={0};
    si.StartupInfo.cb=sizeof(si);
    SIZE_T bytes=0;
    InitializeProcThreadAttributeList(NULL,1,0,&bytes);
    si.lpAttributeList=malloc(bytes);
    int initialized=si.lpAttributeList && InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&bytes);
    wchar_t path[MAX_PATH],cmd[2*MAX_PATH];
    DWORD len=GetModuleFileNameW(g_instance,path,MAX_PATH);
    if(initialized && len && len<MAX_PATH &&
       UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,&map,sizeof(map),NULL,NULL)){
        wchar_t *base=wcsrchr(path,L'\\');
        if(base && base-path<MAX_PATH-20 && _wcsicmp(base+1,L"KeySwitchFix.exe"))
            wcscpy(base+1,L"KeySwitchFix.exe");
        swprintf(cmd,2*MAX_PATH,L"\"%ls\" --ksf-clip %llu %d",path,(unsigned long long)(UINT_PTR)map,clip_job.reading);
        PROCESS_INFORMATION pi;
        if(CreateProcessW(path,cmd,NULL,NULL,TRUE,EXTENDED_STARTUPINFO_PRESENT|CREATE_NO_WINDOW,NULL,NULL,&si.StartupInfo,&pi)){
            CloseHandle(pi.hThread);
            DWORD code=1;
            if(WaitForSingleObject(pi.hProcess,READ_TIMEOUT_MS)!=WAIT_OBJECT_0){
                clip_job.timeout=1;
                TerminateProcess(pi.hProcess,5);
                WaitForSingleObject(pi.hProcess,250);
            }else if(GetExitCodeProcess(pi.hProcess,&code) && !code){
                CLIP_WIRE *data=MapViewOfFile(map,FILE_MAP_READ,0,0,sizeof(CLIP_WIRE));
                if(data){
                    if(!decode_reader(data)){
                        clipboard_snapshot_free(&clip_job.snapshot);
                        rich_release(&reading_rich);
                        if(clip_job.text)HeapFree(GetProcessHeap(),0,clip_job.text);
                        clip_job.text=NULL;
                    }
                    UnmapViewOfFile(data);
                }
            }
            CloseHandle(pi.hProcess);
        }
    }
    if(initialized)DeleteProcThreadAttributeList(si.lpAttributeList);
    free(si.lpAttributeList);
    CloseHandle(map);
    return 0;
}
