Unicode true
RequestExecutionLevel user
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!include "StrFunc.nsh"
${StrRep}
Name "Stadia Controller for Windows"
OutFile "..\downloads\StadiaController-Windows-Setup-1.9.exe"
InstallDir "$LOCALAPPDATA\Programs\Stadia Controller for Windows"
BrandingText "Stadia Controller for Windows  /  XInput 1.9"
SetCompressor /SOLID lzma
VIProductVersion "1.9.0.0"
VIAddVersionKey "ProductVersion" "1.9"
VIAddVersionKey "ProductName" "Stadia Controller for Windows"
VIAddVersionKey "FileDescription" "Stadia Controller for Windows Setup"
VIAddVersionKey "LegalCopyright" "OpenPuck contributors • AGPL-3.0"
VIAddVersionKey "FileVersion" "1.9"
!define MUI_ICON "Studio.ico"
!define MUI_UNICON "Studio.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "Wizard.bmp"
!define MUI_WELCOMEPAGE_TITLE "$(Welcome)"
!define MUI_WELCOMEPAGE_TEXT "$(Intro)"
!insertmacro MUI_PAGE_WELCOME
!define MUI_COMPONENTSPAGE_NODESC
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_FUNCTION Launch
!define MUI_FINISHPAGE_RUN_TEXT "$(LaunchWizard)"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!define MUI_LANGDLL_WINDOWTITLE "Stadia Controller for Windows"
!define MUI_LANGDLL_INFO "Choose your language / Kies je taal"
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Dutch"
LangString Welcome ${LANG_ENGLISH} "Welcome to Stadia Controller for Windows"
LangString Welcome ${LANG_DUTCH} "Welkom bij Stadia Controller for Windows"
LangString Intro ${LANG_ENGLISH} "Your controller needs Google’s Bluetooth firmware. The offline wizard runs in Edge or Chrome. Setup installs the wizard, firmware and manuals. It does not flash your puck.$\r$\n$\r$\nClose any earlier version of the wizard before continuing."
LangString Intro ${LANG_DUTCH} "Je Stadia-controller moet de Bluetooth-firmware van Google hebben.$\r$\n$\r$\nDe wizard gebruikt Edge of Chrome en werkt offline. Je krijgt de configurator, firmware en handleiding. De installatie verandert niets op je puck.$\r$\n$\r$\nSluit een eerdere versie van de wizard voordat je verdergaat."
LangString LaunchWizard ${LANG_ENGLISH} "Open the setup wizard"
LangString LaunchWizard ${LANG_DUTCH} "Open de configuratiewizard"
LangString BrowserRequired ${LANG_ENGLISH} "Install Microsoft Edge or Google Chrome in its default folder and try again."
LangString BrowserRequired ${LANG_DUTCH} "De wizard heeft Microsoft Edge of Google Chrome nodig. Installeer een van beide in de standaardmap en probeer het opnieuw."
LangString CoreFiles ${LANG_ENGLISH} "Setup wizard, firmware and manuals"
LangString CoreFiles ${LANG_DUTCH} "Configurator, firmware en handleiding"
LangString DesktopLink ${LANG_ENGLISH} "Create a desktop shortcut"
LangString DesktopLink ${LANG_DUTCH} "Snelkoppeling op het bureaublad"
LangString TrayOption ${LANG_ENGLISH} "Battery in taskbar (x64, start at sign-in)"
LangString TrayOption ${LANG_DUTCH} "Batterij in taakbalk (x64, bij aanmelden)"
!define RUN "Software\Microsoft\Windows\CurrentVersion\Run"
!macro StopMeter
 FindWindow $0 "StadiaBatteryWindow12" "StadiaBattery"
 ${If} $0 != 0
  SendMessage $0 0x0010 0 0 /TIMEOUT=2500
  Sleep 300
 ${EndIf}
!macroend
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\StadiaControllerWindows"
Var Browser
Var Args
Var Locale
Function un.onInit
 ReadRegStr $LANGUAGE HKCU "${KEY}" "Language"
FunctionEnd
Function .onInit
 StrCpy $LANGUAGE ${LANG_ENGLISH}
 !insertmacro MUI_LANGDLL_DISPLAY
 StrCpy $Locale "en"
 StrCmp $LANGUAGE ${LANG_DUTCH} 0 +2
 StrCpy $Locale "nl"
!macro TryBrowser path
 StrCpy $Browser "${path}"
 IfFileExists "$Browser" found
!macroend
 !insertmacro TryBrowser "$PROGRAMFILES32\Microsoft\Edge\Application\msedge.exe"
 !insertmacro TryBrowser "$PROGRAMFILES64\Microsoft\Edge\Application\msedge.exe"
 !insertmacro TryBrowser "$LOCALAPPDATA\Microsoft\Edge\Application\msedge.exe"
 !insertmacro TryBrowser "$PROGRAMFILES64\Google\Chrome\Application\chrome.exe"
 !insertmacro TryBrowser "$PROGRAMFILES32\Google\Chrome\Application\chrome.exe"
 !insertmacro TryBrowser "$LOCALAPPDATA\Google\Chrome\Application\chrome.exe"
 MessageBox MB_ICONSTOP "$(BrowserRequired)"
 Abort
 found:
 ReadRegStr $0 HKCU "${KEY}" "DisplayVersion"
 ${If} $0 != ""
  IfFileExists "$DESKTOP\Stadia Controller for Windows.lnk" +2 0
  SectionSetFlags 1 0
  ReadRegStr $0 HKCU "${RUN}" "StadiaBattery"
  ${If} $0 != ""
   SectionSetFlags 2 1
  ${EndIf}
 ${EndIf}
FunctionEnd
Function Launch
 ExecShell "open" "$SMPROGRAMS\Stadia Controller for Windows\Stadia Controller for Windows.lnk"
FunctionEnd
Section "$(CoreFiles)"
 SectionIn RO
 SetOutPath "$INSTDIR"
 !insertmacro StopMeter
 DeleteRegValue HKCU "${RUN}" "StadiaBattery"
 Delete "$INSTDIR\Stadia-XInput-nRF52840-1.1.uf2"
 Delete "$INSTDIR\Stadia-XInput-nRF52840-1.2.uf2"
 Delete "$INSTDIR\Stadia-XInput-nRF52840-1.3.uf2"
 ${If} ${RunningX64}
  File "StadiaBattery.exe"
  CreateDirectory "$SMPROGRAMS\Stadia Controller for Windows"
  CreateShortCut "$SMPROGRAMS\Stadia Controller for Windows\Stadia Battery.lnk" "$INSTDIR\StadiaBattery.exe" "$Locale" "$INSTDIR\Studio.ico"
 ${EndIf}
 Delete "$INSTDIR\Stadia-XInput-nRF52840-1.0.uf2"
 File "Studio.html"
 File "Studio.js"
 File "Keys.js"
 File "Health.js"
 Delete "$INSTDIR\Stadia-XInput-nRF52840-1.8.uf2"
 Delete "$INSTDIR\Stadia-XInput-nRF52840-1.7.uf2"
 Delete "$INSTDIR\Stadia-XInput-nRF52840-1.6.uf2"
 File "Diagnostics.html"
 Delete "$INSTDIR\Stadia-XInput-nRF52840-1.4.uf2"
 Delete "$INSTDIR\Stadia-XInput-nRF52840-1.5.uf2"
 File "Pad.svg"
 File "Manual.txt"
 File "Studio.ico"
 File "..\downloads\Stadia-XInput-nRF52840-1.9.uf2"
 File "Handleiding.txt"
 File /oname=LICENSE.txt "..\LICENSE"
 ${StrRep} $1 "$INSTDIR" "\" "/"
 ${StrRep} $1 "$1" "%" "%25"
 ${StrRep} $1 "$1" "#" "%23"
 ${StrRep} $1 "$1" " " "%20"
 StrCpy $Args '--app="file:///$1/Studio.html#$Locale"'
 CreateDirectory "$SMPROGRAMS\Stadia Controller for Windows"
 CreateShortCut "$SMPROGRAMS\Stadia Controller for Windows\Stadia Controller for Windows.lnk" "$Browser" "$Args" "$INSTDIR\Studio.ico"
 CreateShortCut "$SMPROGRAMS\Stadia Controller for Windows\Firmware.lnk" "$INSTDIR"
 CreateShortCut "$SMPROGRAMS\Stadia Controller for Windows\Handleiding.lnk" "$INSTDIR\Handleiding.txt"
 CreateShortCut "$SMPROGRAMS\Stadia Controller for Windows\Stadia Diagnostics.lnk" "$Browser" '--app="file:///$1/Diagnostics.html#$Locale"' "$INSTDIR\Studio.ico"
 CreateShortCut "$SMPROGRAMS\Stadia Controller for Windows\Manual.lnk" "$INSTDIR\Manual.txt"
 WriteRegStr HKCU "${KEY}" "Language" "$LANGUAGE"
 CreateShortCut "$SMPROGRAMS\Stadia Controller for Windows\Connection Health.lnk" "$Browser" '--app="file:///$1/Studio.html#health-$Locale"' "$INSTDIR\Studio.ico"
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 WriteRegStr HKCU "${KEY}" "DisplayName" "Stadia Controller for Windows"
 WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\Studio.ico"
 WriteRegStr HKCU "${KEY}" "DisplayVersion" "1.9"
 WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
 Delete "$DESKTOP\Stadia Controller for Windows.lnk"
SectionEnd
Section "$(DesktopLink)"
 CreateShortCut "$DESKTOP\Stadia Controller for Windows.lnk" "$Browser" "$Args" "$INSTDIR\Studio.ico"
SectionEnd
Section /o "$(TrayOption)" Tray
 ${If} ${RunningX64}
  WriteRegStr HKCU "${RUN}" "StadiaBattery" '"$INSTDIR\StadiaBattery.exe" $Locale'
  Exec '"$INSTDIR\StadiaBattery.exe" $Locale'
 ${EndIf}
SectionEnd
Section "Uninstall"
 Delete "$SMPROGRAMS\Stadia Controller for Windows\Connection Health.lnk"
 DeleteRegValue HKCU "Software\StadiaControllerWindows" "Alerts"
 DeleteRegKey /ifempty HKCU "Software\StadiaControllerWindows"
 !insertmacro StopMeter
 DeleteRegValue HKCU "${RUN}" "StadiaBattery"
 Delete "$SMPROGRAMS\Stadia Controller for Windows\Stadia Battery.lnk"
 Delete "$INSTDIR\StadiaBattery.exe"
 Delete "$INSTDIR\Manual.txt"
 Delete "$SMPROGRAMS\Stadia Controller for Windows\Stadia Diagnostics.lnk"
 Delete "$SMPROGRAMS\Stadia Controller for Windows\Manual.lnk"
 Delete "$DESKTOP\Stadia Controller for Windows.lnk"
 Delete "$SMPROGRAMS\Stadia Controller for Windows\Stadia Controller for Windows.lnk"
 Delete "$SMPROGRAMS\Stadia Controller for Windows\Firmware.lnk"
 Delete "$SMPROGRAMS\Stadia Controller for Windows\Handleiding.lnk"
 RMDir "$SMPROGRAMS\Stadia Controller for Windows"
 Delete "$INSTDIR\Studio.html"
 Delete "$INSTDIR\Studio.js"
 Delete "$INSTDIR\Keys.js"
 Delete "$INSTDIR\Health.js"
 Delete "$INSTDIR\Diagnostics.html"
 Delete "$INSTDIR\Pad.svg"
 Delete "$INSTDIR\Studio.ico"
 Delete "$INSTDIR\Stadia-XInput-nRF52840-1.9.uf2"
 Delete "$INSTDIR\Handleiding.txt"
 Delete "$INSTDIR\LICENSE.txt"
 Delete "$INSTDIR\Uninstall.exe"
 RMDir "$INSTDIR"
 DeleteRegKey HKCU "${KEY}"
SectionEnd