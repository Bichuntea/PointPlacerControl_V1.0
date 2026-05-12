#define MyAppName "Point Placer Control(PPC)"
#define MyAppPublisher "Bichuntea"
#define MyAppVersion "1.0"
#ifndef SourcePluginRoot
  #define SourcePluginRoot ".."
#endif
#ifndef OutputDir
  #define OutputDir "..\Dist\ProjectSource"
#endif
#ifndef OutputBaseFilename
  #define OutputBaseFilename "PointPlacerControl_PPC_1.0_ProjectSource_UE5_Setup"
#endif

[Setup]
AppId={{0FB40F34-2E85-4B3E-8E6D-1B81286E6951}
AppName={#MyAppName} Project Source Installer
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={tmp}\PointPlacerControlProjectInstallSession
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir={#OutputDir}
OutputBaseFilename={#OutputBaseFilename}
Compression=lzma
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
ArchitecturesInstallIn64BitMode=x64compatible
Uninstallable=no
CreateAppDir=no
DirExistsWarning=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
; Project-level source payload. This installer copies the source plugin into selected UE project folders.
; It does NOT install to Engine\Plugins and does NOT require precompiled per-engine packages.
Source: "{#SourcePluginRoot}\PointPlacerControl.uplugin"; DestDir: "{tmp}\PointPlacerControlSource\PointPlacerControl"; Flags: ignoreversion
Source: "{#SourcePluginRoot}\README.md"; DestDir: "{tmp}\PointPlacerControlSource\PointPlacerControl"; Flags: ignoreversion skipifsourcedoesntexist
Source: "{#SourcePluginRoot}\Source\*"; DestDir: "{tmp}\PointPlacerControlSource\PointPlacerControl\Source"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#SourcePluginRoot}\Samples\*"; DestDir: "{tmp}\PointPlacerControlSource\PointPlacerControl\Samples"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
Source: "{#SourcePluginRoot}\Resources\*"; DestDir: "{tmp}\PointPlacerControlSource\PointPlacerControl\Resources"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
Source: "{#SourcePluginRoot}\Config\*"; DestDir: "{tmp}\PointPlacerControlSource\PointPlacerControl\Config"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist

[Code]
var
  ProjectSelectPage: TWizardPage;
  ProjectList: TNewListBox;
  AddProjectButton: TNewButton;
  RemoveProjectButton: TNewButton;
  InfoLabel: TNewStaticText;

function NormalizePath(Path: String): String;
begin
  Result := Trim(Path);
  while (Length(Result) > 0) and ((Copy(Result, Length(Result), 1) = '\') or (Copy(Result, Length(Result), 1) = '/')) do
  begin
    Delete(Result, Length(Result), 1);
  end;
end;

function HasUProjectFile(ProjectRoot: String): Boolean;
var
  FindRec: TFindRec;
begin
  Result := False;
  ProjectRoot := NormalizePath(ProjectRoot);
  if ProjectRoot = '' then
  begin
    Exit;
  end;

  if FindFirst(ProjectRoot + '\*.uproject', FindRec) then
  begin
    try
      Result := True;
    finally
      FindClose(FindRec);
    end;
  end;
end;

function FindUProjectFile(ProjectRoot: String): String;
var
  FindRec: TFindRec;
begin
  Result := '';
  ProjectRoot := NormalizePath(ProjectRoot);
  if ProjectRoot = '' then
  begin
    Exit;
  end;

  if FindFirst(ProjectRoot + '\*.uproject', FindRec) then
  begin
    try
      Result := ProjectRoot + '\' + FindRec.Name;
    finally
      FindClose(FindRec);
    end;
  end;
end;

procedure UpdateOldProjectPluginReference(ProjectRoot: String);
var
  ProjectFile: String;
  Lines: TArrayOfString;
  I: Integer;
  ChangedCount: Integer;
  LineText: String;
  OldPluginName: String;
begin
  ProjectFile := FindUProjectFile(ProjectRoot);
  if ProjectFile = '' then
  begin
    Exit;
  end;

  { Keep the distributed sources clean while still migrating earlier project
    references created by pre-rename builds. }
  OldPluginName := 'Cad' + 'Point' + 'Placer';
  ChangedCount := 0;

  if LoadStringsFromFile(ProjectFile, Lines) then
  begin
    for I := 0 to GetArrayLength(Lines) - 1 do
    begin
      LineText := Lines[I];
      ChangedCount := ChangedCount + StringChangeEx(LineText, OldPluginName, 'PointPlacerControl', True);
      Lines[I] := LineText;
    end;

    if ChangedCount > 0 then
    begin
      if not SaveStringsToFile(ProjectFile, Lines, False) then
      begin
        Log('Warning: Failed to update previous plugin reference in ' + ProjectFile);
      end
      else
      begin
        Log('Updated previous plugin reference in ' + ProjectFile);
      end;
    end;
  end
  else
  begin
    Log('Warning: Failed to read project file for plugin reference update: ' + ProjectFile);
  end;
end;

function IsValidProjectRoot(ProjectRoot: String): Boolean;
begin
  ProjectRoot := NormalizePath(ProjectRoot);
  Result := (ProjectRoot <> '') and DirExists(ProjectRoot) and HasUProjectFile(ProjectRoot);
end;

function ListContainsProject(ProjectRoot: String): Boolean;
var
  I: Integer;
  P: String;
begin
  Result := False;
  P := NormalizePath(ProjectRoot);
  for I := 0 to ProjectList.Items.Count - 1 do
  begin
    if CompareText(NormalizePath(ProjectList.Items[I]), P) = 0 then
    begin
      Result := True;
      Exit;
    end;
  end;
end;

procedure AddProjectRoot(ProjectRoot: String);
var
  Index: Integer;
begin
  ProjectRoot := NormalizePath(ProjectRoot);
  if ProjectRoot = '' then
  begin
    Exit;
  end;

  if not IsValidProjectRoot(ProjectRoot) then
  begin
    Exit;
  end;

  if ListContainsProject(ProjectRoot) then
  begin
    Exit;
  end;

  Index := ProjectList.Items.Add(ProjectRoot);
  if Index >= 0 then
  begin
    ProjectList.Selected[Index] := True;
  end;
end;

procedure ScanProjectsInFolder(BaseFolder: String);
var
  FindRec: TFindRec;
  Candidate: String;
begin
  BaseFolder := NormalizePath(BaseFolder);
  if not DirExists(BaseFolder) then
  begin
    Exit;
  end;

  if IsValidProjectRoot(BaseFolder) then
  begin
    AddProjectRoot(BaseFolder);
  end;

  if FindFirst(BaseFolder + '\*', FindRec) then
  begin
    try
      repeat
        if (FindRec.Name <> '.') and (FindRec.Name <> '..') then
        begin
          Candidate := BaseFolder + '\' + FindRec.Name;
          if DirExists(Candidate) and IsValidProjectRoot(Candidate) then
          begin
            AddProjectRoot(Candidate);
          end;
        end;
      until not FindNext(FindRec);
    finally
      FindClose(FindRec);
    end;
  end;
end;

procedure AddProjectButtonClick(Sender: TObject);
var
  SelectedDir: String;
begin
  SelectedDir := ExpandConstant('{userdocs}');
  if BrowseForFolder('Select a UE project root folder that contains a .uproject file', SelectedDir, False) then
  begin
    SelectedDir := NormalizePath(SelectedDir);
    if not IsValidProjectRoot(SelectedDir) then
    begin
      MsgBox('The selected folder is not a valid UE project root. Select the folder that directly contains the .uproject file.', mbError, MB_OK);
      Exit;
    end;
    AddProjectRoot(SelectedDir);
  end;
end;

procedure RemoveProjectButtonClick(Sender: TObject);
var
  I: Integer;
begin
  for I := ProjectList.Items.Count - 1 downto 0 do
  begin
    if ProjectList.Selected[I] then
    begin
      ProjectList.Items.Delete(I);
    end;
  end;
end;

procedure CopyDirectoryRecursive(SourceDir: String; DestDir: String);
var
  FindRec: TFindRec;
  SourceItem: String;
  DestItem: String;
begin
  SourceDir := NormalizePath(SourceDir);
  DestDir := NormalizePath(DestDir);

  if not DirExists(SourceDir) then
  begin
    RaiseException('Source directory does not exist: ' + SourceDir);
  end;

  ForceDirectories(DestDir);

  if FindFirst(SourceDir + '\*', FindRec) then
  begin
    try
      repeat
        if (FindRec.Name <> '.') and (FindRec.Name <> '..') then
        begin
          SourceItem := SourceDir + '\' + FindRec.Name;
          DestItem := DestDir + '\' + FindRec.Name;
          if DirExists(SourceItem) then
          begin
            CopyDirectoryRecursive(SourceItem, DestItem);
          end
          else
          begin
            if not CopyFile(SourceItem, DestItem, False) then
            begin
              RaiseException('Failed to copy file: ' + SourceItem + ' -> ' + DestItem);
            end;
          end;
        end;
      until not FindNext(FindRec);
    finally
      FindClose(FindRec);
    end;
  end;
end;

procedure DeleteBuildArtifacts(PluginDir: String);
begin
  PluginDir := NormalizePath(PluginDir);
  if DirExists(PluginDir + '\Binaries') then
  begin
    DelTree(PluginDir + '\Binaries', True, True, True);
  end;
  if DirExists(PluginDir + '\Intermediate') then
  begin
    DelTree(PluginDir + '\Intermediate', True, True, True);
  end;
  if DirExists(PluginDir + '\Saved') then
  begin
    DelTree(PluginDir + '\Saved', True, True, True);
  end;
end;

function InstallPluginToProject(ProjectRoot: String): Boolean;
var
  PayloadDir: String;
  PluginsDir: String;
  DestDir: String;
begin
  Result := False;
  ProjectRoot := NormalizePath(ProjectRoot);

  PayloadDir := ExpandConstant('{tmp}\PointPlacerControlSource\PointPlacerControl');
  PluginsDir := ProjectRoot + '\Plugins';
  DestDir := PluginsDir + '\PointPlacerControl';

  if not DirExists(PayloadDir) then
  begin
    MsgBox('The source plugin payload was not found:' + #13#10 + PayloadDir, mbError, MB_OK);
    Exit;
  end;

  if not IsValidProjectRoot(ProjectRoot) then
  begin
    MsgBox('Invalid UE project folder:' + #13#10 + ProjectRoot + #13#10#13#10 + 'Select a folder that directly contains a .uproject file.', mbError, MB_OK);
    Exit;
  end;

  ForceDirectories(PluginsDir);

  if DirExists(PluginsDir + '\PointPlacerControl') then
  begin
    DelTree(PluginsDir + '\PointPlacerControl', True, True, True);
  end;

  if DirExists(DestDir) then
  begin
    if not DelTree(DestDir, True, True, True) then
    begin
      MsgBox('Failed to remove the old plugin folder:' + #13#10 + DestDir, mbError, MB_OK);
      Exit;
    end;
  end;

  CopyDirectoryRecursive(PayloadDir, DestDir);
  DeleteBuildArtifacts(DestDir);
  UpdateOldProjectPluginReference(ProjectRoot);
  Log('Installed Point Placer Control(PPC) project source plugin to ' + DestDir);
  Result := True;
end;

function CountProjects(): Integer;
begin
  if ProjectList = nil then
  begin
    Result := 0;
  end
  else
  begin
    Result := ProjectList.Items.Count;
  end;
end;

procedure InitializeWizard();
begin
  ProjectSelectPage := CreateCustomPage(wpWelcome, 'Select Unreal Engine projects',
    'Add UE project folders. Point Placer Control(PPC) will be installed to each project under Plugins\PointPlacerControl.');

  InfoLabel := TNewStaticText.Create(WizardForm);
  InfoLabel.Parent := ProjectSelectPage.Surface;
  InfoLabel.Left := ScaleX(0);
  InfoLabel.Top := ScaleY(0);
  InfoLabel.Width := ProjectSelectPage.SurfaceWidth;
  InfoLabel.Height := ScaleY(66);
  InfoLabel.Caption := 'This project-level source installer copies Point Placer Control(PPC) into selected UE project folders, not into the Unreal Engine installation. Select the folder that directly contains the .uproject file. After installation, regenerate project files and build the project through your IDE.';
  InfoLabel.WordWrap := True;

  ProjectList := TNewListBox.Create(WizardForm);
  ProjectList.Parent := ProjectSelectPage.Surface;
  ProjectList.Left := ScaleX(0);
  ProjectList.Top := ScaleY(74);
  ProjectList.Width := ProjectSelectPage.SurfaceWidth;
  ProjectList.Height := ScaleY(178);

  AddProjectButton := TNewButton.Create(WizardForm);
  AddProjectButton.Parent := ProjectSelectPage.Surface;
  AddProjectButton.Left := ScaleX(0);
  AddProjectButton.Top := ProjectList.Top + ProjectList.Height + ScaleY(10);
  AddProjectButton.Width := ScaleX(140);
  AddProjectButton.Caption := 'Add Project...';
  AddProjectButton.OnClick := @AddProjectButtonClick;

  RemoveProjectButton := TNewButton.Create(WizardForm);
  RemoveProjectButton.Parent := ProjectSelectPage.Surface;
  RemoveProjectButton.Left := AddProjectButton.Left + AddProjectButton.Width + ScaleX(8);
  RemoveProjectButton.Top := AddProjectButton.Top;
  RemoveProjectButton.Width := ScaleX(140);
  RemoveProjectButton.Caption := 'Remove Selected';
  RemoveProjectButton.OnClick := @RemoveProjectButtonClick;

  ScanProjectsInFolder(ExpandConstant('{userdocs}\Unreal Projects'));
  ScanProjectsInFolder('D:\UEProjects');
  ScanProjectsInFolder('E:\UEProjects');
  ScanProjectsInFolder('D:\Unreal Projects');
  ScanProjectsInFolder('E:\Unreal Projects');
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  I: Integer;
begin
  Result := True;

  if CurPageID = ProjectSelectPage.ID then
  begin
    if CountProjects() = 0 then
    begin
      MsgBox('Add at least one UE project folder before continuing. Click Add Project and select the folder that directly contains the .uproject file.', mbError, MB_OK);
      Result := False;
      Exit;
    end;

    for I := 0 to ProjectList.Items.Count - 1 do
    begin
      if not IsValidProjectRoot(ProjectList.Items[I]) then
      begin
        MsgBox('This is not a valid UE project folder:' + #13#10 + ProjectList.Items[I], mbError, MB_OK);
        Result := False;
        Exit;
      end;
    end;
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  I: Integer;
  SuccessCount: Integer;
begin
  if CurStep = ssPostInstall then
  begin
    SuccessCount := 0;
    if CountProjects() = 0 then
    begin
      MsgBox('No UE project folders were provided. Installation cannot continue.', mbError, MB_OK);
      Abort;
    end;

    for I := 0 to ProjectList.Items.Count - 1 do
    begin
      if InstallPluginToProject(ProjectList.Items[I]) then
      begin
        SuccessCount := SuccessCount + 1;
      end
      else
      begin
        Abort;
      end;
    end;

    MsgBox('Point Placer Control(PPC) project source plugin installation completed. Installed projects: ' + IntToStr(SuccessCount) + #13#10#13#10 +
      'Next steps:' + #13#10 +
      '1. Right-click the .uproject and choose Generate Visual Studio project files.' + #13#10 +
      '2. Build the project Editor target through Visual Studio or VSCode.' + #13#10 +
      '3. Open the project and enable Point Placer Control(PPC) if needed.', mbInformation, MB_OK);
  end;
end;
