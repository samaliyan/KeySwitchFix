/* Shared native surfaces. Keep real button controls and standard keyboard,
   accessibility and high contrast behavior, even without the web runtime. */
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
static int native_dark, native_contrast;
#define PAPER (native_dark?RGB(28,40,61):RGB(255,255,255))
#define INK (native_dark?RGB(237,243,255):RGB(23,36,64))
#define SOFT (native_dark?RGB(49,57,88):RGB(238,239,255))
#define BRAND RGB(80,82,206)
static void native_palette(HWND w,int dark){
    HIGHCONTRASTW hc={0};hc.cbSize=sizeof(hc);
    native_contrast=SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0) && (hc.dwFlags&HCF_HIGHCONTRASTON);
    native_dark=dark && !native_contrast;
    BOOL mode=native_dark;
    DwmSetWindowAttribute(w,20,&mode,sizeof(mode));
    for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)){
        wchar_t cls[32]={0};GetClassNameW(c,cls,32);
        if(!lstrcmpiW(cls,L"Button") || !lstrcmpiW(cls,L"ComboBox") || !lstrcmpiW(cls,L"Edit") || !lstrcmpiW(cls,L"ListBox"))
            SetWindowTheme(c,native_dark?L"DarkMode_Explorer":NULL,NULL);
    }
}
static INT_PTR native_dialog(HWND w,UINT m,WPARAM p,LPARAM l,int primary){
    if(native_contrast)return 0;
    if(m==WM_CTLCOLORDLG || m==WM_CTLCOLORSTATIC || m==WM_CTLCOLORBTN ||
       m==WM_CTLCOLOREDIT || m==WM_CTLCOLORLISTBOX){
        HDC dc=(HDC)p;
        COLORREF bg=(m==WM_CTLCOLOREDIT || m==WM_CTLCOLORLISTBOX)?SOFT:PAPER;
        SetTextColor(dc,INK);SetBkColor(dc,bg);SetDCBrushColor(dc,bg);
        return (INT_PTR)GetStockObject(DC_BRUSH);
    }
    if(m!=WM_NOTIFY || !l)return 0;
    NMCUSTOMDRAW *a=(NMCUSTOMDRAW*)l;
    if(a->hdr.code!=NM_CUSTOMDRAW || a->dwDrawStage!=CDDS_PREPAINT)return 0;
    HWND c=a->hdr.hwndFrom;wchar_t cls[32]={0},caption[512];
    GetClassNameW(c,cls,32);
    if(lstrcmpiW(cls,L"Button") || (GetWindowLongW(c,GWL_STYLE)&BS_TYPEMASK)>BS_DEFPUSHBUTTON)return 0;
    int main_action=GetDlgCtrlID(c)==primary,hot=a->uItemState&CDIS_HOT;
    int disabled=a->uItemState&CDIS_DISABLED;
    HDC dc=a->hdc;RECT r=a->rc;
    int saved=SaveDC(dc);
    if(!saved)return 0;
    SelectObject(dc,GetStockObject(DC_BRUSH));SelectObject(dc,GetStockObject(NULL_PEN));
    SetDCBrushColor(dc,PAPER);FillRect(dc,&r,GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc,disabled?SOFT:(a->uItemState&CDIS_SELECTED)?RGB(61,59,171):
        main_action?(hot?RGB(65,62,182):BRAND):hot?(native_dark?RGB(69,78,115):RGB(216,220,255)):SOFT);
    int radius=(r.bottom-r.top)/2;
    RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);
    GetWindowTextW(c,caption,512);SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,disabled?(native_dark?RGB(175,190,215):RGB(99,115,141)):
        (main_action || (a->uItemState&CDIS_SELECTED))?RGB(255,255,255):INK);
    SelectObject(dc,(HFONT)SendMessageW(c,WM_GETFONT,0,0));
    DrawTextW(dc,caption,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    if(a->uItemState&CDIS_FOCUS){InflateRect(&r,-4,-4);DrawFocusRect(dc,&r);}
    RestoreDC(dc,saved);
    SetWindowLongPtrW(w,DWLP_MSGRESULT,CDRF_SKIPDEFAULT);return TRUE;
}
