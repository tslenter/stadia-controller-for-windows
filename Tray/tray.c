#define _WIN32_WINNT 0x0601
#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <stdio.h>
#include "meter.h"
#define CLASS L"StadiaBatteryWindow12"
#define RUN L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define NAME L"StadiaBattery"
#define TRAY (WM_APP+10)
static NOTIFYICONDATAW ni;
static UINT taskbar;
static BOOL nl,added;
static int displayed=-99;
static const WCHAR* txt(const WCHAR*en,const WCHAR*du){return nl?du:en;}
static int readBattery(void){
 GUID g; HidD_GetHidGuid(&g);
 HDEVINFO devices=SetupDiGetClassDevsW(&g,NULL,NULL,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE);
 if(devices==INVALID_HANDLE_VALUE)return -3;
 SP_DEVICE_INTERFACE_DATA iface={.cbSize=sizeof(iface)};
 int result=-3;
 for(DWORD i=0;SetupDiEnumDeviceInterfaces(devices,NULL,&g,i,&iface);i++){
  DWORD size=0;
  SetupDiGetDeviceInterfaceDetailW(devices,&iface,NULL,0,&size,NULL);
  if(size<sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W))continue;
  PSP_DEVICE_INTERFACE_DETAIL_DATA_W d=calloc(1,size);
  if(!d)break;
  d->cbSize=sizeof(*d);
  HANDLE h=INVALID_HANDLE_VALUE;
  if(SetupDiGetDeviceInterfaceDetailW(devices,&iface,d,size,NULL,NULL)){
   CharLowerBuffW(d->DevicePath,lstrlenW(d->DevicePath));
   if(wcsstr(d->DevicePath,L"vid_045e&pid_0e60"))
    h=CreateFileW(d->DevicePath,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
  }
  free(d);
  if(h==INVALID_HANDLE_VALUE)continue;
  PHIDP_PREPARSED_DATA prep;
  if(HidD_GetPreparsedData(h,&prep)){
   HIDP_CAPS caps;
   if(HidP_GetCaps(prep,&caps)==HIDP_STATUS_SUCCESS && caps.UsagePage==0xff52&&caps.Usage==1&&caps.FeatureReportByteLength==9){
    unsigned char data[9]={0};
    if(HidD_GetFeature(h,data,9))result=parseMeter(data,9);
   }
   HidD_FreePreparsedData(prep);
  }
  CloseHandle(h);
  if(result>=0)break;
 }
 SetupDiDestroyDeviceInfoList(devices);
 return result;
}
static HICON number(int value){
 WCHAR s[8]=L"--"; if(value>=0)swprintf(s,8,L"%d",value);
 HDC screen=GetDC(NULL),dc=CreateCompatibleDC(screen);
 HBITMAP image=CreateCompatibleBitmap(screen,48,48),mask=CreateBitmap(48,48,1,1,NULL);
 HGDIOBJ old=SelectObject(dc,mask);PatBlt(dc,0,0,48,48,BLACKNESS);
 SelectObject(dc,image);
 RECT r={0,0,48,48};
 HBRUSH bg=CreateSolidBrush(value<0?RGB(73,79,99):value<=20?RGB(175,46,9):RGB(0,93,76));
 FillRect(dc,&r,bg);DeleteObject(bg);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
 HFONT f=CreateFontW(value==100?-27:-39,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Arial");
 HGDIOBJ of=SelectObject(dc,f);DrawTextW(dc,s,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 SelectObject(dc,of);SelectObject(dc,old);DeleteObject(f);
 ICONINFO ii={TRUE,0,0,mask,image};HICON ico=CreateIconIndirect(&ii);
 DeleteObject(image);DeleteObject(mask);DeleteDC(dc);ReleaseDC(NULL,screen);return ico;
}
static void refresh(void){
 int n=readBattery();
 if(n==displayed&&added)return;
 if(ni.hIcon)DestroyIcon(ni.hIcon);
 ni.hIcon=number(n);
 if(n>=0)swprintf(ni.szTip,128,L"Stadia  \x2022  %d%%",n);
 else lstrcpynW(ni.szTip,n==-3?txt(L"Connect a Stadia 1.2 puck",L"Sluit een Stadia 1.2-puck aan"):n==-2?txt(L"Stadia controller offline",L"Stadia-controller offline"):txt(L"Waiting for a battery reading",L"Wachten op batterijmeting"),128);
 added=Shell_NotifyIconW(added?NIM_MODIFY:NIM_ADD,&ni);displayed=n;
}
static BOOL startup(void){
 return RegGetValueW(HKEY_CURRENT_USER,RUN,NAME,RRF_RT_REG_SZ,NULL,NULL,NULL)==ERROR_SUCCESS;
}
static void toggle(HWND w){
 LONG e;
 if(startup())e=RegDeleteKeyValueW(HKEY_CURRENT_USER,RUN,NAME);
 else{
  WCHAR file[MAX_PATH],cmd[MAX_PATH+16];
  if(GetModuleFileNameW(NULL,file,MAX_PATH)>=MAX_PATH)return;
  swprintf(cmd,MAX_PATH+16,L"\"%ls\" %ls",file,nl?L"nl":L"en");
  e=RegSetKeyValueW(HKEY_CURRENT_USER,RUN,NAME,REG_SZ,cmd,(lstrlenW(cmd)+1)*sizeof(WCHAR));
 }
 if(e!=ERROR_SUCCESS)MessageBoxW(w,txt(L"Could not change startup.",L"Automatisch starten wijzigen mislukt."),NAME,MB_ICONWARNING);
}
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){
 if(m==taskbar&&taskbar){added=FALSE;refresh();return 0;}
 switch(m){
 case WM_TIMER:refresh();return 0;
 case TRAY:
  if(lp==WM_RBUTTONUP||lp==WM_LBUTTONUP){
   HMENU menu=CreatePopupMenu();POINT pt;GetCursorPos(&pt);
   AppendMenuW(menu,MF_DISABLED,0,ni.szTip);
   AppendMenuW(menu,0,1,txt(L"Refresh",L"Vernieuwen"));
   AppendMenuW(menu,startup()?MF_CHECKED:0,2,txt(L"Start at sign-in",L"Starten bij aanmelden"));
   AppendMenuW(menu,0,3,txt(L"Exit",L"Afsluiten"));
   SetForegroundWindow(w);int id=TrackPopupMenu(menu,TPM_RIGHTBUTTON|TPM_RETURNCMD,pt.x,pt.y,0,w,NULL);
   DestroyMenu(menu);PostMessageW(w,WM_NULL,0,0);
   if(id==1)refresh();if(id==2)toggle(w);if(id==3)DestroyWindow(w);
  }return 0;
 case WM_DESTROY:Shell_NotifyIconW(NIM_DELETE,&ni);if(ni.hIcon)DestroyIcon(ni.hIcon);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(w,m,wp,lp);
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,LPWSTR cmd,int show){
 HANDLE lock=CreateMutexW(NULL,FALSE,L"Local\\StadiaBattery1");
 if(!lock||GetLastError()==ERROR_ALREADY_EXISTS)return 0;
 nl=wcsstr(cmd,L"nl")!=NULL;
 WNDCLASSW c={.hInstance=h,.lpszClassName=CLASS,.lpfnWndProc=proc};
 if(!RegisterClassW(&c))return 1;
 HWND w=CreateWindowExW(0,CLASS,NAME,0,0,0,0,0,NULL,NULL,h,NULL);
 if(!w)return 1;
 taskbar=RegisterWindowMessageW(L"TaskbarCreated");
 ni.cbSize=sizeof(ni);ni.hWnd=w;ni.uID=1;ni.uCallbackMessage=TRAY;ni.uFlags=NIF_MESSAGE|NIF_TIP|NIF_ICON;
 refresh();SetTimer(w,1,5000,NULL);
 MSG msg;while(GetMessageW(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 CloseHandle(lock);return 0;
}
