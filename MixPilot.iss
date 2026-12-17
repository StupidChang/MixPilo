[Setup]
#ifdef TestBuild
AppId=MixPilot.RC5.IsolatedTest
DefaultDirName={src}\sandbox
OutputDir=build\installer-test5
#else
AppId=MixPilot.VST3.User
DefaultDirName={localappdata}\Programs
OutputDir=dist
#endif
AppName=MixPilot VST3
AppVersion=1.0.0 RC5
AppPublisher=MixPilot
VersionInfoVersion=1.0.0.5
OutputBaseFilename=MixPilot-1.0.0-rc5-win64-Setup
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UsePreviousAppDir=no
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableWelcomePage=no
CreateAppDir=yes
UninstallFilesDir={app}\MixPilot
UninstallDisplayName=MixPilot VST3 1.0.0 RC5
WizardStyle=modern
CloseApplications=no
SetupLogging=no

[Files]
Source: "build\rc5-package\MixPilot.vst3\Contents\x86_64-win\MixPilot.vst3"; DestDir: "{app}\Common\VST3\MixPilot.vst3\Contents\x86_64-win"; Flags: ignoreversion
Source: "build\rc5-package\MixPilot.vst3\Contents\Resources\moduleinfo.json"; DestDir: "{app}\Common\VST3\MixPilot.vst3\Contents\Resources"; Flags: ignoreversion
Source: "build\rc5-package\QUICKSTART-zh-TW.md"; DestDir: "{app}\MixPilot"; Flags: ignoreversion

[Messages]
SetupWindowTitle=%1 安裝精靈
WelcomeLabel1=歡迎安裝 MixPilot VST3
WelcomeLabel2=版本 1.0.0 RC5  ·  Windows x64%n%n請先儲存工程並關閉 Studio One 和其他音樂軟體。%n%n安裝程式會更新同一路徑的舊版。若要保留舊版，請先備份到 VST3 掃描目錄以外的位置。%n%n按「下一步」確認安裝位置。
ButtonNext=下一步(&N) >
ButtonBack=< 上一步(&B)
ButtonCancel=取消
ButtonInstall=安裝(&I)
ButtonFinish=完成
ButtonYes=是(&Y)
ButtonNo=否(&N)
WizardReady=準備安裝
ReadyLabel1=按「安裝」為目前的 Windows 使用者安裝 MixPilot。
ReadyLabel2a=請確認下方的插件位置。
ReadyLabel2b=請確認下方的插件位置。
WizardInstalling=正在安裝 MixPilot
InstallingLabel=正在安裝 VST3 插件，請稍候。
StatusExtractFiles=正在解壓縮檔案…
FinishedHeadingLabel=MixPilot 安裝完成
FinishedLabelNoIcons=請重新開啟 Studio One 並掃描 VST3，在效果器清單搜尋 MixPilot。%n%n在插件上方按「圖解教學」即可查看操作步驟。
FinishedLabel=請重新開啟 Studio One 並掃描 VST3，在效果器清單搜尋 MixPilot。
ClickFinish=按「完成」關閉安裝精靈。
ExitSetupTitle=取消安裝
ExitSetupMessage=確定要離開安裝精靈嗎？
UninstallAppFullTitle=解除安裝 %1
ConfirmUninstall=請先關閉音樂軟體。確定要移除 %1 嗎？移除後不會自動還原舊版。
UninstalledAll=%1 已移除。

[Code]
function UpdateReadyMemo(Space, NewLine, MemoUserInfoInfo, MemoDirInfo, MemoTypeInfo,
  MemoComponentsInfo, MemoGroupInfo, MemoTasksInfo: String): String;
begin
  Result := 'VST3' + NewLine + ExpandConstant('{app}\Common\VST3\MixPilot.vst3') +
    NewLine + NewLine + '繁體中文指南' + NewLine + ExpandConstant('{app}\MixPilot\QUICKSTART-zh-TW.md');
end;
