; Instalador do RichSong (Inno Setup 6). Instala na pasta do usuário, sem pedir administrador.
#define Versao "1.1.0"
[Setup]
AppId={{6B0F2B8E-3C7A-4F1E-9E7B-F0A5C1D2E3F4}
AppName=RichSong
AppVersion={#Versao}
AppPublisher=RichSong
DefaultDirName={localappdata}\RichSong
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=dist
OutputBaseFilename=RichSong-Instalador
SetupIconFile=recursos\icone.ico
UninstallDisplayIcon={app}\RichSong.exe
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes

[Languages]
Name: "pt"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Files]
Source: "build\deploy\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "RichSong"; ValueData: """{app}\RichSong.exe"""; Flags: uninsdeletevalue

[Run]
Filename: "{app}\RichSong.exe"; Description: "Abrir o RichSong e conectar ao meu perfil"; Flags: nowait postinstall

[UninstallRun]
Filename: "{cmd}"; Parameters: "/C taskkill /IM RichSong.exe /F"; Flags: runhidden; RunOnceId: "fechar"

[UninstallDelete]
Type: filesandordirs; Name: "{app}"
