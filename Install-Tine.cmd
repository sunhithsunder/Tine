@echo off
setlocal
set "src=%~dp0VST3\Tine.vst3\Contents\x86_64-win\Tine.vst3"
set "dst=%CommonProgramFiles%\VST3\Tine.vst3"
if "%~1"=="--check" set "dst=%~dp0Test Common Files\VST3\Tine.vst3"
if not exist "%src%" (
 echo Extract the whole ZIP first. The plug-in file could not be found.
 goto fail
)
if exist "%dst%" (
 echo Tine already exists. No files were changed.
 echo Check "%dst%" before installing another copy.
 goto fail
)
mkdir "%dst%\Contents\x86_64-win" || goto fail
copy /B "%src%" "%dst%\Contents\x86_64-win\Tine.vst3" >nul || goto fail
fc /B "%src%" "%dst%\Contents\x86_64-win\Tine.vst3" >nul || goto fail
echo Tine installed and verified in "%dst%".
echo Start Live and enable the VST3 system folder in Plug-Ins settings.
if not "%~1"=="--check" pause
exit /b 0
:fail
echo Installation stopped. See the manual copy instructions in START-HERE.txt.
if not "%~1"=="--check" pause
exit /b 1
