; Instalador Windows para RazerCool-ESP (NyeStudio)
#define MyAppName "RazerCool-ESP"
#define MyAppVersion "0.1.0"
#define MyAppPublisher "NyeStudio"
#define MyAppExeName "RazerCool-ESP.exe"

[Setup]
AppId={{7E8B7A62-49E1-4F7A-9B8E-3B2D14C6A901}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
OutputDir=..\..\dist\installer
OutputBaseFilename=RazerCool-ESP-Setup-{#MyAppVersion}
SetupIconFile=..\RazerCool.Desktop\razercool-esp.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Tasks]
Name: "desktopicon"; Description: "Crear acceso directo en el escritorio"; GroupDescription: "Opciones adicionales:"; Flags: unchecked
Name: "autostart"; Description: "Iniciar automáticamente con Windows (minimizada en bandeja)"; GroupDescription: "Opciones adicionales:"

[Files]
Source: "..\..\dist\win-x64\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Registry]
; Compatibilidad: limpia la entrada antigua de HKCU\Run si existía
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "{#MyAppName}"; Flags: deletevalue

[Run]
; Registra tarea programada con privilegios elevados para que arranque sin bloqueo UAC al iniciar sesión
Filename: "{sys}\schtasks.exe"; Parameters: "/Create /F /RL HIGHEST /SC ONLOGON /TN ""{#MyAppName}"" /TR ""\""{app}\{#MyAppExeName}\"" --minimized"""; Flags: runhidden waituntilterminated; Tasks: autostart
Filename: "{app}\{#MyAppExeName}"; Description: "Iniciar {#MyAppName}"; Flags: nowait postinstall skipifsilent shellexec

[UninstallRun]
Filename: "{sys}\schtasks.exe"; Parameters: "/Delete /F /TN ""{#MyAppName}"""; Flags: runhidden waituntilterminated; RunOnceId: "RemoveAutostartTask"
