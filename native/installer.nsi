Unicode True
!include "LogicLib.nsh"
!include "FileFunc.nsh"
!include "nsDialogs.nsh"
!include "x64.nsh"
!include "WinMessages.nsh"
!define BRAND "Aether Browser"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\AlyssonBrowser"
Name "${BRAND}"
VIProductVersion "1.0.0.10106"
VIAddVersionKey "ProductName" "Aether Browser"
VIAddVersionKey "FileDescription" "Aether Browser • Instalação"
VIAddVersionKey "FileVersion" "Beta 1.0"
VIAddVersionKey "ProductVersion" "Beta 1.0"
VIAddVersionKey "LegalCopyright" "Aether Browser"
Caption "${BRAND}    •    Instalação"
OutFile "../build/Alysson_Setup.exe"
Icon "app.ico"
UninstallIcon "app.ico"
InstallDir "$LOCALAPPDATA\Programs\Aether Browser"
InstallDirRegKey HKCU "${KEY}" "InstallLocation"
RequestExecutionLevel user
SetCompressor /SOLID lzma
ManifestDPIAware true
XPStyle on
SetFont "Segoe UI" 10
BrandingText "Aether Browser    /    Windows x64"
InstallColors E9F5FF 121926
ShowInstDetails nevershow
AutoCloseWindow false
Var upgrading
Var field
Var shortcut
Var makeLink
Var font
Var small
Var image
Var dialog
Var dest
Var launch
Page custom welcome leave
Page instfiles
Page custom finish endPage
UninstPage uninstConfirm
UninstPage instfiles
LoadLanguageFile "${NSISDIR}\Contrib\Language files\PortugueseBR.nlf"
Function .onInit
 ${IfNot} ${RunningX64}
 MessageBox MB_ICONSTOP "Esta edição requer Windows de 64 bits."
 Abort
 ${EndIf}
 StrCpy $makeLink 1
 StrCpy $upgrading 0
 ${GetParameters} $R0
 ClearErrors
 ${GetOptions} $R0 "/UPDATE" $R1
 ${IfNot} ${Errors}
  StrCpy $upgrading 1
  StrCpy $makeLink 0
  IfFileExists "$DESKTOP\${BRAND}.lnk" 0 +2
  StrCpy $makeLink 1
 ${EndIf}
 CreateFont $font "Segoe UI" 17 600
 CreateFont $small "Segoe UI" 9 400
FunctionEnd
Function paint
 SetCtlColors $HWNDPARENT EAF3FF 101620
 GetDlgItem $0 $HWNDPARENT 1028
 SetCtlColors $0 91A5B9 101620
 SetCtlColors $dialog EAF3FF 101620
FunctionEnd
Function welcome
 nsDialogs::Create 1018
 Pop $dialog
 Call paint
 ${NSD_CreateIcon} 5u 6u 27u 27u ""
 Pop $0
 ${NSD_SetIconFromInstaller} $0 $image
 ${NSD_CreateLabel} 37u 4u 245u 21u "${BRAND}"
 Pop $0
 SendMessage $0 ${WM_SETFONT} $font 1
 SetCtlColors $0 F1F5FF 101620
 ${NSD_CreateLabel} 38u 25u 252u 13u "Beta 1.0  ·  Windows x64"
 Pop $0
 SendMessage $0 ${WM_SETFONT} $small 1
 SetCtlColors $0 77EAD3 101620
 ${NSD_CreateLabel} 6u 44u 285u 32u "Abas verticais, bloqueio de rastreadores e downloads organizados. A suspensão de abas inativas ajuda a poupar memória e bateria."
 Pop $0
 SetCtlColors $0 D1DCEC 101620
 ${NSD_CreateLabel} 6u 79u 278u 12u "Local da instalação"
 Pop $0
 SetCtlColors $0 77EAD3 101620
 ${NSD_CreateDirRequest} 6u 93u 224u 16u "$INSTDIR"
 Pop $field
 SetCtlColors $field F2F6FF 202B3B
 ${NSD_CreateBrowseButton} 233u 92u 57u 18u "Alterar..."
 Pop $0
 ${NSD_OnClick} $0 browse
 ${NSD_CreateCheckbox} 6u 115u 279u 13u "Criar um atalho na área de trabalho"
 Pop $shortcut
 SetCtlColors $shortcut E8EFF9 101620
 ${NSD_SetState} $shortcut $makeLink
 ${NSD_CreateLabel} 6u 132u 285u 19u "Instalação para o usuário atual. Se necessário, o Microsoft Edge WebView2 será baixado pela internet."
 Pop $0
 SendMessage $0 ${WM_SETFONT} $small 1
 SetCtlColors $0 A7B8CD 101620
 GetDlgItem $0 $HWNDPARENT 1
 SendMessage $0 ${WM_SETTEXT} 0 "STR:Instalar"
 nsDialogs::Show
FunctionEnd
Function browse
 Pop $0
 ${NSD_GetText} $field $dest
 nsDialogs::SelectFolderDialog "Escolher pasta" "$dest"
 Pop $0
 ${If} $0 != error
 ${NSD_SetText} $field "$0\Aether Browser"
 ${EndIf}
FunctionEnd
Function leave
 ${NSD_GetText} $field $INSTDIR
 ${NSD_GetState} $shortcut $makeLink
 StrLen $0 $INSTDIR
 ${If} $0 < 4
 ${OrIf} $0 > 215
 MessageBox MB_ICONSTOP "Escolha uma pasta válida de até 215 caracteres."
 Abort
 ${EndIf}
 IfFileExists "$INSTDIR\Aether.exe" 0 ok
 ReadRegStr $0 HKCU "${KEY}" "InstallLocation"
 ${If} $0 != $INSTDIR
 MessageBox MB_ICONSTOP "Já existe um Aether.exe nessa pasta. Escolha outra pasta."
 Abort
 ${EndIf}
 ok:
FunctionEnd
Section
 SetShellVarContext current
 InitPluginsDir
 SetOutPath "$PLUGINSDIR"
 File "../build/Alysson.exe"
 File "../build/WebView2Loader.dll"
 DetailPrint "Verificando o WebView2..."
 StrCpy $1 2
 ClearErrors
 ExecWait '"$PLUGINSDIR\Alysson.exe" --check' $1
 IfErrors 0 +2
 StrCpy $1 2
 ${If} $1 != 0
 DetailPrint "Instalando o Microsoft Edge WebView2..."
 File /oname=WebView2Setup.exe "../build/setup.exe"
 ExecWait '"$PLUGINSDIR\WebView2Setup.exe" /silent /install' $2
 StrCpy $1 2
 ClearErrors
 ExecWait '"$PLUGINSDIR\Alysson.exe" --check' $1
 IfErrors 0 +2
 StrCpy $1 2
 ${If} $1 != 0
 MessageBox MB_ICONSTOP "O WebView2 não ficou disponível. Confira a internet e instale o runtime Evergreen x64 da Microsoft antes de tentar novamente."
 Abort
 ${EndIf}
 ${EndIf}
 ${If} $upgrading == 1
  StrCpy $R2 0
  waitExit:
  Sleep 500
  IntOp $R2 $R2 + 1
  ClearErrors
  FileOpen $0 "$INSTDIR\Aether.exe" a
  IfErrors stillBusy
  FileClose $0
  Goto installFiles
  stillBusy:
  IntCmp $R2 40 appBusy waitExit appBusy
 ${EndIf}
 IfFileExists "$INSTDIR\Aether.exe" 0 installFiles
 ClearErrors
 FileOpen $0 "$INSTDIR\Aether.exe" a
 IfErrors appBusy
 FileClose $0
 Goto installFiles
 appBusy:
 MessageBox MB_ICONSTOP "Feche o navegador e tente novamente."
 Abort
 installFiles:
 SetOutPath "$INSTDIR"
 SetOverwrite on
 File /oname=Manutencao.exe "../build/Alysson.exe"
 File /oname=Aether.exe "../build/Alysson.exe"
 File "../build/WebView2Loader.dll"
 File "WebView2-LICENSE.txt"
 File "WebView2-NOTICE.txt"
 File "LICENSES.txt"
 File "Guia.txt"
 !if /FileExists "../build/canal.json"
 File "../build/canal.json"
 !endif
 WriteUninstaller "$INSTDIR\Desinstalar.exe"
 Delete "$SMPROGRAMS\Alysson - Recuperacao.lnk"
 CreateShortcut "$SMPROGRAMS\${BRAND}.lnk" "$INSTDIR\Aether.exe"
 ${If} $makeLink == 1
 CreateShortcut "$DESKTOP\${BRAND}.lnk" "$INSTDIR\Aether.exe"
 ${EndIf}
 Delete "$SMPROGRAMS\Alysson's Browser.lnk"
 Delete "$DESKTOP\Alysson's Browser.lnk"
 WriteRegStr HKCU "${KEY}" "DisplayVersion" "Beta 1.0"
 WriteRegStr HKCU "Software\Classes\AetherHTML" "" "Aether Browser HTML"
 WriteRegStr HKCU "Software\Classes\AetherHTML" "URL Protocol" ""
 WriteRegStr HKCU "Software\Classes\AetherHTML\shell\open\command" "" '"$INSTDIR\Aether.exe" "%1"'
 WriteRegStr HKCU "Software\Clients\StartMenuInternet\AetherBrowser\Capabilities" "ApplicationName" "Aether Browser"
 WriteRegStr HKCU "Software\Clients\StartMenuInternet\AetherBrowser\Capabilities" "ApplicationDescription" "Navegador da Web"
 WriteRegStr HKCU "Software\Clients\StartMenuInternet\AetherBrowser\Capabilities\URLAssociations" "http" "AetherHTML"
 WriteRegStr HKCU "Software\Clients\StartMenuInternet\AetherBrowser\Capabilities\URLAssociations" "https" "AetherHTML"
 WriteRegStr HKCU "Software\RegisteredApplications" "Aether Browser" "Software\Clients\StartMenuInternet\AetherBrowser\Capabilities"
 WriteRegStr HKCU "${KEY}" "DisplayName" "${BRAND}"
 WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR"
 WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\Aether.exe"
 WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Desinstalar.exe"'
 WriteRegDWORD HKCU "${KEY}" "NoModify" 1
 WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
 ${If} $upgrading == 1
 Exec '"$INSTDIR\Aether.exe"'
 ${EndIf}
SectionEnd
Function finish
 nsDialogs::Create 1018
 Pop $dialog
 Call paint
 ${NSD_CreateLabel} 10u 25u 278u 24u "Instalação concluída"
 Pop $0
 SetCtlColors $0 77EAD3 101620
 SendMessage $0 ${WM_SETFONT} $font 1
 ${NSD_CreateLabel} 10u 56u 275u 37u "O navegador foi instalado. Acesse o menu Configurações para personalizar a aparência e as permissões dos sites."
 Pop $0
 SetCtlColors $0 F1F5FF 101620
 ${NSD_CreateCheckbox} 10u 105u 270u 18u "Abrir ${BRAND}"
 Pop $launch
 SetCtlColors $launch F1F5FF 101620
 ${NSD_Check} $launch
 GetDlgItem $0 $HWNDPARENT 1
 SendMessage $0 ${WM_SETTEXT} 0 "STR:Concluir"
 nsDialogs::Show
FunctionEnd
Function endPage
 ${If} $launch != ""
 ${NSD_GetState} $launch $0
 ${If} $0 == 1
 Exec '"$INSTDIR\Aether.exe"'
 ${EndIf}
 ${EndIf}
FunctionEnd
Section "Uninstall"
 SetShellVarContext current
 Delete "$DESKTOP\${BRAND}.lnk"
 Delete "$SMPROGRAMS\Alysson - Recuperacao.lnk"
 Delete "$SMPROGRAMS\${BRAND}.lnk"
 Delete "$INSTDIR\Aether.exe"
 Delete "$INSTDIR\Manutencao.exe"
 Delete "$INSTDIR\WebView2Loader.dll"
 Delete "$INSTDIR\WebView2-LICENSE.txt"
 Delete "$INSTDIR\WebView2-NOTICE.txt"
 Delete "$INSTDIR\LICENSES.txt"
 Delete "$INSTDIR\Guia.txt"
 Delete "$INSTDIR\logs.txt"
 Delete "$INSTDIR\logs-anteriores.txt"
 Delete "$INSTDIR\canal.json"
 Delete "$INSTDIR\Desinstalar.exe"
 RMDir "$INSTDIR"
 DeleteRegValue HKCU "Software\RegisteredApplications" "Aether Browser"
 DeleteRegKey HKCU "Software\Clients\StartMenuInternet\AetherBrowser"
 DeleteRegKey HKCU "Software\Classes\AetherHTML"
 DeleteRegKey HKCU "${KEY}"
SectionEnd
