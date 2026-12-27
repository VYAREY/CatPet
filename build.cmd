@echo off
setlocal
cd /d "%~dp0"
if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto compile

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
set "VSROOT="
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT goto missing
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1

:compile
if not exist bin mkdir bin
rc /nologo /fo bin\app.res app.rc || exit /b 1
set "name=CatPet"
set "opts="
if /i "%~1"=="test" (
    set "name=check"
    set "opts=/DTESTCAT"
)
cl /nologo /O2 /fp:fast /MT /utf-8 /std:c++17 /EHsc /W4 /wd4244 /wd4305 /wd4267 ^
    /DUNICODE /D_UNICODE %opts% /Fo:bin\cat.obj /Fe:bin\%name%.exe main.cpp bin\app.res ^
    /link /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF user32.lib shell32.lib gdi32.lib ^
    gdiplus.lib ole32.lib dwmapi.lib shcore.lib
exit /b %errorlevel%

:missing
echo Install the Desktop development with C++ workload and Windows SDK in Visual Studio Installer.
exit /b 1
