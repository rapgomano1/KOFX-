[Setup]
AppName=KO FX
AppVersion=1.0.0
DefaultDirName={commoncf64}\VST3\KO FX.vst3
DisableDirPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=KOFX-Setup
OutputDir=..\dist
[Files]
Source: "..\build\KOFX_artefacts\Release\VST3\KO FX.vst3\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
