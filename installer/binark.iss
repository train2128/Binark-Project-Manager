; The Windows installer, made with Inno Setup 6. scripts\build-windows.ps1 builds the app and runs this with:
;   /DAppVersion=<x.y.z>   /DSourceDir=<the app folder>   /DOutputDir=<dist>
; It installs to Program Files, with a Start menu entry, a desktop shortcut and an entry under Installed apps.
; Run where an older version is installed, it offers to update that one in place; data is never touched.

#ifndef AppVersion
  #error Pass /DAppVersion=x.y.z, as scripts\build-windows.ps1 does
#endif
#ifndef SourceDir
  #error Pass /DSourceDir=<folder with binark-project-manager.exe>, as scripts\build-windows.ps1 does
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

#define AppName "Binark - Project Manager"
#define SetupName "Binark-Project-Manager-Setup-"
; Never change the AppGuid: it is how every later installer finds this installation to update it.
#define AppGuid "DFD40FE0-3A88-4C5E-AEF3-95FEBDB4CE22"

[Setup]
AppId={{{#AppGuid}}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=train2128
AppPublisherURL=https://github.com/train2128/Binark-Project-Manager
AppSupportURL=https://github.com/train2128/Binark-Project-Manager
VersionInfoVersion={#AppVersion}
VersionInfoProductName={#AppName}
DefaultDirName={autopf}\{#AppName}
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
SetupIconFile=..\app\theme\images\binark.ico
UninstallDisplayIcon={app}\binark-project-manager.exe
UninstallDisplayName={#AppName}
WizardStyle=modern
Compression=lzma2/max
SolidCompression=yes
OutputDir={#OutputDir}
OutputBaseFilename={#SetupName}{#AppVersion}
; A running Binark is closed before its files are replaced. It starts again from the last page.
CloseApplications=force
RestartApplications=no
SetupMutex=BinarkSetup-{#AppGuid}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[InstallDelete]
; An update replaces the whole program, so files the new version no longer has do not stay behind.
Type: filesandordirs; Name: "{app}\qml"
Type: filesandordirs; Name: "{app}\plugins"
Type: files; Name: "{app}\*.dll"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\binark-project-manager.exe"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\binark-project-manager.exe"; Tasks: desktopicon

[Run]
; As the person who started the installer, not as administrator, so the app uses their own data.
Filename: "{app}\binark-project-manager.exe"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent runasoriginaluser

[Code]
const
  UninstallKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{{#AppGuid}}_is1';

var
  InstalledVersion: String; // '' when this app is not installed yet

// Compares two versions such as 1.0 and 1.0.2: below 0 when A is older, 0 when the same, above 0 when newer.
function CompareVersions(A, B: String): Integer;
var
  DotA, DotB, PartA, PartB: Integer;
begin
  Result := 0;
  while (Result = 0) and ((A <> '') or (B <> '')) do
  begin
    DotA := Pos('.', A);
    if DotA = 0 then
      DotA := Length(A) + 1;
    DotB := Pos('.', B);
    if DotB = 0 then
      DotB := Length(B) + 1;
    PartA := StrToIntDef(Copy(A, 1, DotA - 1), 0);
    PartB := StrToIntDef(Copy(B, 1, DotB - 1), 0);
    Delete(A, 1, DotA);
    Delete(B, 1, DotB);
    if PartA < PartB then
      Result := -1
    else if PartA > PartB then
      Result := 1;
  end;
end;

function Updating(): Boolean;
begin
  Result := (InstalledVersion <> '') and (CompareVersions(InstalledVersion, '{#AppVersion}') < 0);
end;

function InitializeSetup(): Boolean;
var
  Order: Integer;
begin
  Result := True;
  if not RegQueryStringValue(HKLM, UninstallKey, 'DisplayVersion', InstalledVersion) then
    InstalledVersion := '';
  if InstalledVersion = '' then
    Exit;
  Order := CompareVersions(InstalledVersion, '{#AppVersion}');
  if Order < 0 then
    Result := SuppressibleMsgBox(FmtMessage('{#AppName} %1 is installed. Update it to version %2?'#13#10#13#10 +
      'Your projects, notes and settings are kept.', [InstalledVersion, '{#AppVersion}']),
      mbConfirmation, MB_YESNO, IDYES) = IDYES
  else if Order = 0 then
    Result := SuppressibleMsgBox(FmtMessage('{#AppName} %1 is already installed. Install it again?'#13#10#13#10 +
      'This repairs the program files. Your projects, notes and settings are kept.', [InstalledVersion]),
      mbConfirmation, MB_YESNO, IDYES) = IDYES
  else
    Result := SuppressibleMsgBox(FmtMessage('A newer {#AppName}, version %1, is installed. This installer has the older ' +
      'version %2.'#13#10#13#10'The older version may not be able to read what the newer one saved. ' +
      'Replace the newer version anyway?', [InstalledVersion, '{#AppVersion}']),
      mbError, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES;
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if not Updating() then
    Exit;
  if CurPageID = wpReady then
  begin
    WizardForm.PageNameLabel.Caption := 'Ready to update';
    WizardForm.PageDescriptionLabel.Caption :=
      FmtMessage('{#AppName} will be updated from version %1 to %2.', [InstalledVersion, '{#AppVersion}']);
    WizardForm.ReadyLabel.Caption := 'Click Update to continue.';
    WizardForm.NextButton.Caption := 'Update';
  end
  else if CurPageID = wpFinished then
    WizardForm.FinishedLabel.Caption := '{#AppName} has been updated to version {#AppVersion}.';
end;

// The uninstaller has no automatic way to close the app, so it ends this installation's own binark-project-manager.exe.
function StopRunningApp(Ask: Boolean): Boolean;
var
  Locator, Wmi, Found, Running: Variant;
  Path: String;
  I: Integer;
begin
  Result := True;
  try
    Path := ExpandConstant('{app}\binark-project-manager.exe');
    StringChangeEx(Path, '\', '\\', True);
    Locator := CreateOleObject('WbemScripting.SWbemLocator');
    Wmi := Locator.ConnectServer('.', 'root\CIMV2');
    Found := Wmi.ExecQuery('SELECT * FROM Win32_Process WHERE ExecutablePath = "' + Path + '"');
    if Found.Count = 0 then
      Exit;
    if Ask and (SuppressibleMsgBox('{#AppName} is running. Close it and continue?', mbConfirmation, MB_YESNO, IDYES) <> IDYES) then
    begin
      Result := False;
      Exit;
    end;
    for I := 0 to Found.Count - 1 do
    begin
      Running := Found.ItemIndex(I);
      Running.Terminate();
    end;
    Sleep(1000);
  except
    Log('Could not look for a running {#AppName}: ' + GetExceptionMessage);
  end;
end;

function InitializeUninstall(): Boolean;
begin
  Result := StopRunningApp(True);
end;
