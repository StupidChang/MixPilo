@echo off
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 || exit /b 1
for %%t in (test meter_test spectrum_test strip_test overlap_test group_test arrangement_test effectiveness_test) do (
 cl /nologo /EHsc /std:c++17 /O2 %%t.cpp || exit /b 1
 .\%%t.exe || exit /b 1
)


