; Checks shared by the wizard pages, silent mode and the uninstaller.
; Needs LogicLib, UNINSTALL_KEY and the 64-bit registry view.
Var Upgrade

; Upgrades in place: sets $Upgrade to 1 and $INSTDIR to the folder already in use.
; Otherwise $INSTDIR keeps the default (or /D=) and the user picks a folder.
Function FindExistingInstall
 StrCpy $Upgrade 0
 ReadRegStr $0 HKLM "${UNINSTALL_KEY}" "UninstallString"
 ${If} $0 == ""
  Return
 ${EndIf}
 ClearErrors
 ReadRegStr $0 HKLM "${UNINSTALL_KEY}" "InstallLocation"
 ${If} ${Errors}
  ; v2.0 Plus wrote no InstallLocation and always used this folder.
  StrCpy $0 "$PROGRAMFILES64\Pass"
 ${EndIf}
 ClearErrors
 StrCpy $1 $0 2 1
 StrCpy $2 $0 2
 ${If} $1 == ":\"
 ${OrIf} $2 == "\\"
  ${If} ${FileExists} "$0\Pass.exe"
   StrCpy $Upgrade 1
   StrCpy $INSTDIR $0
  ${EndIf}
 ${EndIf}
FunctionEnd

; Leaves 1 in $0 when $INSTDIR exists and holds anything, otherwise 0.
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

; A running program cannot be opened for writing. Nothing is written or closed by force.
!macro PASS_REQUIRE_CLOSED
 ${Do}
  ${IfNot} ${FileExists} "$INSTDIR\Pass.exe"
   ${ExitDo}
  ${EndIf}
  ClearErrors
  FileOpen $0 "$INSTDIR\Pass.exe" a
  ${IfNot} ${Errors}
   FileClose $0
   ${ExitDo}
  ${EndIf}
  ${If} ${Cmd} `MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "Pass 正在執行，或 Pass.exe 被其他程式使用中。$\r$\n$\r$\n請先關閉 Pass，再按「重試」。" /SD IDCANCEL IDCANCEL`
   SetErrorLevel 2
   Abort "Pass 正在執行，已取消。"
  ${EndIf}
 ${Loop}
 ClearErrors
!macroend
