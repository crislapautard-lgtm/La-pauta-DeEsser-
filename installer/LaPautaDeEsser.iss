#define MyAppName "La Pauta DeEsser"
#define MyAppVersion "1.0.0"
[Setup]
AppId={{A2A0EED4-4F89-4B56-91F7-7C10B4A7DE55}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
DefaultDirName={autopf}\Common Files\VST3
DisableProgramGroupPage=yes
OutputDir=Output
OutputBaseFilename=LaPauta-DeEsser-Setup
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
Uninstallable=yes
[Files]
Source: "..\build\LaPautaDeEsser_artefacts\Release\VST3\La Pauta DeEsser.vst3\*"; DestDir: "{app}\La Pauta DeEsser.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
