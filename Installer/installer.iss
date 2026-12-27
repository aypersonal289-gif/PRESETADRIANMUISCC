[Setup]
AppName=PRESET ADRIANMUISC
AppVersion=1.0.0
AppPublisher=ADRIANMUISC
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=Output
OutputBaseFilename=PRESET_ADRIANMUISC_Instalador
Uninstallable=yes
UninstallFilesDir={commonappdata}\PRESET ADRIANMUISC

[Files]
Source: "..\build\ADM_artefacts\Release\VST3\PRESET ADRIANMUISC.vst3\*"; DestDir: "{commoncf64}\VST3\PRESET ADRIANMUISC.vst3"; Flags: recursesubdirs ignoreversion
