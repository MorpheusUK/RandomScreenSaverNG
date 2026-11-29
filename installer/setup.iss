; SPDX-License-Identifier: GPL-3.0-only
; © 2026 MorpheusUK. All Rights Reserved.
[Setup]
AppId={{7F918528-E68A-42BA-926E-13C73A52AA22}
AppName=Random Screen Saver NG
AppVersion=1.0.4
AppPublisher=MorpheusUK
AppCopyright=© 2026 MorpheusUK. All Rights Reserved.
SetupIconFile=..\src\app.ico
LicenseFile=..\LICENSE
DefaultDirName={autopf}\Random Screen Saver NG
DefaultGroupName=Random Screen Saver NG
UninstallDisplayName=Random Screen Saver NG
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.22000
PrivilegesRequired=admin
WizardStyle=modern dynamic
Compression=lzma2
SolidCompression=yes
OutputDir=..\dist
OutputBaseFilename=RandomScreenSaverNG-1.0.4-x64-Setup
CloseApplications=yes
UninstallDisplayIcon={app}\RandomScreenSaverNG.scr
[Files]
Source: "..\dist\RandomScreenSaverNG.scr"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\RandomScreenSaverNG.scr"; DestDir: "{sys}"; Flags: ignoreversion
Source: "..\dist\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\docs\*"; DestDir: "{app}\docs"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\dist\LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\RandomScreenSaverNG-1.0.4-source.zip"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\darkmodelib-LICENSE*.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\darkmodelib-source.zip"; DestDir: "{app}"; Flags: ignoreversion
[Icons]
Name: "{group}\Configure Random Screen Saver NG"; Filename: "{app}\RandomScreenSaverNG.scr"; Parameters: "/c"
Name: "{group}\Windows Screen Saver Settings"; Filename: "{sys}\rundll32.exe"; Parameters: "shell32.dll,Control_RunDLL desk.cpl,,1"
Name: "{group}\Uninstall Random Screen Saver NG"; Filename: "{uninstallexe}"
[Run]
Filename: "{app}\RandomScreenSaverNG.scr"; Parameters: "/c"; Description: "Configure your playback list"; Flags: postinstall nowait skipifsilent runasoriginaluser
Filename: "{sys}\rundll32.exe"; Parameters: "shell32.dll,Control_RunDLL desk.cpl,,1"; Description: "Open Windows Screen Saver Settings"; Flags: postinstall nowait skipifsilent unchecked runasoriginaluser
[Code]
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  CurrentSaver: String;
begin
  if CurUninstallStep = usUninstall then begin
    if RegQueryStringValue(HKCU, 'Control Panel\Desktop', 'SCRNSAVE.EXE', CurrentSaver) then begin
      if (CompareText(CurrentSaver, ExpandConstant('{sys}\RandomScreenSaverNG.scr')) = 0) or
         (CompareText(CurrentSaver, ExpandConstant('{app}\RandomScreenSaverNG.scr')) = 0) then
        RegDeleteValue(HKCU, 'Control Panel\Desktop', 'SCRNSAVE.EXE');
    end;
  end;
end;




