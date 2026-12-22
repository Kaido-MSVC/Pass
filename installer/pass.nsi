Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "legacy-files.nsh"
; deploy.ps1 passes PASS_VERSION (from CMakeLists.txt) and VC_REDIST.
!ifndef PASS_VERSION
 !error "Run deploy.ps1, or pass /DPASS_VERSION=x.y.z and /DVC_REDIST=path."
!endif
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\PassLocal"
Name "Pass 安全密碼產生器 v${PASS_VERSION} Plus"
VIProductVersion "${PASS_VERSION}.0"
VIAddVersionKey "ProductName" "Pass v${PASS_VERSION} Plus"
VIAddVersionKey "ProductVersion" "${PASS_VERSION} Plus"
VIAddVersionKey "FileVersion" "${PASS_VERSION} Plus"
VIAddVersionKey "FileDescription" "Pass v${PASS_VERSION} Plus Setup"
VIAddVersionKey "CompanyName" "Kaido-MSVC"
VIAddVersionKey "LegalCopyright" "Copyright (c) 2026 Kaido-MSVC"
OutFile "..\dist\installer\Pass-${PASS_VERSION}-Plus-win64-setup.exe"
InstallDir "$PROGRAMFILES64\Pass"
RequestExecutionLevel admin
!define MUI_ICON "..\resources\app.ico"
!define MUI_UNICON "..\resources\app.ico"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE.txt"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "TradChinese"
Function .onInit
 ${IfNot} ${RunningX64}
  MessageBox MB_ICONSTOP "本程式需要 64 位元 Windows。"
  Abort
 ${EndIf}
 SetRegView 64
FunctionEnd
Section "Pass" SEC_MAIN
 SetShellVarContext all
 InitPluginsDir
 SetOutPath "$PLUGINSDIR"
 File "/oname=vc_redist.x64.exe" "${VC_REDIST}"
 ExecWait '"$PLUGINSDIR\vc_redist.x64.exe" /install /quiet /norestart' $0
 ${If} $0 == 3010
  SetRebootFlag true
 ${ElseIf} $0 != 0
 ${AndIf} $0 != 1638
  MessageBox MB_ICONSTOP "VC++ 執行階段安裝失敗（代碼 $0）。"
  Abort
 ${EndIf}
 SetOutPath "$INSTDIR"
 File /r "..\dist\portable-v${PASS_VERSION}-Plus\*.*"
 ; Upgrade: remove only the files listed by name; the old uninstaller is never run.
 ClearErrors
 !insertmacro PASS_DELETE_LEGACY_FILES
 ${If} ${Errors}
  MessageBox MB_OK|MB_ICONEXCLAMATION "部分舊版檔案仍在使用中，未能移除。請關閉 Pass 後重新執行安裝程式。" /SD IDOK
 ${EndIf}
 !insertmacro PASS_REMOVE_LEGACY_DIRS
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 CreateDirectory "$SMPROGRAMS\Pass"
 CreateShortcut "$SMPROGRAMS\Pass\Pass.lnk" "$INSTDIR\Pass.exe"
 CreateShortcut "$DESKTOP\Pass.lnk" "$INSTDIR\Pass.exe"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "Pass v${PASS_VERSION} Plus 安全密碼產生器"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${PASS_VERSION} Plus"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "Kaido-MSVC"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\Pass.exe"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
 WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
 WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
SectionEnd
Section "Uninstall"
 SetShellVarContext all
 SetRegView 64
 !insertmacro PASS_DELETE_LEGACY_FILES
 !insertmacro PASS_REMOVE_LEGACY_DIRS
 !include "uninstall-files.nsh"
 Delete "$INSTDIR\Uninstall.exe"
 RMDir "$INSTDIR"
 Delete "$SMPROGRAMS\Pass\Pass.lnk"
 RMDir "$SMPROGRAMS\Pass"
 Delete "$DESKTOP\Pass.lnk"
 DeleteRegKey HKLM "${UNINSTALL_KEY}"
SectionEnd
