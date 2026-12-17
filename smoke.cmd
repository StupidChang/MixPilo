@echo off
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 || exit /b 1
setlocal
set "JUCE_ROOT=JUCE"
if not exist "JUCE\CMakeLists.txt" set "JUCE_ROOT=build\_deps\juce-src"
cl /nologo /EHsc /std:c++17 /O2 /I "%JUCE_ROOT%\modules\juce_audio_processors_headless\format_types\VST3_SDK" vst_smoke.cpp || exit /b 1
vst_smoke.exe "%CD%\build\MixPilot_artefacts\Release\VST3\MixPilot.vst3\Contents\x86_64-win\MixPilot.vst3"

