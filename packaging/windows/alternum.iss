; -----------------------------------------------------------------------------------------
;   author          : Kutay Coskuner
;   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
;   last update     : 2026-12-16
;   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
;                     Check outputs before relying on them.
; -----------------------------------------------------------------------------------------
; alternum.iss -- Inno Setup script for the Windows installer (alternum-<version>-win-x64-setup.exe).
;
; Packs the folder that `tasks.py --deploy` makes and, on the user's PC:
;   - installs it per user (%LOCALAPPDATA%\Programs\Alternum, no admin) or, if chosen in
;     the setup, for all users (Program Files, asks for admin)
;   - adds a Start menu shortcut and an optional desktop shortcut
;   - registers the image types below, so Alternum shows in "Open with" and in
;     Settings > Default apps; it never makes itself the default, only the user can
;   - adds an uninstaller that removes the files and every registry entry it wrote
;
; Requires: Inno Setup 6.3+ (ISCC.exe). Run it through scripts/tasks.py --installer, which
; passes the values below with /D; the version and URL come from CMakeLists.txt that way.
;   AppVersion  e.g. 0.17.0
;   AppUrl      project homepage
;   DeployDir   dist\alternum-<version>-win-x64-portable (the --deploy folder)
;   OutputDir   where the setup exe goes (dist\)
;   OutputName  the setup's file name without .exe; tasks.py names every package
;
; Gotchas: AppId must never change -- Windows uses it to find the installed version for
; updates and uninstall. Paths below are relative to this file ({#SourcePath}).

#define AppName "Alternum"
#define AppExe "alternum.exe"
#define ProgId "Alternum.Image"
#define Publisher "Kutay Coskuner"

#ifndef AppVersion
  #error AppVersion is missing; build the installer with: python scripts/tasks.py --installer
#endif
#ifndef DeployDir
  #error DeployDir is missing; build the installer with: python scripts/tasks.py --installer
#endif
#ifndef AppUrl
  #define AppUrl ""
#endif
#ifndef OutputDir
  #define OutputDir SourcePath + "..\..\dist"
#endif
#ifndef OutputName
  #define OutputName "alternum-" + AppVersion + "-win-x64-setup"
#endif

; The image types to register; the viewer opens more (see image_loader.cpp), these are the
; ones people double-click. One entry each; the #for below writes their registry lines.
#dim Exts[10]
#define Exts[0] ".jpg"
#define Exts[1] ".jpeg"
#define Exts[2] ".png"
#define Exts[3] ".gif"
#define Exts[4] ".webp"
#define Exts[5] ".bmp"
#define Exts[6] ".tif"
#define Exts[7] ".tiff"
#define Exts[8] ".svg"
#define Exts[9] ".ico"

[Setup]
AppId={{6B5193A2-22B4-4441-8DD5-343532C2550B}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#Publisher}
AppPublisherURL={#AppUrl}
AppSupportURL={#AppUrl}/issues
AppUpdatesURL={#AppUrl}/releases
VersionInfoVersion={#AppVersion}
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
; per user by default, no admin; the setup offers "all users" as well
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
ChangesAssociations=yes
CloseApplications=yes
LicenseFile={#SourcePath}..\..\LICENSE
SetupIconFile={#SourcePath}..\..\resources\icons\app.ico
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
OutputDir={#OutputDir}
OutputBaseFilename={#OutputName}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#DeployDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Registry]
; ProgID: what "open" does for a file type handled by Alternum, and its icon
Root: HKA; Subkey: "Software\Classes\{#ProgId}"; ValueType: string; ValueName: ""; ValueData: "{#AppName} image"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\{#ProgId}\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#AppExe},0"
Root: HKA; Subkey: "Software\Classes\{#ProgId}\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#AppExe}"" ""%1"""
; the name "Open with" shows, and which types it lists Alternum for
Root: HKA; Subkey: "Software\Classes\Applications\{#AppExe}"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "{#AppName}"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\Applications\{#AppExe}\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#AppExe}"" ""%1"""
; Settings > Default apps: Alternum's entry and the types it can take over
Root: HKA; Subkey: "Software\{#AppName}"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\{#AppName}\Capabilities"; ValueType: string; ValueName: "ApplicationName"; ValueData: "{#AppName}"
Root: HKA; Subkey: "Software\{#AppName}\Capabilities"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "A fast, minimal image viewer"
Root: HKA; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "{#AppName}"; ValueData: "Software\{#AppName}\Capabilities"; Flags: uninsdeletevalue

#define I
#sub RegisterExt
Root: HKA; Subkey: "Software\Classes\{#Exts[I]}\OpenWithProgids"; ValueType: string; ValueName: "{#ProgId}"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Classes\Applications\{#AppExe}\SupportedTypes"; ValueType: string; ValueName: "{#Exts[I]}"; ValueData: ""
Root: HKA; Subkey: "Software\{#AppName}\Capabilities\FileAssociations"; ValueType: string; ValueName: "{#Exts[I]}"; ValueData: "{#ProgId}"
#endsub
#for {I = 0; I < DimOf(Exts); I++} RegisterExt

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent
