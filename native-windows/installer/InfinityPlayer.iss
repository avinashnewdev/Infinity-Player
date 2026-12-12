[Setup]
AppId={{8A5A82F7-6E8D-4A9A-9C3C-4DDA31C6F701}
AppName=Infinity Player
AppVersion=0.1.0
AppPublisher=Avinash Jadhav
DefaultDirName={autopf}\Infinity Player
DefaultGroupName=Infinity Player
OutputDir=..\build
OutputBaseFilename=InfinityPlayer-Setup-x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "..\build\Release\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{group}\Infinity Player"; Filename: "{app}\InfinityPlayer.exe"
Name: "{autodesktop}\Infinity Player"; Filename: "{app}\InfinityPlayer.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\InfinityPlayer.exe"; Description: "Launch Infinity Player"; Flags: postinstall nowait skipifsilent
