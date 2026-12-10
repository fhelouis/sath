; FCP SATH - setup per Windows (NSIS, compilato sul Mac con makensis), 09/12/2026. AGPL-3.0-only
; - plugin VST3 nella cartella comune C:\Program Files\Common Files\VST3 (tutte le DAW la controllano);
; - README, LEGGIMI, LICENSE e l'installer di FCP Factory in C:\Program Files\FCP SATH, con il disinstallatore;
; - alla fine propone FCP Factory (niente domanda nelle installazioni silenziose).
; makensis -DVERSION=1.0.0 -DSRC=<cartella con FCP SATH.vst3, i txt e FCP-Factory-win-setup.exe> -DOUT=<setup.exe> sath-setup.nsi
Unicode true
SetCompressor /SOLID lzma
!include "MUI2.nsh"
!include "x64.nsh"
Name "FCP SATH ${VERSION}"
OutFile "${OUT}"
InstallDir "$PROGRAMFILES64\FCP SATH"
RequestExecutionLevel admin
BrandingText "Feliciano Chiriaco Plugins"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "FCP SATH"
VIAddVersionKey "CompanyName" "Feliciano Chiriaco Plugins"
VIAddVersionKey "FileDescription" "FCP SATH setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "(c) 2026 Feliciano Chiriaco Plugins - AGPL-3.0-only"
!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_LICENSE "${SRC}\README - License and privacy.txt"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Italian"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "FCP SATH needs 64-bit Windows 10 or 11. / FCP SATH richiede Windows 10 o 11 a 64 bit."
    Abort
  ${EndIf}
  SetRegView 64
FunctionEnd

Section "FCP SATH"
  SetShellVarContext all
  SetOutPath "$INSTDIR"
  File "${SRC}\README - License and privacy.txt"
  File "${SRC}\LEGGIMI - Licenza e privacy.txt"
  File "${SRC}\LICENSE.txt"
  File "${SRC}\FCP-Factory-win-setup.exe"
  CreateDirectory "$COMMONFILES64\VST3"
  RMDir /r "$COMMONFILES64\VST3\FCP SATH.vst3"
  SetOutPath "$COMMONFILES64\VST3"
  File /r "${SRC}\FCP SATH.vst3"
  WriteUninstaller "$INSTDIR\Uninstall FCP SATH.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP SATH" "DisplayName" "FCP SATH"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP SATH" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP SATH" "Publisher" "Feliciano Chiriaco Plugins"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP SATH" "URLInfoAbout" "https://felicianochiriaco.it/software-sath.html"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP SATH" "UninstallString" '"$INSTDIR\Uninstall FCP SATH.exe"'
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP SATH" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP SATH" "NoRepair" 1
  IfSilent done
  MessageBox MB_YESNO|MB_ICONQUESTION "Install FCP Factory too? It is the free app to download and update all FCP software, manuals, patches and tutorials.$\r$\n$\r$\nInstallare anche FCP Factory? È l'app gratuita per scaricare e aggiornare tutti i software FCP, i manuali, le patch e i tutorial." IDNO done
  Exec '"$INSTDIR\FCP-Factory-win-setup.exe"'
  done:
SectionEnd

Section "Uninstall"
  SetShellVarContext all
  SetRegView 64
  RMDir /r "$COMMONFILES64\VST3\FCP SATH.vst3"
  Delete "$INSTDIR\README - License and privacy.txt"
  Delete "$INSTDIR\LEGGIMI - Licenza e privacy.txt"
  Delete "$INSTDIR\LICENSE.txt"
  Delete "$INSTDIR\FCP-Factory-win-setup.exe"
  Delete "$INSTDIR\Uninstall FCP SATH.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP SATH"
SectionEnd
