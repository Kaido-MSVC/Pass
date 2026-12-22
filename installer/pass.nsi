Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
!include "legacy-files.nsh"
; deploy.ps1 passes /DPASS_VERSION from CMakeLists.txt project(VERSION).
!ifndef PASS_VERSION
  !error "Build with makensis /DPASS_VERSION=x.y.z (run deploy.ps1)."
!endif
!define PASS_AUTHOR "Kaido-MSVC"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Pass-SSLLocal"
Name "Pass-SSL 安全密碼產生器 v${PASS_VERSION}"
VIProductVersion "${PASS_VERSION}.0"
VIAddVersionKey "ProductName" "Pass-SSL"
VIAddVersionKey "CompanyName" "${PASS_AUTHOR}"
VIAddVersionKey "ProductVersion" "${PASS_VERSION}"
VIAddVersionKey "FileVersion" "${PASS_VERSION}"
VIAddVersionKey "FileDescription" "Pass-SSL v${PASS_VERSION} Setup"
VIAddVersionKey "LegalCopyright" "Copyright (C) 2026 ${PASS_AUTHOR}"
OutFile "..\dist\installer\Pass-SSL-${PASS_VERSION}-win64-setup.exe"
; NSIS does not tell a script whether /D= was given. This spelling of the default folder
; differs from the normal one, so finding it unchanged in .onInit means "no /D=".
; Its last part is also the folder name that "Browse" appends.
!define DIR_NOT_GIVEN "$PROGRAMFILES64\.\Pass-SSL"
InstallDir "${DIR_NOT_GIVEN}"
AllowRootDirInstall false
RequestExecutionLevel admin
!define MUI_ICON "..\resources\app.ico"
!define MUI_UNICON "..\resources\app.ico"
Var Upgrade ; 1 = update the registered installation in place
Var DirGiven ; 1 = /D= was given
Var WelcomeText
!define MUI_WELCOMEPAGE_TEXT "$WelcomeText"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE.txt"
!define MUI_COMPONENTSPAGE_SMALLDESC
!define MUI_COMPONENTSPAGE_TEXT_TOP "勾選想要安裝的元件，取消勾選不想安裝的元件。"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW ComponentsShow
!insertmacro MUI_PAGE_COMPONENTS
!define MUI_DIRECTORYPAGE_TEXT_TOP "Pass-SSL 會安裝到下列資料夾。要安裝到其他位置，請按「瀏覽」。$\r$\n$\r$\n提示：Program Files 以外的位置，可能允許一般使用者修改程式檔案。"
!define MUI_PAGE_CUSTOMFUNCTION_PRE DirectoryPre
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE DirectoryLeave
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "啟動 Pass-SSL"
!define MUI_FINISHPAGE_RUN_FUNCTION LaunchPass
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
 StrCpy $Upgrade 0
 StrCpy $DirGiven 0
 ${If} $INSTDIR == "${DIR_NOT_GIVEN}"
  StrCpy $INSTDIR "$PROGRAMFILES64\Pass-SSL"
 ${Else}
  StrCpy $DirGiven 1
  StrCpy $0 $INSTDIR
  Call CleanPath
  ${If} $0 == ""
   MessageBox MB_OK|MB_ICONSTOP "無法安裝到這個位置：$\r$\n$INSTDIR$\r$\n$\r$\n請用 /D= 指定完整的資料夾路徑，不可使用磁碟根目錄。" /SD IDOK
   SetErrorLevel 2
   Quit
  ${EndIf}
  StrCpy $INSTDIR $0
 ${EndIf}
 ; /D= wins: another folder than the registered one is a new installation.
 Call FindRegisteredInstall
 ${If} $0 != ""
  ${If} $DirGiven = 0
  ${OrIf} $0 == $INSTDIR
   StrCpy $Upgrade 1
   StrCpy $INSTDIR $0
  ${EndIf}
 ${EndIf}
 ${If} $Upgrade = 1
  StrCpy $WelcomeText "這台電腦已安裝 Pass-SSL，這次會更新為 v${PASS_VERSION}，並沿用目前的位置：$\r$\n$INSTDIR$\r$\n$\r$\n若要換位置，請先解除安裝 Pass-SSL，再重新執行這個安裝程式。$\r$\n$\r$\n請先關閉 Pass-SSL，再按「下一步」繼續。"
  Return
 ${EndIf}
 StrCpy $WelcomeText "這個精靈會引導你安裝 Pass-SSL v${PASS_VERSION}。$\r$\n$\r$\n你可以選擇是否建立桌面捷徑，以及要安裝到哪個資料夾。$\r$\n$\r$\n請按「下一步」繼續。"
 ${If} ${Silent}
  ; Nobody can answer the warning of the folder page, so never mix with other files.
  Call InstallDirHasFiles
  ${If} $0 = 1
   SetErrorLevel 2
   Quit
  ${EndIf}
 ${EndIf}
FunctionEnd
; In and out: $0. Returns the normalized path without a trailing backslash, or "" when
; it is not absolute or is the root of a drive or network share. Changes $1 and $2.
Function CleanPath
 StrCpy $1 $0 2 1
 StrCpy $2 $0 2
 ${If} $1 != ":\"
 ${AndIf} $2 != "\\"
  StrCpy $0 ""
  Return
 ${EndIf}
 ; The trailing backslash also makes this work for folders that do not exist yet.
 GetFullPathName $0 "$0\"
 ${GetRoot} "$0" $1
 ${Do}
  StrCpy $2 $0 1 -1
  ${If} $2 != "\"
   ${ExitDo}
  ${EndIf}
  StrCpy $0 $0 -1
 ${Loop}
 ${If} $1 == ""
 ${OrIf} $0 == $1
  StrCpy $0 ""
 ${EndIf}
 ClearErrors
FunctionEnd
; Returns in $0 the folder of the registered installation, or "" when there is none, its
; path is invalid or Pass.exe is missing. Only reads the path; never runs the uninstaller.
Function FindRegisteredInstall
 ReadRegStr $0 HKLM "${UNINSTALL_KEY}" "InstallLocation"
 ${If} $0 == ""
  ; v2.2.7 and earlier registered only "<folder>\Uninstall.exe", in quotes.
  ReadRegStr $0 HKLM "${UNINSTALL_KEY}" "UninstallString"
  StrCpy $1 $0 1
  ${If} $1 == '"'
   StrCpy $0 $0 "" 1
  ${EndIf}
  StrCpy $1 $0 1 -1
  ${If} $1 == '"'
   StrCpy $0 $0 -1
  ${EndIf}
  StrCpy $1 $0 "" -14
  ${If} $1 != "\Uninstall.exe"
   StrCpy $0 ""
  ${Else}
   StrCpy $0 $0 -14
  ${EndIf}
 ${EndIf}
 Call CleanPath
 ${If} $0 != ""
 ${AndIfNot} ${FileExists} "$0\Pass.exe"
  StrCpy $0 ""
 ${EndIf}
 ClearErrors
FunctionEnd
; Returns 1 in $0 when $INSTDIR exists and holds anything, otherwise 0.
Function InstallDirHasFiles
 StrCpy $0 0
 ClearErrors
 FindFirst $1 $2 "$INSTDIR\*.*"
 ${IfNot} ${Errors}
  ${DoWhile} $2 != ""
   ${If} $2 != "."
   ${AndIf} $2 != ".."
    StrCpy $0 1
    ${ExitDo}
   ${EndIf}
   FindNext $1 $2
  ${Loop}
  FindClose $1
 ${EndIf}
 ClearErrors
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
 StrCpy $0 $INSTDIR
 Call CleanPath
 ${If} $0 == ""
  MessageBox MB_OK|MB_ICONSTOP "不能直接安裝到磁碟根目錄，請選擇或輸入一個資料夾。"
  Abort
 ${EndIf}
 StrCpy $INSTDIR $0
 Call InstallDirHasFiles
 ${If} $0 = 1
 ${AndIf} ${Cmd} `MessageBox MB_YESNO|MB_ICONEXCLAMATION|MB_DEFBUTTON2 "這個資料夾已存在，而且不是空的：$\r$\n$INSTDIR$\r$\n$\r$\n安裝時會覆寫同名檔案（例如 README.md），解除安裝時也會刪除它們。$\r$\n$\r$\n仍要安裝到這裡嗎？按「否」可返回修改位置。" IDNO`
  Abort
 ${EndIf}
FunctionEnd
; Setup runs elevated; Explorer starts Pass-SSL with the normal rights of the user.
Function LaunchPass
 Exec '"$WINDIR\explorer.exe" "$INSTDIR\Pass.exe"'
FunctionEnd
Section "Pass-SSL（必要）" SEC_MAIN
 SectionIn RO
 SetShellVarContext all
 ; NV-01: never execute code from the existing installation, even in Program Files.
 ; Overwrite from this installer and remove only the reviewed, embedded legacy list.
 ; No directory/registry supplied manifest, recursive deletion or deferred deletion.
 ClearErrors
 Delete "$INSTDIR\Uninstall.exe"
 IfErrors install_failed
 SetOverwrite on
 ClearErrors
 SetOutPath "$INSTDIR"
 File /r "..\dist\portable-v${PASS_VERSION}\*.*"
 IfErrors install_failed
 ClearErrors
 !insertmacro PASS_DELETE_LEGACY_FILES
 IfErrors install_failed
 !insertmacro PASS_REMOVE_LEGACY_DIRS
 ClearErrors
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 IfErrors install_failed
 CreateDirectory "$SMPROGRAMS\Pass-SSL"
 CreateShortcut "$SMPROGRAMS\Pass-SSL\Pass-SSL.lnk" "$INSTDIR\Pass.exe"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "Pass-SSL 安全密碼產生器"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${PASS_VERSION}"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "${PASS_AUTHOR}"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\Pass.exe"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
 WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
 WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
 WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
 Goto install_done
install_failed:
 SetErrorLevel 1
 MessageBox MB_OK|MB_ICONSTOP "無法更新 Pass-SSL 檔案。請關閉 Pass-SSL，確認目錄可寫入後重新執行安裝程式。" /SD IDOK
 Abort
install_done:
SectionEnd
Section "桌面捷徑" SEC_DESKTOP
 SetShellVarContext all
 CreateShortcut "$DESKTOP\Pass-SSL.lnk" "$INSTDIR\Pass.exe"
SectionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
 !insertmacro MUI_DESCRIPTION_TEXT ${SEC_MAIN} "Pass-SSL 程式、執行所需的 DLL、授權文件與開始功能表捷徑。"
 !insertmacro MUI_DESCRIPTION_TEXT ${SEC_DESKTOP} "在桌面建立 Pass-SSL 捷徑。更新時取消勾選，不會刪除已有的捷徑。"
!insertmacro MUI_FUNCTION_DESCRIPTION_END
Section "Uninstall"
 SetShellVarContext all
 SetRegView 64
 !insertmacro PASS_DELETE_LEGACY_FILES
 !include "uninstall-files.nsh"
 !insertmacro PASS_REMOVE_LEGACY_DIRS
 Delete "$INSTDIR\Uninstall.exe"
 RMDir "$INSTDIR"
 Delete "$SMPROGRAMS\Pass-SSL\Pass-SSL.lnk"
 RMDir "$SMPROGRAMS\Pass-SSL"
 Delete "$DESKTOP\Pass-SSL.lnk"
 DeleteRegKey HKLM "${UNINSTALL_KEY}"
SectionEnd
