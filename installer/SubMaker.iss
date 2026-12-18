; SubMaker installer: SubMaker + whisper.cpp + ffmpeg, with optional NVIDIA support
; and whisper models downloaded during setup.
;
; Don't compile this file directly: run make-installer.ps1, which fills the stage\ folder first.
;
; Installed layout:
;   {app}\submaker.exe, Qt files, ffmpeg.exe   (SubMaker finds ffmpeg.exe next to itself)
;   {app}\whisper\whisper-cli.exe + ggml DLLs  (the "whisper.cpp folder" SubMaker is pointed at)
;   {app}\whisper\models\ggml-*.bin            (downloaded during setup)

#define AppName "SubMaker"
#ifndef AppVersion
  #define AppVersion "0.1"
#endif
#define Stage "stage"

[Setup]
AppId={{6A3C2F1E-8B4D-4C7A-9E21-5D0B7F3A9C64}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=tojoon884-gif
AppPublisherURL=https://github.com/tojoon884-gif/submaker
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir=Output
OutputBaseFilename=SubMaker-Setup-{#AppVersion}
SetupIconFile=..\icons\submaker.ico
UninstallDisplayIcon={app}\submaker.exe
Compression=lzma2/max
SolidCompression=yes
LZMANumBlockThreads=4
WizardStyle=modern
LicenseFile={#Stage}\licenses\THIRD-PARTY-NOTICES.txt
; The whisperDir setting is written for the user who runs setup.
UsedUserAreasWarning=no
CloseApplications=yes

[Types]
Name: "full"; Description: "Recommended"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "main"; Description: "SubMaker, whisper.cpp (CPU) and ffmpeg"; Types: full custom; Flags: fixed
Name: "nvidia"; Description: "NVIDIA GPU acceleration (CUDA, 650 MB; GTX 16 / RTX 20 series or newer)"; Types: full
Name: "models"; Description: "Whisper speech models (downloaded during setup)"; Types: full
Name: "models\turbo"; Description: "large-v3-turbo: every language, most accurate, fast with NVIDIA (574 MB)"; Types: full; ExtraDiskSpaceRequired: 574041195
Name: "models\small"; Description: "small.en: English, good balance of speed and accuracy (466 MB)"; Types: full; ExtraDiskSpaceRequired: 487614201
Name: "models\medium"; Description: "medium.en: English, more accurate, about 3x slower (1.5 GB)"; ExtraDiskSpaceRequired: 1533774781

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
; SubMaker with its Qt files, and ffmpeg
Source: "{#Stage}\app\*"; DestDir: "{app}"; Components: main; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Stage}\licenses\*"; DestDir: "{app}\licenses"; Components: main; Flags: ignoreversion
; whisper.cpp: CPU part always, CUDA part only with the NVIDIA component
Source: "{#Stage}\whisper\*"; DestDir: "{app}\whisper"; Components: main; Flags: ignoreversion
Source: "{#Stage}\whisper-cuda\*"; DestDir: "{app}\whisper"; Components: nvidia; Flags: ignoreversion
; Models, downloaded into {tmp} on the Ready page (see [Code])
Source: "{tmp}\ggml-large-v3-turbo-q5_0.bin"; DestDir: "{app}\whisper\models"; Components: models\turbo; Flags: external ignoreversion skipifsourcedoesntexist
Source: "{tmp}\ggml-small.en.bin"; DestDir: "{app}\whisper\models"; Components: models\small; Flags: external ignoreversion skipifsourcedoesntexist
Source: "{tmp}\ggml-medium.en.bin"; DestDir: "{app}\whisper\models"; Components: models\medium; Flags: external ignoreversion skipifsourcedoesntexist
; Visual C++ runtime, needed by Qt and whisper.cpp
Source: "{#Stage}\vc_redist.x64.exe"; DestDir: "{tmp}"; Flags: deleteafterinstall

[Dirs]
Name: "{app}\whisper\models"

[InstallDelete]
; Without the NVIDIA component, remove CUDA files left by an earlier install
Type: files; Name: "{app}\whisper\ggml-cuda.dll"; Components: not nvidia
Type: files; Name: "{app}\whisper\cudart64_*.dll"; Components: not nvidia
Type: files; Name: "{app}\whisper\cublas*64_*.dll"; Components: not nvidia

[Registry]
; Point SubMaker at the bundled whisper.cpp, unless it already uses a working whisper.cpp folder.
Root: HKCU; Subkey: "Software\SubMaker\SubMaker"; ValueType: string; ValueName: "whisperDir"; ValueData: "{app}\whisper"; Check: NeedsWhisperDir

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\submaker.exe"; WorkingDir: "{app}"
Name: "{group}\Uninstall {#AppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\submaker.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{tmp}\vc_redist.x64.exe"; Parameters: "/install /quiet /norestart"; StatusMsg: "Installing the Visual C++ runtime..."; Flags: waituntilterminated
Filename: "{app}\submaker.exe"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Models the user added later in the models folder
Type: filesandordirs; Name: "{app}\whisper\models"

[Code]
var
  DownloadPage: TDownloadWizardPage;

function OnDownloadProgress(const Url, FileName: String; const Progress, ProgressMax: Int64): Boolean;
begin
  Result := True;
end;

procedure InitializeWizard;
begin
  DownloadPage := CreateDownloadPage(SetupMessage(msgWizardPreparing), SetupMessage(msgPreparingDesc), @OnDownloadProgress);
  // With an NVIDIA driver: the GPU part and the large-v3-turbo model.
  // Without one: no GPU part, and small.en, which is much faster on the CPU alone.
  if FileExists(ExpandConstant('{sys}\nvcuda.dll')) then
    WizardSelectComponents('!models\small')
  else
    WizardSelectComponents('!nvidia,!models\turbo');
end;

// True when this model is already installed with the right size, so it isn't downloaded again.
function ModelPresent(const FileName: String; Size: Int64): Boolean;
var
  Existing: Int64;
begin
  Result := FileSize64(ExpandConstant('{app}\whisper\models\') + FileName, Existing) and (Existing = Size);
end;

procedure AddModel(const Component, FileName: String; Size: Int64; const Sha256: String);
begin
  if WizardIsComponentSelected(Component) and not ModelPresent(FileName, Size) then
    DownloadPage.Add('https://huggingface.co/ggerganov/whisper.cpp/resolve/main/' + FileName, FileName, Sha256);
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if CurPageID <> wpReady then Exit;

  DownloadPage.Clear;
  AddModel('models\turbo', 'ggml-large-v3-turbo-q5_0.bin', 574041195, '394221709cd5ad1f40c46e6031ca61bce88931e6e088c188294c6d5a55ffa7e2');
  AddModel('models\small', 'ggml-small.en.bin', 487614201, 'c6138d6d58ecc8322097e0f987c32f1be8bb0a18532a3f88f734d1bbf9c41e5d');
  AddModel('models\medium', 'ggml-medium.en.bin', 1533774781, 'cc37e93478338ec7700281a7ac30a10128929eb8f427dda2e865faa8f6da4356');

  DownloadPage.Show;
  try
    try
      DownloadPage.Download;  // checks each file's SHA-256
    except
      if DownloadPage.AbortedByUser then
        Log('Model download cancelled.')
      else
        SuppressibleMsgBox('A model could not be downloaded:' + #13#10 + AddPeriod(GetExceptionMessage) + #13#10#13#10 +
          'Check the internet connection and try again.', mbCriticalError, MB_OK, IDOK);
      Result := False;
    end;
  finally
    DownloadPage.Hide;
  end;
end;

// Write whisperDir only if SubMaker isn't already set up with a working whisper.cpp folder.
function NeedsWhisperDir: Boolean;
var
  Dir: String;
begin
  Result := True;
  if RegQueryStringValue(HKCU, 'Software\SubMaker\SubMaker', 'whisperDir', Dir) and (Dir <> '') then
  begin
    StringChangeEx(Dir, '/', '\', True);
    if FileExists(AddBackslash(Dir) + 'whisper-cli.exe') or
       FileExists(AddBackslash(Dir) + 'build\bin\whisper-cli.exe') or
       FileExists(AddBackslash(Dir) + 'build\bin\Release\whisper-cli.exe') or
       FileExists(AddBackslash(Dir) + 'Release\whisper-cli.exe') then
      Result := False;
  end;
end;
