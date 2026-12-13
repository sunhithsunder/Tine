@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
set "flags=/nologo /std:c++17 /O2 /EHsc /MT /D_CRT_SECURE_NO_WARNINGS"
cl %flags% /LD tine.cpp /Fobuild\tine.obj /link /OUT:build\Tine.vst3 /IMPLIB:build\tine.lib || exit /b 1
if not exist check.cpp exit /b 0
cl %flags% check.cpp /Fobuild\check.obj /Febuild\check.exe /link user32.lib gdi32.lib || exit /b 1
cd build
check.exe
