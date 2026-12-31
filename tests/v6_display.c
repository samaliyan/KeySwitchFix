/* Exercise actual settings controls without taking input or showing windows. */
#define WinMain app_entry
#include "../src/app.c"
#undef WinMain
int main(void){
    g_instance=GetModuleHandleW(NULL);
    InitCommonControls();
    if(!GetCurrentDirectoryW(MAX_PATH,g_data_directory))return 2;
    wcscpy(g_settings.language_first,L"en");
    wcscpy(g_settings.language_second,L"fa");
    if(!apply_language_pair())return 2;
    int bad=0,checked=0;
    int sizes[]={96,120,144,192};
    swprintf(multi_path,MAX_PATH,L"%ls\\dist\\appearance-%lu.ini",g_data_directory,GetCurrentProcessId());
    for(int dark=0;dark<2;dark++){
      if(!WritePrivateProfileStringW(L"Manager",L"Dark",dark?L"1":L"0",multi_path))return 2;
      for(int i=0;i<LANG_COUNT;i++)for(int d=0;d<4;d++){
        ui_index=i;
        g_monitor_dpi=g_dpi=sizes[d];
        int width=scale(UI_CLIENT_WIDTH),height=scale(UI_CLIENT_HEIGHT);
        HWND w=CreateWindowExW(locales[i].rtl?WS_EX_LAYOUTRTL:0,L"STATIC",L"",WS_POPUP,
            0,0,width,height,NULL,NULL,g_instance,NULL);
        if(!w)return 2;
        g_window=w;
        create_ui(w);
        if(!native_contrast && dark!=native_dark)bad++;
        int start=bad,children=0;
        for(int p=0;p<UI_PAGES;p++){
            show_page(p);
            if(!g_page_count[p] || !IsWindow(g_nav[p]))bad++;
            for(int j=0;j<UI_PAGES;j++)for(int k=0;k<g_page_count[j];k++)
                if(!!(GetWindowLongPtrW(g_page_controls[j][k],GWL_STYLE)&WS_VISIBLE)!=(j==p))bad++;
        }
        for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)){
            RECT r;
            if(!GetWindowRect(c,&r))return 2;
            MapWindowPoints(NULL,w,(POINT*)&r,2);
            if(IsRectEmpty(&r)||r.left<0||r.top<0||r.right>width||r.bottom>height){
                if(bad<10)printf("Bounds id=%d %ld,%ld-%ld,%ld\n",GetDlgCtrlID(c),r.left,r.top,r.right,r.bottom);
                bad++;
            }
            children++;
        }
        if(children<20)bad++;
        checked+=children;
        printf("UI %ls dpi=%d controls=%d errors=%d\n",locales[i].code,g_dpi,children,bad-start);
        destroy_ui(w);DestroyWindow(w);g_window=NULL;
    }
    }
    DeleteFileW(multi_path);
    release_language_pair();
    printf("Total controls=%d errors=%d\n",checked,bad);
    return bad?1:0;
}
