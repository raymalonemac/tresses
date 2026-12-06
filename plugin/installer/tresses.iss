; Inno Setup script for the Windows installer.
; Built by GitHub Actions:  iscc /DVersion=1.0.N /DSrc=<build artefacts> /DOut=<dist> tresses.iss

#ifndef Version
  #define Version "1.0.0"
#endif

[Setup]
AppName=Tresses
AppVersion={#Version}
AppPublisher=raymalonemac
AppPublisherURL=https://raymalonemac.github.io/tresses/
DefaultDirName={autopf}\Tresses
DisableProgramGroupPage=yes
DisableDirPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir={#Out}
OutputBaseFilename=Tresses-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=Tresses

[Components]
Name: "vst3"; Description: "VST3 plug-in"; Types: full compact custom; Flags: fixed
Name: "app"; Description: "Standalone app"; Types: full

[Files]
Source: "{#Src}\VST3\Tresses.vst3\*"; DestDir: "{commoncf64}\VST3\Tresses.vst3"; Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "{#Src}\Standalone\Tresses.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Tresses"; Filename: "{app}\Tresses.exe"; Components: app
