@echo off
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 || exit /b 1
cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build --target MixPilot_VST3 --parallel 4
