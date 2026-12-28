; MILXROOMS 1.0.0 installer.
; Installs for the current user, so no administrator rights are needed.
Unicode true
!include "MUI2.nsh"

!define APPNAME "MILXROOMS"
!define VERSION "1.0.0"
!define PUBLISHER "wxpicklexw-commits"

Name "${APPNAME} ${VERSION}"
BrandingText "${APPNAME}"
OutFile "..\dist\MILXROOMS_Setup_${VERSION}.exe"
InstallDir "$LOCALAPPDATA\Programs\MILXROOMS"
InstallDirRegKey HKCU "Software\MILXROOMS" "InstallDir"
RequestExecutionLevel user
SetCompressor /SOLID lzma

!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\MILXROOMS.exe"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "English"

VIProductVersion "1.0.0.0"
VIAddVersionKey "ProductName" "${APPNAME}"
VIAddVersionKey "FileDescription" "${APPNAME} installer"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "CompanyName" "${PUBLISHER}"
VIAddVersionKey "LegalCopyright" "Copyright (c) 2026 ${PUBLISHER}"

Section "MILXROOMS" SecMain
  SetOutPath "$INSTDIR"
  File "..\MILXROOMS.exe"
  File "..\README.md"
  SetOutPath "$INSTDIR\assets"
  File "..\assets\wailer_face.pgm"
  SetOutPath "$INSTDIR\assets\maps"
  File /r "..\assets\maps\*.*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"

  CreateDirectory "$SMPROGRAMS\MILXROOMS"
  CreateShortCut "$SMPROGRAMS\MILXROOMS\MILXROOMS.lnk" "$INSTDIR\MILXROOMS.exe" "" "" 0 SW_SHOWNORMAL "" "$INSTDIR"
  CreateShortCut "$SMPROGRAMS\MILXROOMS\Uninstall.lnk" "$INSTDIR\Uninstall.exe"

  WriteRegStr HKCU "Software\MILXROOMS" "InstallDir" "$INSTDIR"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MILXROOMS" "DisplayName" "${APPNAME}"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MILXROOMS" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MILXROOMS" "DisplayIcon" "$INSTDIR\MILXROOMS.exe"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MILXROOMS" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MILXROOMS" "Publisher" "${PUBLISHER}"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MILXROOMS" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MILXROOMS" "NoModify" 1
  WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MILXROOMS" "NoRepair" 1
SectionEnd

Section "Uninstall"
  Delete "$INSTDIR\MILXROOMS.exe"
  Delete "$INSTDIR\README.md"
  Delete "$INSTDIR\assets\wailer_face.pgm"
  RMDir /r "$INSTDIR\assets\maps"
  RMDir "$INSTDIR\assets"
  Delete "$INSTDIR\milxrooms.ini"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"

  Delete "$SMPROGRAMS\MILXROOMS\MILXROOMS.lnk"
  Delete "$SMPROGRAMS\MILXROOMS\Uninstall.lnk"
  RMDir "$SMPROGRAMS\MILXROOMS"

  DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MILXROOMS"
  DeleteRegKey HKCU "Software\MILXROOMS"
SectionEnd
