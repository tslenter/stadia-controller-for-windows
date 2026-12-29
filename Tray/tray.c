#define _WIN32_WINNT 0x0601
#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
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
static int displayed=-99,lastPower=-1,power=0,lastUsb=-1,usb=0;
static HANDLE device=INVALID_HANDLE_VALUE;
static BOOL fast;
static const WCHAR* txt(const WCHAR*,const WCHAR*);
static int query(void){
 unsigned char data[9]={0};
 if(!HidD_GetFeature(device,data,9))return -3;
 int level=parseMeter(data,9);
 if(level!=-3&&data[5]==2){
  power=meterPower(data[7]);usb=meterUsb(data[7]);fast=(data[7]&8)!=0;
  if((data[7]&12)==12&&level!=-2){
   if((INT_PTR)ShellExecuteW(NULL,L"open",L"steam://open/main",NULL,NULL,SW_SHOWNORMAL)<=32)
    MessageBoxW(NULL,txt(L"Could not open Steam.",L"Steam openen mislukt."),NAME,MB_ICONWARNING);
  }
 }
 return level;
}
static const WCHAR* txt(const WCHAR*en,const WCHAR*du){return nl?du:en;}
static int readBattery(void){
 power=usb=0;fast=FALSE;
 if(device!=INVALID_HANDLE_VALUE){
  int value=query();if(value!=-3)return value;
  CloseHandle(device);device=INVALID_HANDLE_VALUE;
 }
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
    device=h;result=query();if(result==-3)device=INVALID_HANDLE_VALUE;
   }
   HidD_FreePreparsedData(prep);
  }
  if(device!=INVALID_HANDLE_VALUE)break;
  CloseHandle(h);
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
 HBRUSH bg=CreateSolidBrush(value<0?RGB(73,79,99):value<10?RGB(184,25,48):value<20?RGB(179,75,0):RGB(0,93,76));
 FillRect(dc,&r,bg);DeleteObject(bg);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
 HFONT f=CreateFontW(value==100?-27:-39,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Arial");
 HGDIOBJ of=SelectObject(dc,f);DrawTextW(dc,s,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 SelectObject(dc,of);SelectObject(dc,old);DeleteObject(f);
 if(value>=0&&value<100&&(power==1||power==4)){
  POINT bolt[]={{37,0},{47,0},{42,8},{48,8},{35,22},{38,12},{32,12}};
  HBRUSH yellow=CreateSolidBrush(RGB(255,230,60));
  HGDIOBJ ob=SelectObject(dc,yellow),op=SelectObject(dc,GetStockObject(BLACK_PEN));
  SelectObject(dc,image);Polygon(dc,bolt,7);SelectObject(dc,old);
  SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(yellow);
 }
 ICONINFO ii={TRUE,0,0,mask,image};HICON ico=CreateIconIndirect(&ii);
 DeleteObject(image);DeleteObject(mask);DeleteDC(dc);ReleaseDC(NULL,screen);return ico;
}
static void refresh(void){
 int n=readBattery();
 SetTimer(ni.hWnd,1,fast?250:2000,NULL);
 if(n==displayed&&added&&lastPower==power&&lastUsb==usb)return;
 lastPower=power;lastUsb=usb;
 if(ni.hIcon)DestroyIcon(ni.hIcon);
 ni.hIcon=number(n);
 if(n>=0)swprintf(ni.szTip,128,L"Stadia  \x2022  %d%%",n);
 else lstrcpynW(ni.szTip,n==-3?txt(L"Connect a Stadia 1.7 puck",L"Sluit een Stadia 1.7-puck aan"):n==-2?txt(L"Stadia controller offline",L"Stadia-controller offline"):txt(L"Waiting for a battery reading",L"Wachten op batterijmeting"),128);
 if(n>=0)lstrcatW(ni.szTip,n==100?txt(L" - Full",L" - Vol"):power==4?txt(L" - Probably charging",L" - Waarschijnlijk aan het opladen"):power==1?txt(L" - Charging",L" - Bezig met opladen"):power?txt(L" - Discharging",L" - Ontladen"):txt(L" - Charging status unknown",L" - Laadstatus onbekend"));
 if(n>=0||n==-1)lstrcatW(ni.szTip,usb==1?txt(L" - USB power connected",L" - USB-voeding aangesloten"):usb==2?txt(L" - No USB power",L" - Geen USB-voeding"):txt(L" - USB power unknown",L" - USB-voeding onbekend"));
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
// Use the same per-user shortcut as the installer, including browser and language.
static void openConfig(HWND w){
 WCHAR link[MAX_PATH];
 const WCHAR suffix[]=L"\\Stadia Controller for Windows\\Stadia Controller for Windows.lnk";
 if(SUCCEEDED(SHGetFolderPathW(NULL,CSIDL_PROGRAMS,NULL,SHGFP_TYPE_CURRENT,link))
    && lstrlenW(link)+ARRAYSIZE(suffix)<=ARRAYSIZE(link)){
  lstrcatW(link,suffix);
  if((INT_PTR)ShellExecuteW(w,L"open",link,NULL,NULL,SW_SHOWNORMAL)>32)return;
 }
 MessageBoxW(w,txt(L"Cannot open the wizard. Run setup again to restore the Start menu shortcut.",
   L"Kan de wizard niet openen. Voer de installatie opnieuw uit om de snelkoppeling in Start te herstellen."),
   L"Stadia Battery",MB_ICONWARNING);
}
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){
 static BOOL skipUp=FALSE;
 if(m==taskbar&&taskbar){added=FALSE;refresh();return 0;}
 switch(m){
 case WM_TIMER:
  if(wp==1){refresh();return 0;}
  if(wp==2){KillTimer(w,2);PostMessageW(w,TRAY,1,WM_CONTEXTMENU);}
  return 0;
 case TRAY:
  if(lp==WM_LBUTTONDOWN){skipUp=FALSE;return 0;}
  if(lp==WM_LBUTTONDBLCLK){
   KillTimer(w,2);skipUp=TRUE;openConfig(w);return 0;
  }
  if(lp==WM_LBUTTONUP){
   if(skipUp){skipUp=FALSE;return 0;}
   // Wait until a double-click has been ruled out.
   SetTimer(w,2,GetDoubleClickTime()+25,NULL);return 0;
  }
  if(lp==WM_RBUTTONUP||lp==WM_CONTEXTMENU){
   KillTimer(w,2);
   HMENU menu=CreatePopupMenu();POINT pt;GetCursorPos(&pt);
   AppendMenuW(menu,MF_DISABLED,0,ni.szTip);
   AppendMenuW(menu,MF_SEPARATOR,0,NULL);
   AppendMenuW(menu,0,4,txt(L"Open configuration",L"Configuratie openen"));
   SetMenuDefaultItem(menu,4,FALSE);
   AppendMenuW(menu,0,1,txt(L"Refresh",L"Vernieuwen"));
   AppendMenuW(menu,startup()?MF_CHECKED:0,2,txt(L"Start at sign-in",L"Starten bij aanmelden"));
   AppendMenuW(menu,0,3,txt(L"Exit",L"Afsluiten"));
   SetForegroundWindow(w);int id=TrackPopupMenu(menu,TPM_RIGHTBUTTON|TPM_RETURNCMD,pt.x,pt.y,0,w,NULL);
   DestroyMenu(menu);PostMessageW(w,WM_NULL,0,0);
   if(id==4)openConfig(w);
   if(id==1)refresh();if(id==2)toggle(w);if(id==3)DestroyWindow(w);
  }return 0;
 case WM_DESTROY:if(device!=INVALID_HANDLE_VALUE)CloseHandle(device);Shell_NotifyIconW(NIM_DELETE,&ni);if(ni.hIcon)DestroyIcon(ni.hIcon);PostQuitMessage(0);return 0;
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
 refresh();
 MSG msg;while(GetMessageW(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 CloseHandle(lock);return 0;
}
