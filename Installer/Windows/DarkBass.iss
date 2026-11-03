[Setup]
AppId={{CC2232BF-7999-42D1-A559-29AE75CF60A9}
AppName=DarkBass
AppVersion={#AppVersion}
AppPublisher=Moth Production
AppPublisherURL=https://mothproduction.hu
DefaultDirName={autopf}\Moth Production\DarkBass
DefaultGroupName=Moth Production
OutputBaseFilename=installer
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallDisplayIcon={app}\DarkBass.exe
WizardStyle=modern
[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom
[Components]
Name: "vst3"; Description: "VST3 plug-in"; Types: full custom
Name: "standalone"; Description: "Standalone application"; Types: full custom
[Files]
Source: "{#SourceRoot}\VST3\DarkBass.vst3\*"; DestDir: "{commoncf64}\VST3\DarkBass.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: vst3
Source: "{#SourceRoot}\Standalone\DarkBass.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: standalone
[Icons]
Name: "{group}\DarkBass"; Filename: "{app}\DarkBass.exe"; Components: standalone
