Unicode true

!include "MUI2.nsh"

!ifndef APP_VERSION
!define APP_VERSION "0.1.1"
!endif

!ifndef PAYLOAD_DIR
!error "PAYLOAD_DIR must point to the staged application payload"
!endif

!ifndef OUTPUT_FILE
!error "OUTPUT_FILE must point to the generated installer"
!endif

!define APP_NAME "Shekinah"
!define PUBLISHER "I Care Church"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Shekinah"
!define APP_ICON "..\..\assets\icons\shekinah.ico"

Name "${APP_NAME} ${APP_VERSION}"
OutFile "${OUTPUT_FILE}"
InstallDir "$LOCALAPPDATA\Programs\Shekinah"
InstallDirRegKey HKCU "${UNINSTALL_KEY}" "InstallLocation"
RequestExecutionLevel user
SetCompressor /SOLID lzma
ShowInstDetails show
ShowUninstDetails show
BrandingText "${APP_NAME}"

; Project databases and imported media are stored by the application under
; $LOCALAPPDATA\Shekinah, outside this install directory. The installer payload
; contains binaries only, so updating the application cannot overwrite project data.

Icon "${APP_ICON}"
UninstallIcon "${APP_ICON}"
VIProductVersion "${APP_VERSION}.0"
VIAddVersionKey "ProductName" "${APP_NAME}"
VIAddVersionKey "CompanyName" "${PUBLISHER}"
VIAddVersionKey "FileDescription" "${APP_NAME} Windows installer"
VIAddVersionKey "FileVersion" "${APP_VERSION}"
VIAddVersionKey "ProductVersion" "${APP_VERSION}"
VIAddVersionKey "LegalCopyright" "Copyright (c) I Care Church"

!define MUI_ABORTWARNING
!define MUI_ICON "${APP_ICON}"
!define MUI_UNICON "${APP_ICON}"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

Function .onInit
  SetShellVarContext current
FunctionEnd

Section "Shekinah" MainSection
  SectionIn RO
  SetOutPath "$INSTDIR"
  File /r "${PAYLOAD_DIR}\*"

  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateDirectory "$SMPROGRAMS\Shekinah"
  CreateShortcut "$SMPROGRAMS\Shekinah\Shekinah.lnk" "$INSTDIR\shekinah_app.exe" "" "$INSTDIR\shekinah_app.exe" 0 SW_SHOWNORMAL "" "Launch Shekinah"

  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "${APP_NAME}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "Publisher" "${PUBLISHER}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\shekinah_app.exe"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" "$INSTDIR\Uninstall.exe"
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
  Delete "$SMPROGRAMS\Shekinah\Shekinah.lnk"
  RMDir "$SMPROGRAMS\Shekinah"
  DeleteRegKey HKCU "${UNINSTALL_KEY}"
  ; Keep $LOCALAPPDATA\Shekinah: it contains the user's database and media.
  RMDir /r "$INSTDIR"
SectionEnd
