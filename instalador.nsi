; Instalador do RichSong (NSIS) — gerado no Linux pelo cross-compile (compilar-linux.sh).
; Instala na pasta do usuário, sem pedir administrador.
Unicode true
!include "MUI2.nsh"
!ifndef DEPLOY
  !define DEPLOY "build-win\deploy"
!endif
!ifndef SAIDA
  !define SAIDA "dist\RichSong-Instalador.exe"
!endif
!define VERSAO "1.1.0"
Name "RichSong"
OutFile "${SAIDA}"
InstallDir "$LOCALAPPDATA\RichSong"
RequestExecutionLevel user
SetCompressor /SOLID lzma
!define MUI_ICON "${ICONE}"
!define MUI_UNICON "${ICONE}"
!define MUI_FINISHPAGE_RUN "$INSTDIR\RichSong.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Abrir o RichSong e conectar ao meu perfil"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "PortugueseBR"
VIProductVersion "${VERSAO}.0"
VIAddVersionKey /LANG=${LANG_PORTUGUESEBR} "ProductName" "RichSong"
VIAddVersionKey /LANG=${LANG_PORTUGUESEBR} "FileDescription" "Instalador do RichSong"
VIAddVersionKey /LANG=${LANG_PORTUGUESEBR} "FileVersion" "${VERSAO}"
VIAddVersionKey /LANG=${LANG_PORTUGUESEBR} "CompanyName" "RichSong"
VIAddVersionKey /LANG=${LANG_PORTUGUESEBR} "LegalCopyright" "RichSong"

Section
  nsExec::Exec 'taskkill /IM RichSong.exe /F'
  Sleep 500
  SetOutPath "$INSTDIR"
  File /r "${DEPLOY}\*"
  WriteUninstaller "$INSTDIR\Desinstalar.exe"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "RichSong" '"$INSTDIR\RichSong.exe"'
  CreateShortcut "$SMPROGRAMS\RichSong.lnk" "$INSTDIR\RichSong.exe"
  !define UN "Software\Microsoft\Windows\CurrentVersion\Uninstall\RichSong"
  WriteRegStr HKCU "${UN}" "DisplayName" "RichSong"
  WriteRegStr HKCU "${UN}" "DisplayVersion" "${VERSAO}"
  WriteRegStr HKCU "${UN}" "Publisher" "RichSong"
  WriteRegStr HKCU "${UN}" "DisplayIcon" "$INSTDIR\RichSong.exe"
  WriteRegStr HKCU "${UN}" "UninstallString" '"$INSTDIR\Desinstalar.exe"'
  WriteRegDWORD HKCU "${UN}" "NoModify" 1
  WriteRegDWORD HKCU "${UN}" "NoRepair" 1
  ; Atualização automática (instalador rodado com /S pelo próprio app): abre o programa de novo.
  IfSilent 0 +2
    Exec '"$INSTDIR\RichSong.exe"'
SectionEnd

Section "Uninstall"
  nsExec::Exec 'taskkill /IM RichSong.exe /F'
  Sleep 500
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "RichSong"
  DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\RichSong"
  Delete "$SMPROGRAMS\RichSong.lnk"
  RMDir /r "$INSTDIR"
SectionEnd
