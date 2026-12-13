[Setup]
AppId={{8A5A82F7-6E8D-4A9A-9C3C-4DDA31C6F701}
AppName=Infinity Player
AppVersion=0.1.0
AppPublisher=Avinash Jadhav
DefaultDirName={autopf}\Infinity Player
DefaultGroupName=Infinity Player
OutputDir=..\build
OutputBaseFilename=InfinityPlayer-Setup-x64
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "..\build\Release\*"; DestDir: "{app}"; Excludes: "vc_redist.x64.exe"; Flags: recursesubdirs ignoreversion
Source: "..\build\Release\vc_redist.x64.exe"; DestDir: "{tmp}"; Flags: deleteafterinstall

[Icons]
Name: "{group}\Infinity Player"; Filename: "{app}\InfinityPlayer.exe"
Name: "{autodesktop}\Infinity Player"; Filename: "{app}\InfinityPlayer.exe"; Tasks: desktopicon

[Run]
Filename: "{tmp}\vc_redist.x64.exe"; Parameters: "/install /quiet /norestart"; StatusMsg: "Installing Microsoft Visual C++ Runtime..."; Flags: runhidden waituntilterminated; Check: not IsVCRedistInstalled
Filename: "{app}\InfinityPlayer.exe"; Description: "Launch Infinity Player"; Flags: postinstall nowait skipifsilent

[Code]
function IsVCRedistInstalled: Boolean;
var
  Installed: Cardinal;
begin
  Result := RegQueryDWordValue(HKLM64, 'SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64', 'Installed', Installed) and (Installed = 1);
end;
