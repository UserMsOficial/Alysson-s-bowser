Unicode True
!include "LogicLib.nsh"
!include "FileFunc.nsh"
!include "nsDialogs.nsh"
!include "x64.nsh"
!include "WinMessages.nsh"
!define BRAND "Aether Browser"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\AetherBrowser"
!define OLD "Software\Microsoft\Windows\CurrentVersion\Uninstall\AlyssonBrowser"
!ifdef ARM_BUILD
 !define CPU "ARM64"
 !define APP "../build/Aether_ARM64.exe"
 !define DLL "../build/arm64/WebView2Loader.dll"
 OutFile "../build/Aether_Setup_ARM64.exe"
!else
 !define CPU "x64"
 !define APP "../build/Aether.exe"
 !define DLL "../build/WebView2Loader.dll"
 OutFile "../build/Aether_Setup.exe"
!endif
Name "${BRAND}"
VIProductVersion "1.0.0.10109"
VIAddVersionKey "CompanyName" "Aether Project"
VIAddVersionKey "ProductName" "Aether Browser"
VIAddVersionKey "FileDescription" "Aether Browser"
VIAddVersionKey "FileVersion" "Beta 1.0"
VIAddVersionKey "ProductVersion" "Beta 1.0"
VIAddVersionKey "LegalCopyright" "Aether Browser"
Caption "Aether Browser     /     Beta 1.0"
Icon "app.ico"
UninstallIcon "app.ico"
InstallDir "$LOCALAPPDATA\Programs\Aether Browser"
InstallDirRegKey HKCU "${KEY}" "InstallLocation"
RequestExecutionLevel user
SetCompressor /SOLID lzma
ManifestDPIAware true
XPStyle on
SetFont "Segoe UI" 10
BrandingText "Aether Browser   •   Windows ${CPU}"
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
Var langBox
Var lang
Var prior
Var importer
Var settings
Var defaults
Page custom intro choose
Page instfiles "" progress
Page custom finish endPage
UninstPage uninstConfirm
UninstPage instfiles
LoadLanguageFile "${NSISDIR}\Contrib\Language files\English.nlf"
LoadLanguageFile "${NSISDIR}\Contrib\Language files\PortugueseBR.nlf"
!macro tr key pt en
 LangString ${key} 1046 "${pt}"
 LangString ${key} 1033 "${en}"
!macroend
!insertmacro tr welcome "Sua internet, mais leve e privada" "Lighter, more private browsing"
!insertmacro tr setup "Preferências da instalação" "Installation preferences"
!insertmacro tr check "Tudo pronto para instalar" "Ready to install"
!insertmacro tr intro1 "01 / 03    Aether Browser    •    Beta 1.0" "01 / 03    Aether Browser    •    Beta 1.0"
!insertmacro tr intro2 "02   |   Atalhos e localização" "02   |   Shortcuts and location"
!insertmacro tr intro3 "03   |   Revisão" "03   |   Review"
!insertmacro tr pitch "Separe contas pessoais e de trabalho, consulte notícias e economize memória com abas suspensas." "Separate work and personal accounts, catch up on the news and reduce memory use with sleeping tabs."
!insertmacro tr shield "Aether Shield   /   Filtros locais para anúncios e rastreadores." "Aether Shield   /   Local ad and tracker filters."
!insertmacro tr language "Idioma do navegador" "Browser language"
!insertmacro tr os "Seguir o Windows" "Follow Windows"
!insertmacro tr dir "Pasta de instalação" "Installation folder"
!insertmacro tr browse "Alterar" "Browse"
!insertmacro tr shortcut "Criar atalho na área de trabalho" "Create a desktop shortcut"
!insertmacro tr default "Abrir aplicativos padrão do Windows ao concluir" "Open Windows default apps after setup"
!insertmacro tr profile "Somente para sua conta. Favoritos e histórico são mantidos durante a atualização." "For your account only. Bookmarks and history are kept when upgrading."
!insertmacro tr summary "Aether Browser    /    Beta 1.0    /    Windows ${CPU}" "Aether Browser    /    Beta 1.0    /    Windows ${CPU}"
!insertmacro tr runtime "Microsoft Edge WebView2 Evergreen será verificado e baixado se necessário. Conexão com a internet pode ser necessária." "Microsoft Edge WebView2 Evergreen will be checked and downloaded if missing. Internet access may be required."
!insertmacro tr channel "Atualizações verificadas ao iniciar e a cada seis horas. Instale as atualizações para continuar usando o navegador." "Updates are checked at startup and every six hours. Install available updates to continue using the browser."
!insertmacro tr done "Tudo pronto!" "All set!"
!insertmacro tr importData "Importar favoritos e histórico ao abrir" "Import bookmarks and history on launch"
!insertmacro tr working "Instalando o Aether Browser" "Installing Aether Browser"
!insertmacro tr doneText "Escolha sua identidade pela barra de endereço. Abra Notícias no menu e use Ctrl+Shift+A para localizar abas." "Choose an identity from the address bar. Open News from the menu and use Ctrl+Shift+A to find tabs."
!insertmacro tr start "Abrir Aether Browser" "Launch Aether Browser"
!insertmacro tr invalid "Escolha uma pasta válida com até 215 caracteres." "Choose a valid folder of up to 215 characters."
!insertmacro tr occupied "Esta pasta já contém outro aplicativo. Escolha outra pasta." "This folder already contains another application. Choose a different folder."
!insertmacro tr close "Feche o Aether Browser e tente novamente." "Close Aether Browser and try again."
!insertmacro tr unavailable "WebView2 indisponível. Instale o runtime Evergreen e tente novamente." "WebView2 unavailable. Install the Evergreen runtime and try again."
!insertmacro tr incompatible "Escolha a versão correta para o seu Windows." "Choose the correct build for this Windows architecture."
!insertmacro tr install "Instalar" "Install"
!insertmacro tr finish "Concluir" "Finish"
!insertmacro tr status "Verificando o WebView2..." "Checking WebView2..."
!insertmacro tr download "Instalando o WebView2..." "Installing WebView2..."
!macro installedFile name
 ClearErrors
 FileOpen $1 "$INSTDIR\${name}" r
 ${IfNot} ${Errors}
  FileSeek $1 0 END $2
  FileClose $1
  IntOp $0 $0 + $2
 ${EndIf}
!macroend
Function .onInit
 System::Call 'kernel32::GetUserDefaultUILanguage() i.r0'
 IntOp $0 $0 & 1023
 StrCpy $LANGUAGE 1033
 ${If} $0 == 22
  StrCpy $LANGUAGE 1046
 ${EndIf}
 !ifdef ARM_BUILD
 ${IfNot} ${IsNativeARM64}
 !else
 ${IfNot} ${RunningX64}
 !endif
  MessageBox MB_ICONSTOP "$(incompatible)" /SD IDOK
  Abort
 ${EndIf}
 StrCpy $lang "system"
 ReadRegStr $0 HKCU "Software\AetherBrowser" "Language"
 ${If} $0 == "en"
  StrCpy $lang "en"
  StrCpy $LANGUAGE 1033
 ${ElseIf} $0 == "pt"
  StrCpy $lang "pt"
  StrCpy $LANGUAGE 1046
 ${EndIf}
 ReadRegStr $prior HKCU "${OLD}" "InstallLocation"
 ${If} $prior != ""
  IfFileExists "$prior\Manutencao.exe" 0 +2
  StrCpy $INSTDIR "$prior"
 ${EndIf}
 StrCpy $makeLink 1
 StrCpy $upgrading 0
 StrCpy $defaults 0
 ${GetParameters} $R0
 ClearErrors
 ${GetOptions} $R0 "/UPDATE" $R1
 ${IfNot} ${Errors}
  StrCpy $upgrading 1
  StrCpy $makeLink 0
  IfFileExists "$DESKTOP\${BRAND}.lnk" 0 +2
  StrCpy $makeLink 1
 ${EndIf}
 CreateFont $font "Segoe UI" 13 600
 CreateFont $small "Segoe UI" 9 400
FunctionEnd
!macro heading step title
 nsDialogs::Create 1018
 Pop $dialog
 SetCtlColors $HWNDPARENT EDF3FF 0D1421
 GetDlgItem $0 $HWNDPARENT 1028
 SetCtlColors $0 98AEC4 0D1421
 SetCtlColors $dialog EDF3FF 0D1421
 ${NSD_CreateIcon} 5u 6u 27u 27u ""
 Pop $0
 ${NSD_SetIconFromInstaller} $0 $image
 ${NSD_CreateLabel} 38u 3u 252u 12u "${step}"
 Pop $0
 SetCtlColors $0 6FE4D1 0D1421
 SendMessage $0 ${WM_SETFONT} $small 1
 ${NSD_CreateLabel} 37u 16u 257u 23u "${title}"
 Pop $0
 SendMessage $0 ${WM_SETFONT} $font 1
 SetCtlColors $0 F4F8FF 0D1421
!macroend
!macro note y height message color
 ${NSD_CreateLabel} 8u ${y}u 281u ${height}u "${message}"
 Pop $0
 SendMessage $0 ${WM_SETFONT} $small 1
 SetCtlColors $0 ${color} 0D1421
!macroend
Function intro
 !insertmacro heading "$(intro1)" "$(welcome)"
 !insertmacro note 39 24 "$(pitch)" C4D3E4
 !insertmacro note 66 13 "Idioma / Language" 6FE4D1
 ${NSD_CreateDropList} 101u 63u 185u 90u ""
 Pop $langBox
 ${NSD_CB_AddString} $langBox "$(os)"
 ${NSD_CB_AddString} $langBox "Português (Brasil)"
 ${NSD_CB_AddString} $langBox "English"
 ${NSD_CB_SelectString} $langBox "$(os)"
 ${If} $lang == "pt"
  ${NSD_CB_SelectString} $langBox "Português (Brasil)"
 ${ElseIf} $lang == "en"
  ${NSD_CB_SelectString} $langBox "English"
 ${EndIf}
 !insertmacro note 84 12 "$(dir)" 6FE4D1
 ${NSD_CreateDirRequest} 8u 98u 219u 16u "$INSTDIR"
 Pop $field
 SetCtlColors $field F2F6FF 202B3B
 ${NSD_CreateBrowseButton} 231u 97u 55u 18u "$(browse)"
 Pop $0
 ${NSD_OnClick} $0 browse
 ${NSD_CreateCheckbox} 8u 124u 276u 16u "$(shortcut)"
 Pop $shortcut
 ${NSD_SetState} $shortcut $makeLink
 SetCtlColors $shortcut EAF3FF 0D1421
 GetDlgItem $0 $HWNDPARENT 1
 SendMessage $0 ${WM_SETTEXT} 0 "STR:$(install)"
 nsDialogs::Show
FunctionEnd
Function choose
 ${NSD_GetText} $langBox $0
 ${If} $0 == "English"
  StrCpy $lang "en"
  StrCpy $LANGUAGE 1033
 ${ElseIf} $0 == "Português (Brasil)"
  StrCpy $lang "pt"
  StrCpy $LANGUAGE 1046
 ${Else}
  StrCpy $lang "system"
  System::Call 'kernel32::GetUserDefaultUILanguage() i.r0'
  IntOp $0 $0 & 1023
  StrCpy $LANGUAGE 1033
  ${If} $0 == 22
   StrCpy $LANGUAGE 1046
  ${EndIf}
 ${EndIf}
 ${NSD_GetText} $field $INSTDIR
 ${NSD_GetState} $shortcut $makeLink
 StrLen $0 $INSTDIR
 ${If} $0 < 4
 ${OrIf} $0 > 215
  MessageBox MB_ICONSTOP "$(invalid)"
  Abort
 ${EndIf}
 IfFileExists "$INSTDIR\Aether.exe" 0 ok
 ReadRegStr $0 HKCU "${KEY}" "InstallLocation"
 ${If} $0 != $INSTDIR
 ${AndIf} $prior != $INSTDIR
  MessageBox MB_ICONSTOP "$(occupied)"
  Abort
 ${EndIf}
 ok:
FunctionEnd
Function browse
 Pop $0
 ${NSD_GetText} $field $dest
 nsDialogs::SelectFolderDialog "$(dir)" "$dest"
 Pop $0
 ${If} $0 != error
  ${NSD_SetText} $field "$0\Aether Browser"
 ${EndIf}
FunctionEnd
Function progress
 FindWindow $dialog "#32770" "" $HWNDPARENT
 SetCtlColors $dialog EDF3FF 0D1421
 GetDlgItem $0 $dialog 1006
 SetCtlColors $0 EAF3FF 0D1421
 GetDlgItem $0 $dialog 1004
 System::Call 'uxtheme::SetWindowTheme(p r0, w "", w "")'
 SendMessage $0 0x409 0 0xD1E46F
 SendMessage $0 0x2001 0 0x392B20
 StrCpy $1 $dialog
 System::Call 'user32::GetDlgItem(p r1,i 1006)p.r2'
 SendMessage $2 ${WM_GETFONT} 0 0 $3
 System::Call '* (i 0,i 0,i 0,i 0)p.r4'
 System::Call 'user32::GetClientRect(p r1,p r4)'
 System::Call '*$4(i,i,i.r5,i.r6)'
 System::Free $4
 IntOp $7 $5 / 30
 IntOp $5 $5 - $7
 IntOp $5 $5 - $7
 IntOp $8 $6 / 3
 IntOp $9 $6 / 5
 System::Call 'user32::CreateWindowExW(i 0,w "STATIC",w "02 / 03     $(working)",i 0x50000000,i r7,i r8,i r5,i r9,p r1,p 0,p 0,p 0)p.r0'
 SendMessage $0 ${WM_SETFONT} $font 1
 SetCtlColors $0 F4F8FF 0D1421
 IntOp $8 $8 + $9
 System::Call 'user32::CreateWindowExW(i 0,w "STATIC",w "$(shield)",i 0x50000000,i r7,i r8,i r5,i r9,p r1,p 0,p 0,p 0)p.r0'
 SetCtlColors $0 6FE4D1 172235
 SendMessage $0 ${WM_SETFONT} $small 1
 IntOp $8 $8 + $9
 IntOp $9 $6 / 4
 System::Call 'user32::CreateWindowExW(i 0,w "STATIC",w "$(runtime)",i 0x50000000,i r7,i r8,i r5,i r9,p r1,p 0,p 0,p 0)p.r0'
 SetCtlColors $0 C4D3E4 172235
 SendMessage $0 ${WM_SETFONT} $small 1
FunctionEnd

Section
 ${GetParameters} $R0
 ClearErrors
 ${GetOptions} $R0 "/STAGE" $R1
 ${IfNot} ${Errors}
  IfSilent 0 invalidStage
  SetOutPath "$EXEDIR"
  IfFileExists "$EXEDIR\Aether.exe" invalidStage
  SetOverwrite off
  File /oname=Aether.exe "${APP}"
  SetOverwrite on
  SetErrorLevel 0
  Goto staged
  invalidStage:
  SetErrorLevel 3
  Quit
 ${EndIf}
 SetShellVarContext current
 InitPluginsDir
 SetOutPath "$PLUGINSDIR"
 File /oname=Aether.exe "${APP}"
 File /oname=WebView2Loader.dll "${DLL}"
 DetailPrint "$(status)"
 StrCpy $1 2
 ClearErrors
 ExecWait '"$PLUGINSDIR\Aether.exe" --check' $1
 IfErrors 0 +2
 StrCpy $1 2
 ${If} $1 != 0
 DetailPrint "$(download)"
 File /oname=WebView2Setup.exe "../build/setup.exe"
 ExecWait '"$PLUGINSDIR\WebView2Setup.exe" /silent /install' $2
 StrCpy $1 2
 ClearErrors
 ExecWait '"$PLUGINSDIR\Aether.exe" --check' $1
 IfErrors 0 +2
 StrCpy $1 2
 ${If} $1 != 0
 MessageBox MB_ICONSTOP "$(unavailable)" /SD IDOK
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
 MessageBox MB_ICONSTOP "$(close)" /SD IDOK
 Abort
 installFiles:
 SetOutPath "$INSTDIR"
 SetOverwrite on
 File /oname=AetherMaintenance.exe "${APP}"
 File /oname=Aether.exe "${APP}"
 File /oname=WebView2Loader.dll "${DLL}"
 File "WebView2-LICENSE.txt"
 File "WebView2-NOTICE.txt"
 File "LICENSES.txt"
 File "Guia.txt"
 !if /FileExists "../build/canal.json"
 File "../build/canal.json"
 !endif
 WriteRegStr HKCU "Software\AetherBrowser" "Language" "$lang"
 WriteRegStr HKCU "${KEY}" "Architecture" "${CPU}"
 WriteUninstaller "$INSTDIR\Desinstalar.exe"
 Delete "$SMPROGRAMS\Alysson - Recuperacao.lnk"
 CreateShortcut "$SMPROGRAMS\${BRAND}.lnk" "$INSTDIR\Aether.exe"
 ${If} $makeLink == 1
 CreateShortcut "$DESKTOP\${BRAND}.lnk" "$INSTDIR\Aether.exe"
 ${EndIf}
 Delete "$SMPROGRAMS\Alysson's Browser.lnk"
 Delete "$DESKTOP\Alysson's Browser.lnk"
 ${If} $prior == $INSTDIR
  IfFileExists "$INSTDIR\Manutencao.exe" 0 +4
  Delete "$INSTDIR\Alysson.exe"
  Delete "$INSTDIR\Manutencao.exe"
  DeleteRegKey HKCU "${OLD}"
 ${EndIf}
 WriteRegStr HKCU "Software\Classes\Applications\Aether.exe" "FriendlyAppName" "Aether Browser"
 WriteRegStr HKCU "Software\Classes\Applications\Aether.exe\shell\open\command" "" '"$INSTDIR\Aether.exe" "%1"'
 WriteRegStr HKCU "Software\Classes\AetherHTML\Application" "ApplicationName" "Aether Browser"
 WriteRegStr HKCU "Software\Classes\AetherHTML\Application" "ApplicationIcon" "$INSTDIR\Aether.exe,0"
 WriteRegStr HKCU "Software\Classes\AetherHTML" "FriendlyTypeName" "Aether Browser"
 WriteRegStr HKCU "${KEY}" "DisplayVersion" "Beta 1.0"
 WriteRegStr HKCU "Software\Classes\AetherHTML" "" "Aether Browser"
 WriteRegStr HKCU "Software\Classes\AetherHTML" "URL Protocol" ""
 WriteRegStr HKCU "Software\Classes\AetherHTML\shell\open\command" "" '"$INSTDIR\Aether.exe" "%1"'
 WriteRegStr HKCU "Software\Clients\StartMenuInternet\AetherBrowser\Capabilities" "ApplicationName" "Aether Browser"
 WriteRegStr HKCU "Software\Clients\StartMenuInternet\AetherBrowser\Capabilities" "ApplicationDescription" "Aether Browser"
 WriteRegStr HKCU "Software\Clients\StartMenuInternet\AetherBrowser\Capabilities\URLAssociations" "http" "AetherHTML"
 WriteRegStr HKCU "Software\Clients\StartMenuInternet\AetherBrowser\Capabilities\URLAssociations" "https" "AetherHTML"
 WriteRegStr HKCU "Software\RegisteredApplications" "Aether Browser" "Software\Clients\StartMenuInternet\AetherBrowser\Capabilities"
 StrCpy $0 1023
 !insertmacro installedFile "Aether.exe"
 !insertmacro installedFile "AetherMaintenance.exe"
 !insertmacro installedFile "WebView2Loader.dll"
 !insertmacro installedFile "WebView2-LICENSE.txt"
 !insertmacro installedFile "WebView2-NOTICE.txt"
 !insertmacro installedFile "LICENSES.txt"
 !insertmacro installedFile "Guia.txt"
 !insertmacro installedFile "canal.json"
 !insertmacro installedFile "Desinstalar.exe"
 IntOp $0 $0 / 1024
 WriteRegDWORD HKCU "${KEY}" "EstimatedSize" $0
 WriteRegStr HKCU "${KEY}" "Publisher" "Aether Project"
 WriteRegStr HKCU "${KEY}" "DisplayName" "${BRAND}"
 WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR"
 WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\Aether.exe"
 WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Desinstalar.exe"'
 WriteRegDWORD HKCU "${KEY}" "NoModify" 1
 WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
 System::Call 'shell32::SHChangeNotify(i 0x8000000, i 0, p 0, p 0)'
 ${If} $upgrading == 1
 Exec '"$INSTDIR\Aether.exe"'
 ${EndIf}
staged:
SectionEnd

Function finish
 !insertmacro heading "03 / 03     Aether Browser" "$(done)"
 !insertmacro note 41 31 "$(doneText)" ECF3FF
 ${NSD_CreateCheckbox} 8u 76u 275u 16u "$(default)"
 Pop $settings
 SetCtlColors $settings ECF3FF 0D1421
 ${NSD_CreateCheckbox} 8u 96u 275u 16u "$(importData)"
 Pop $importer
 SetCtlColors $importer ECF3FF 0D1421
 ${NSD_CreateCheckbox} 8u 116u 275u 17u "$(start)"
 Pop $launch
 SetCtlColors $launch ECF3FF 0D1421
 ${NSD_Check} $launch
 GetDlgItem $0 $HWNDPARENT 1
 SendMessage $0 ${WM_SETTEXT} 0 "STR:$(finish)"
 nsDialogs::Show
FunctionEnd
Function endPage
 ${NSD_GetState} $settings $defaults
 ${If} $defaults == 1
  ExecShell "open" "ms-settings:defaultapps"
 ${EndIf}
 ${NSD_GetState} $importer $0
 ${If} $0 == 1
  Exec '"$INSTDIR\Aether.exe" --import'
  Return
 ${EndIf}
 ${NSD_GetState} $launch $0
 ${If} $0 == 1
  Exec '"$INSTDIR\Aether.exe"'
 ${EndIf}
FunctionEnd
Section "Uninstall"
 SetShellVarContext current
 Delete "$DESKTOP\${BRAND}.lnk"
 Delete "$SMPROGRAMS\Alysson - Recuperacao.lnk"
 Delete "$SMPROGRAMS\${BRAND}.lnk"
 Delete "$INSTDIR\Aether.exe"
 Delete "$INSTDIR\AetherMaintenance.exe"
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
 DeleteRegKey HKCU "Software\Classes\Applications\Aether.exe"
 DeleteRegKey HKCU "Software\AetherBrowser"
 DeleteRegKey HKCU "${KEY}"
 System::Call 'shell32::SHChangeNotify(i 0x8000000, i 0, p 0, p 0)' 
SectionEnd
