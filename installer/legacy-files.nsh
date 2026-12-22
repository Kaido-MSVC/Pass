; Files installed by Pass v2.0 Plus that v2.0.1 Plus no longer ships.
; Listed by name on purpose: no wildcards, no recursive deletion.
; When a later version retires more files, append them here.
!macro PASS_DELETE_LEGACY_FILES
 Delete "$INSTDIR\D3Dcompiler_47.dll"
 Delete "$INSTDIR\opengl32sw.dll"
 Delete "$INSTDIR\Qt6Network.dll"
 Delete "$INSTDIR\generic\qtuiotouchplugin.dll"
 Delete "$INSTDIR\imageformats\qgif.dll"
 Delete "$INSTDIR\imageformats\qicns.dll"
 Delete "$INSTDIR\imageformats\qjpeg.dll"
 Delete "$INSTDIR\imageformats\qtga.dll"
 Delete "$INSTDIR\imageformats\qtiff.dll"
 Delete "$INSTDIR\imageformats\qwbmp.dll"
 Delete "$INSTDIR\imageformats\qwebp.dll"
 Delete "$INSTDIR\LICENSES\LLVM-3.6-LICENSE.txt"
 Delete "$INSTDIR\LICENSES\LLVM-supplemental-notices.txt"
 Delete "$INSTDIR\LICENSES\Mesa-llvmpipe.txt"
 Delete "$INSTDIR\LICENSES\Microsoft-Windows-SDK-license.rtf"
 Delete "$INSTDIR\LICENSES\Microsoft-Windows-SDK-REDIST.txt"
 Delete "$INSTDIR\LICENSES\Microsoft-Windows-SDK-third-party-notices.rtf"
 Delete "$INSTDIR\LICENSES\qt-third-party\qtimageformats-attribution-libtiff.html"
 Delete "$INSTDIR\LICENSES\qt-third-party\qtimageformats-attribution-libwebp.html"
 Delete "$INSTDIR\LICENSES\qt-third-party\qtnetwork-attribution-libpsl.html"
 Delete "$INSTDIR\LICENSES\qt-third-party\qtnetwork-attribution-psl-data.html"
 Delete "$INSTDIR\networkinformation\qnetworklistmanager.dll"
 Delete "$INSTDIR\tls\qcertonlybackend.dll"
 Delete "$INSTDIR\tls\qschannelbackend.dll"
!macroend
!macro PASS_REMOVE_LEGACY_DIRS
 RMDir "$INSTDIR\networkinformation"
 RMDir "$INSTDIR\tls"
 RMDir "$INSTDIR\generic"
!macroend
