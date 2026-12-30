Unicode True
!include "LogicLib.nsh"
!include "FileFunc.nsh"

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
VIProductVersion "1.0.0.10111"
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
Var makeLink
Var lang
Var prior
Var wizard
Page instfiles
UninstPage uninstConfirm
UninstPage instfiles
LoadLanguageFile "${NSISDIR}\Contrib\Language files\English.nlf"
LoadLanguageFile "${NSISDIR}\Contrib\Language files\PortugueseBR.nlf"
!macro tr key pt en
 LangString ${key} 1046 "${pt}"
 LangString ${key} 1033 "${en}"
!macroend
!insertmacro tr close "Feche o Aether Browser e tente novamente." "Close Aether Browser and try again."
!insertmacro tr unavailable "WebView2 indisponível. Instale o runtime Evergreen e tente novamente." "WebView2 unavailable. Install the Evergreen runtime and try again."
!insertmacro tr incompatible "Escolha a versão correta para o seu Windows." "Choose the correct build for this Windows architecture."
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
 ${GetParameters} $R0
 ClearErrors
 ${GetOptions} $R0 "/WIZARD" $R1
 ${If} ${Errors}
 ${If} $prior != ""
  IfFileExists "$prior\Manutencao.exe" 0 +2
  StrCpy $INSTDIR "$prior"
 ${EndIf}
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
 IfSilent unattended
 InitPluginsDir
 SetOutPath "$PLUGINSDIR"
 File /oname=AetherWizard.exe "../build/Wizard.exe"
 StrCpy $0 2
 ExecWait '"$PLUGINSDIR\AetherWizard.exe" "$EXEPATH" "$INSTDIR" "$lang" "${CPU}"' $0
 SetErrorLevel $0
 Quit
 unattended:
 ClearErrors
 ${GetOptions} $R0 "/WIZARD" $R1
 ${IfNot} ${Errors}
  FindWindow $wizard "AetherSetup110"
  ClearErrors
  ${GetOptions} $R0 "/NOLINK" $R1
  ${IfNot} ${Errors}
   StrCpy $makeLink 0
  ${EndIf}
  StrCpy $lang "system"
  ClearErrors
  ${GetOptions} $R0 "/PT" $R1
  ${IfNot} ${Errors}
   StrCpy $lang "pt"
   StrCpy $LANGUAGE 1046
  ${EndIf}
  ClearErrors
  ${GetOptions} $R0 "/EN" $R1
  ${IfNot} ${Errors}
   StrCpy $lang "en"
   StrCpy $LANGUAGE 1033
  ${EndIf}
 ${EndIf}
FunctionEnd
!macro stage number
 ${If} $wizard != ""
 ${AndIf} $wizard != 0
  SendMessage $wizard 0x8039 ${number} 0 /TIMEOUT=2000
 ${EndIf}
!macroend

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
 !insertmacro stage 1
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
 !insertmacro stage 2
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
 !insertmacro stage 3
 File /oname=AetherMaintenance.exe "${APP}"
 File /oname=Aether.exe "${APP}"
 !insertmacro stage 4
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
 !insertmacro stage 5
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
 !insertmacro stage 6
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
 !insertmacro stage 7
staged:
SectionEnd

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
