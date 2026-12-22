Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "legacy-files.nsh"
; deploy.ps1 passes PASS_VERSION (from CMakeLists.txt) and VC_REDIST.
!ifndef PASS_VERSION
 !error "Run deploy.ps1, or pass /DPASS_VERSION=x.y.z and /DVC_REDIST=path."
!endif
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\PassLocal"
!include "install-checks.nsh"
Var WelcomeText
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
; A skipped file would leave a broken program that still reaches the finish page.
AllowSkipFiles off
!define MUI_ICON "..\resources\app.ico"
!define MUI_UNICON "..\resources\app.ico"
!define MUI_WELCOMEPAGE_TEXT "$WelcomeText"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE.txt"
!define MUI_COMPONENTSPAGE_SMALLDESC
!define MUI_COMPONENTSPAGE_TEXT_TOP "勾選想要安裝的元件，取消勾選不想安裝的元件。"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW ComponentsShow
!insertmacro MUI_PAGE_COMPONENTS
!define MUI_PAGE_CUSTOMFUNCTION_PRE DirectoryPre
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE DirectoryLeave
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "啟動 Pass"
!define MUI_FINISHPAGE_RUN_FUNCTION LaunchPass
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "TradChinese"
Function .onInit
 ${IfNot} ${RunningX64}
  MessageBox MB_ICONSTOP "本程式需要 64 位元 Windows。" /SD IDOK
  Abort
 ${EndIf}
 SetRegView 64
 Call FindExistingInstall
 ${If} $Upgrade = 1
  StrCpy $WelcomeText "這台電腦已安裝 Pass，這次會升級為 v${PASS_VERSION} Plus。$\r$\n$\r$\n你的設定會保留，程式會沿用原本的位置：$\r$\n$INSTDIR$\r$\n$\r$\n請先關閉 Pass，再按「下一步」繼續。"
  Return
 ${EndIf}
 StrCpy $WelcomeText "這個精靈會引導你安裝 Pass v${PASS_VERSION} Plus。$\r$\n$\r$\n你可以選擇是否建立桌面捷徑，以及要安裝到哪個資料夾。$\r$\n$\r$\n按「下一步」繼續。"
 ${If} ${Silent}
  ; Nobody can answer the warning of the folder page, so never mix with other files.
  Call InstallDirHasFiles
  ${If} $0 = 1
   SetErrorLevel 2
   Quit
  ${EndIf}
 ${EndIf}
FunctionEnd
Function ComponentsShow
 ; An upgrade skips the folder page, so this button starts the installation.
 ${If} $Upgrade = 1
  GetDlgItem $0 $HWNDPARENT 1
  SendMessage $0 ${WM_SETTEXT} 0 "STR:$(^InstallBtn)"
 ${EndIf}
FunctionEnd
Function DirectoryPre
 ${If} $Upgrade = 1
  Abort
 ${EndIf}
FunctionEnd
Function DirectoryLeave
 Call InstallDirHasFiles
 ${If} $0 = 1
 ${AndIf} ${Cmd} `MessageBox MB_YESNO|MB_ICONEXCLAMATION|MB_DEFBUTTON2 "這個資料夾已存在，而且不是空的：$\r$\n$INSTDIR$\r$\n$\r$\n安裝時會覆寫同名檔案（例如 README.md），解除安裝時也會刪除它們。$\r$\n$\r$\n仍要安裝到這裡嗎？按「否」可返回修改位置。" IDNO`
  Abort
 ${EndIf}
FunctionEnd
; Setup runs elevated. Explorer starts Pass with the normal rights of the user.
Function LaunchPass
 Exec '"$WINDIR\explorer.exe" "$INSTDIR\Pass.exe"'
FunctionEnd
Section "Pass 主程式（必要）" SEC_MAIN
 SectionIn RO
 !insertmacro PASS_REQUIRE_CLOSED
 SetShellVarContext all
 InitPluginsDir
 SetOutPath "$PLUGINSDIR"
 File "/oname=vc_redist.x64.exe" "${VC_REDIST}"
 ExecWait '"$PLUGINSDIR\vc_redist.x64.exe" /install /quiet /norestart' $0
 ${If} $0 == 3010
  SetRebootFlag true
 ${ElseIf} $0 != 0
 ${AndIf} $0 != 1638
  MessageBox MB_ICONSTOP "VC++ 執行階段安裝失敗（代碼 $0）。" /SD IDOK
  SetErrorLevel 2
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
 WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "Pass v${PASS_VERSION} Plus 安全密碼產生器"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${PASS_VERSION} Plus"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "Kaido-MSVC"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\Pass.exe"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
 WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
 WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
SectionEnd
; Left unchecked, an existing shortcut is not touched.
Section "桌面捷徑" SEC_DESKTOP
 SetShellVarContext all
 SetOutPath "$INSTDIR"
 CreateShortcut "$DESKTOP\Pass.lnk" "$INSTDIR\Pass.exe"
SectionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
 !insertmacro MUI_DESCRIPTION_TEXT ${SEC_MAIN} "Pass 程式、授權文件、開始功能表捷徑與 Microsoft VC++ 執行階段。"
 !insertmacro MUI_DESCRIPTION_TEXT ${SEC_DESKTOP} "在桌面建立 Pass 捷徑。升級時取消勾選，不會刪除已有的捷徑。"
!insertmacro MUI_FUNCTION_DESCRIPTION_END
Section "Uninstall"
 SetShellVarContext all
 SetRegView 64
 !insertmacro PASS_REQUIRE_CLOSED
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
