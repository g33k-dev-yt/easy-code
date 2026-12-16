; Easy-Code - Windows installer (0.1.0)
; Easy-Code - A Moron Bytes Game Studio Product
;
; Build from Source\tools after package_windows.bat has filled dist\EasyCode:
;   "C:\Program Files (x86)\NSIS\makensis.exe" /DEASYCODE_VERSION=0.1.0 easycode.nsi
;
; Installs per user into %LOCALAPPDATA%\Programs\EasyCode, so no administrator
; prompt is needed and scripts can live anywhere. All Qt libraries stay next to
; EasyCode.exe: a desktop/Start Menu shortcut always starts the complete
; folder, never a lone exe.

Unicode True
SetCompressor /SOLID lzma

!include "MUI2.nsh"
!include "LogicLib.nsh"

!ifndef EASYCODE_VERSION
  !define EASYCODE_VERSION "0.1.0"
!endif
!ifndef EASYCODE_SRC
  !define EASYCODE_SRC "..\dist\EasyCode"
!endif
!ifndef EASYCODE_OUT
  !define EASYCODE_OUT "..\releases\EasyCode_Setup_${EASYCODE_VERSION}.exe"
!endif

Name "Easy-Code ${EASYCODE_VERSION} Beta"
OutFile "${EASYCODE_OUT}"
InstallDir "$LOCALAPPDATA\Programs\EasyCode"
InstallDirRegKey HKCU "Software\EasyCode" "InstallDir"
RequestExecutionLevel user

VIProductVersion "${EASYCODE_VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "Easy-Code"
VIAddVersionKey /LANG=1033 "FileDescription" "Easy-Code - A Moron Bytes Game Studio Product"
VIAddVersionKey /LANG=1033 "CompanyName" "Moron Bytes Game Studio"
VIAddVersionKey /LANG=1033 "LegalCopyright" "Moron Bytes Game Studio"
VIAddVersionKey /LANG=1033 "FileVersion" "${EASYCODE_VERSION}"
VIAddVersionKey /LANG=1033 "ProductVersion" "${EASYCODE_VERSION}"
VIAddVersionKey /LANG=1033 "Comments" "Windows installer - installs Easy-Code with its bundled Qt libraries"

!define MUI_ICON "..\assets\easycode\easycode.ico"
!define MUI_UNICON "..\assets\easycode\easycode.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\EasyCode.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Launch Easy-Code"
!define MUI_FINISHPAGE_LINK "Easy-Code on GitHub"
!define MUI_FINISHPAGE_LINK_LOCATION "https://github.com/g33k-dev-yt/easy-code"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Polish"

Section "Easy-Code (required)" SecMain
    SectionIn RO
    ; Refuse to install into a drive root or the Windows directory.
    ${If} $INSTDIR == "$WINDIR"
    ${OrIf} $INSTDIR == ""
        MessageBox MB_ICONSTOP|MB_OK "Please choose a normal program folder, for example the default one."
        Abort
    ${EndIf}

    SetOutPath "$INSTDIR"
    File /r "${EASYCODE_SRC}\*.*"

    WriteRegStr HKCU "Software\EasyCode" "InstallDir" "$INSTDIR"
    WriteRegStr HKCU "Software\EasyCode" "Version" "${EASYCODE_VERSION}"

    CreateDirectory "$SMPROGRAMS\Easy-Code"
    CreateShortcut "$SMPROGRAMS\Easy-Code\Easy-Code.lnk" "$INSTDIR\EasyCode.exe" "" \
        "$INSTDIR\EasyCode.exe" 0 SW_SHOWNORMAL "" "Easy-Code - A Moron Bytes Game Studio Product"
    CreateShortcut "$SMPROGRAMS\Easy-Code\Uninstall Easy-Code.lnk" "$INSTDIR\uninstall.exe" "" \
        "$INSTDIR\uninstall.exe" 0

    WriteUninstaller "$INSTDIR\uninstall.exe"

    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode" "DisplayName" "Easy-Code"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode" "DisplayVersion" "${EASYCODE_VERSION}"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode" "Publisher" "Moron Bytes Game Studio"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode" "DisplayIcon" "$INSTDIR\EasyCode.exe"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode" "URLInfoAbout" "https://github.com/g33k-dev-yt/easy-code"
    WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode" "NoModify" 1
    WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode" "NoRepair" 1
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\App Paths\EasyCode.exe" "" "$INSTDIR\EasyCode.exe"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\App Paths\EasyCode.exe" "Path" "$INSTDIR"
SectionEnd

Section /o "Desktop shortcut" SecDesktop
    CreateShortcut "$DESKTOP\Easy-Code.lnk" "$INSTDIR\EasyCode.exe" "" \
        "$INSTDIR\EasyCode.exe" 0 SW_SHOWNORMAL "" "Easy-Code - A Moron Bytes Game Studio Product"
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
    !insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "Easy-Code and the Qt libraries it needs (required)."
    !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} "Add an Easy-Code shortcut to the desktop."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
    Delete "$DESKTOP\Easy-Code.lnk"
    RMDir /r "$SMPROGRAMS\Easy-Code"

    DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\EasyCode"
    DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\App Paths\EasyCode.exe"
    DeleteRegKey HKCU "Software\EasyCode"

    ; Remove only what the installer put there. User scripts, recent-file
    ; settings and the saved Bravo runtime path live outside the program folder
    ; and are deliberately left untouched.
    RMDir /r "$INSTDIR\assets"
    RMDir /r "$INSTDIR\generic"
    RMDir /r "$INSTDIR\iconengines"
    RMDir /r "$INSTDIR\imageformats"
    RMDir /r "$INSTDIR\networkinformation"
    RMDir /r "$INSTDIR\platforms"
    RMDir /r "$INSTDIR\styles"
    RMDir /r "$INSTDIR\tls"
    Delete "$INSTDIR\EasyCode.exe"
    Delete "$INSTDIR\Qt6*.dll"
    Delete "$INSTDIR\vc_redist.x64.exe"
    Delete "$INSTDIR\README.md"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"
SectionEnd
