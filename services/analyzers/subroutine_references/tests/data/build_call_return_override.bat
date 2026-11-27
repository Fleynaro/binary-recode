@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"

rem Build a tiny CRT-free x64 PE whose exported entry tail-jumps to an unowned target.

where cl >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo ERROR: MSVC tools are unavailable and vswhere.exe was not found.
        exit /b 1
    )
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL exit /b 1
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 exit /b 1
)

ml64 /nologo /c call_return_override.asm /Fo:call_return_override.obj
if errorlevel 1 exit /b 1
link /nologo call_return_override.obj /OUT:call_return_override.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:call_return_override_source /EXPORT:call_return_override_source ^
    /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1

del /q call_return_override.obj call_return_override.lib call_return_override.exp >nul 2>&1
echo Built call_return_override.exe
exit /b 0
