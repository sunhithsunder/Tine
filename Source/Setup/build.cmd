@echo off
setlocal
cd /d "%~dp0"
if not exist "..\build" mkdir "..\build"
set "out=..\build"
set "flags=/nologo /std:c++17 /utf-8 /W4 /O2 /MT /EHsc /DUNICODE /D_UNICODE"
set "libs=user32.lib gdi32.lib shell32.lib ole32.lib uuid.lib"
rc /nologo /fo "%out%\setup.res" setup.rc || exit /b 1
cl %flags% setup.cpp "%out%\setup.res" /Fo"%out%\setup.obj" /Fe"%out%\Tine-Setup-1.1-x64.exe" /link %libs% /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" /DYNAMICBASE /NXCOMPAT || exit /b 1
cl %flags% /DTINE_TEST setup.cpp "%out%\setup.res" /Fo"%out%\test-setup.obj" /Fe"%out%\test-setup.exe" /link %libs% || exit /b 1
cd "%out%"
test-setup.exe || exit /b 1
