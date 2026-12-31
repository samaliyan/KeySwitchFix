/* Dashboard adapter. Native control IDs are explicitly allowlisted. Never
   forward arbitrary window messages or paths from the renderer. */
typedef struct { wchar_t *s; size_t used,cap; int failed; } ADV_TEXT;
static void adv_field(ADV_TEXT *t,const wchar_t *s,wchar_t separator){
    if(t->failed)return;
    if(t->used+wcslen(s)+2>t->cap){t->failed=1;return;}
    t->s[t->used++]=separator;
    while(*s){wchar_t c=*s++;t->s[t->used++]=c==10||c==13||c==9?L' ':c;}
    t->s[t->used]=0;
}
static void adv_number(ADV_TEXT *t,int i,wchar_t sep){
    wchar_t n[24];swprintf(n,24,L"%d",i);adv_field(t,n,sep);
}
static void adv_label(ADV_TEXT *t,int id,const wchar_t *label){
    adv_number(t,id,L'\n');adv_field(t,label,L'\t');
}
static int adv_digit(wchar_t c,int max){return c>=L'0' && c<=L'0'+max;}
static const int adv_checks[]={102,108,114,115,116,117,140,141,144,145,0};
static const int adv_lists[]={101,142,143,104,107,109,0};
static const int adv_actions[]={118,149,160,161,162,0};
static int adv_has(const int *ids,int id){
    for(;*ids;ids++)if(*ids==id)return 1;
    return 0;
}
static void adv_control(ADV_TEXT *out,HWND parent,int id){
    HWND h=GetDlgItem(parent,id);
    wchar_t text[2048]={0};
    GetWindowTextW(h,text,2048);
    int list=adv_has(adv_lists,id)||id==609||id==631||(id>=611&&id<=613);
    adv_label(out,id,text);
    adv_number(out,!!IsWindowEnabled(h),L'\t');
    adv_number(out,list?(int)SendMessageW(h,CB_GETCURSEL,0,0):(int)SendMessageW(h,BM_GETCHECK,0,0),L'\t');
    if(list){
        int count=(int)SendMessageW(h,CB_GETCOUNT,0,0);
        for(int i=0;i<count;i++){
            LRESULT n=SendMessageW(h,CB_GETLBTEXTLEN,i,0);
            if(n<0 || n>=2048){out->failed=1;return;}
            SendMessageW(h,CB_GETLBTEXT,i,(LPARAM)text);
            adv_field(out,text,L'\t');
        }
    }
}
/* Change just the requested setting, using the same normalization, persistence
   and pair swap logic as the tray and native settings model. */
static int adv_main(int id,const wchar_t *arg){
    HWND h=GetDlgItem(g_window,id);
    if(!h || !IsWindowEnabled(h))return 0;
    if(adv_has(adv_actions,id)){
        if(*arg)return 0;
        SendMessageW(g_window,WM_COMMAND,id,0);return 1;
    }
    if(id==103){
        if(wcslen(arg)>511 || wcspbrk(arg,L"\r\n\t"))return 0;
        SetWindowTextW(h,arg);
    }else if(adv_has(adv_checks,id)){
        if(!adv_digit(*arg,1)||arg[1])return 0;
        SendMessageW(h,BM_SETCHECK,*arg-L'0',0);
    }else if(adv_has(adv_lists,id)){
        wchar_t *end;
        long i=wcstol(arg,&end,10);
        if(end==arg || *end || i<0 || i>=SendMessageW(h,CB_GETCOUNT,0,0))return 0;
        SendMessageW(h,CB_SETCURSEL,i,0);
    }else return 0;
    apply_controls();
    update_controls_from_settings();
    return !g_startup_registry_failed;
}
static int adv_editor(HWND w,int id,const wchar_t *arg){
    if(id==600){
        if(wcslen(arg)!=10 || !adv_digit(arg[8],2) || !adv_digit(arg[9],3))return 0;
        for(int i=0;i<8;i++)if(!adv_digit(arg[i],1))return 0;
        for(int i=0;i<7;i++)CheckDlgButton(w,option_ids[i],arg[i]-L'0');
        CheckDlgButton(w,632,arg[7]-L'0');
        SendDlgItemMessageW(w,609,CB_SETCURSEL,arg[8]-L'0',0);
        SendDlgItemMessageW(w,631,CB_SETCURSEL,arg[9]-L'0',0);
        SendMessageW(w,WM_COMMAND,IDOK,0);
        return 1;
    }
    if(id==615||id==616){
        if(wcslen(arg)<9 || wcslen(arg)>131 || !adv_digit(arg[0],2) ||
            !adv_digit(arg[1],4)||!adv_digit(arg[2],3)||!adv_digit(arg[3],1)||
            wcspbrk(arg+4,L"\t\r\n"))return 0;
        SetDlgItemTextW(w,610,arg+4);
        for(int j=0;j<3;j++)SendDlgItemMessageW(w,611+j,CB_SETCURSEL,arg[j]-L'0',0);
        CheckDlgButton(w,614,arg[3]-L'0');
        profile_action(w,id==616);return 1;
    }
    if(id==622||id==623){
        const wchar_t *word=arg;
        rename_from[0]=0;
        if(id==623){
            const wchar_t *tab=wcschr(arg,L'\t');
            if(!tab || tab==arg || tab-arg>KS_MAX_WORD)return 0;
            wmemcpy(rename_from,arg,tab-arg);rename_from[tab-arg]=0;word=tab+1;
        }
        if(!*word || wcslen(word)>KS_MAX_WORD || wcspbrk(word,L"\r\n\t"))return 0;
        SetDlgItemTextW(w,620,word);
    }else if(id==624){
        /* Resolve exact words, never stale numeric list indices. */
        while(*arg){
            wchar_t item[KS_MAX_WORD+1];
            size_t n=wcscspn(arg,L"\t");
            if(!n || n>KS_MAX_WORD)return 0;
            wmemcpy(item,arg,n);item[n]=0;
            LRESULT index=SendDlgItemMessageW(w,621,LB_FINDSTRINGEXACT,(WPARAM)-1,(LPARAM)item);
            if(index==LB_ERR)return 0;
            SendDlgItemMessageW(w,621,LB_SETSEL,TRUE,index);
            arg+=n;if(*arg)arg++;
        }
    }else if((id!=625 && id!=626 && id!=627 && id!=605)||*arg)return 0;
    SendMessageW(w,WM_COMMAND,id,0);
    return 1;
}

static void advanced_request(const wchar_t *cmd){
    static int busy;
    if(busy || !view || !adv_digit(*cmd,6) || cmd[1]!=L' ')return;
    int tab=*cmd-L'0';
    wchar_t *end;
    long id=wcstol(cmd+2,&end,10);
    if(end==cmd+2 || id<0 || id>700 || (*end && *end!=L' '))return;
    const wchar_t *arg=*end?end+1:end;
    ADV_TEXT out={NULL,0,98304,0};
    out.s=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,out.cap*sizeof(wchar_t));
    if(!out.s)return;
    busy=1;
    EnterCriticalSection(&engine_lock);
    resync_after_contention();
    int ok=1;
    HWND w=NULL;
    wchar_t message[1024]={0};
    if(tab==3 || tab==4 || tab==5){
        /* The editor resource is an invisible scratch model for existing
           transactions. It never enters a modal loop or gets displayed. */
        w=CreateDialogParamW(g_instance,MAKEINTRESOURCEW(580),NULL,studio_proc,0);
        if(!w)ok=0;
        else if(id){
            SetDlgItemTextW(w,630,L"");
            file_picker_owner=dash;
            ok=adv_editor(w,(int)id,arg);
            file_picker_owner=NULL;
            GetDlgItemTextW(w,630,message,1024);
            if(!*message && id==600)safe_copy(message,1024,TR(L"Setting applied."));
        }
    }else if(id){
        ok=adv_main((int)id,arg);
        if(ok && !adv_has(adv_actions,(int)id))GetWindowTextW(g_activity_label,message,1024);
    }
    if(!id && !tab)refresh_language_lists();

    if(tab==2 || tab==6)update_diagnostics_ui();
    out.used=(size_t)swprintf(out.s,out.cap,L"ADV%d",tab);
    adv_label(&out,0,ok?message:TR(L"Check settings folder and language packs."));
    for(int i=0;i<4;i++)adv_label(&out,900+i,TR(g_page_names[i]));
    adv_label(&out,904,TR(L"Application profiles"));
    adv_label(&out,905,TR(L"My words"));
    adv_label(&out,906,locales[ui_index].label[15]);
    adv_label(&out,907,TR(L"Convert selected text: hotkey unavailable"));
    if(tab<3 || tab==6){
        static const int items[]={101,142,143,104,107,102,108,144,145,103,
            109,114,115,116,117,118,140,141,149,161,162,163,160,165,110,111,112,113,119,0};
        for(int i=0;items[i];i++){
            int k=items[i];
            if((tab!=6 && (k==165 || (k>=110 && k<=113) || k==119)) ||
               (tab!=0 && k==103))continue;
            adv_control(&out,g_window,k);
        }
        for(int i=0;i<g_row_label_count;i++){
            wchar_t label[256]={0};GetWindowTextW(g_row_labels[i],label,256);
            adv_label(&out,800+i,label);
        }
        int hint_id=950;
        for(int i=0;i<g_page_count[tab==6?3:tab];i++){
            HWND c=g_page_controls[tab==6?3:tab][i];
            if(GetDlgCtrlID(c)==0 && GetWindowTextLengthW(c)>60){
                wchar_t hint[1024];GetWindowTextW(c,hint,1024);adv_label(&out,hint_id++,hint);
            }
        }
    }
    if(w){
        static const int studio_ids[]={601,602,603,604,605,606,607,608,609,611,612,613,614,615,616,
            622,623,624,625,626,627,631,632,700,702,703,704,705,706,707,708,709,710,711,735,IDOK,0};
        for(int i=0;studio_ids[i];i++)adv_control(&out,w,studio_ids[i]);
        if(tab==3 && diagnostics_mode)adv_label(&out,930,why_last);
        if(tab==4){
            for(int i=0;i<profile_count;i++){
                PROFILE_RULE *r=&profiles[i];
                adv_label(&out,1000+i,r->app);
                adv_number(&out,r->layout,L'\t');adv_number(&out,r->spelling,L'\t');
                adv_number(&out,r->language,L'\t');adv_number(&out,r->learning,L'\t');
            }
        }
        if(tab==5){
            for(int i=0;i<g_personal_vocabulary.count;i++)
                adv_label(&out,2000+i,g_personal_vocabulary.entries[i].text);
        }
        if(tab==5)adv_label(&out,931,TR(L"Double-click a word to rename it. Ctrl or Shift selects multiple entries."));
        DestroyWindow(w);
    }
    LeaveCriticalSection(&engine_lock);
    if(view && !out.failed)view->lpVtbl->PostWebMessageAsString(view,out.s);
    HeapFree(GetProcessHeap(),0,out.s);
    busy=0;
    dash_sync(out.failed?L"error":L"tick");
}
