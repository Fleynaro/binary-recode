@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem This source-only optimized fixture stays separate from the broader analyzer PE and has no debug-prototype input.
set "SOURCE_DIR=%~dp0"
set "OUTPUT_DIR=%~1"
if not defined OUTPUT_DIR set "OUTPUT_DIR=%SOURCE_DIR%"
if not exist "%OUTPUT_DIR%" mkdir "%OUTPUT_DIR%"
if errorlevel 1 exit /b 1

where cl >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo ERROR: MSVC cl.exe is unavailable and vswhere.exe was not found.
        exit /b 1
    )
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL (
        echo ERROR: An MSVC installation with x64 tools was not found.
        exit /b 1
    )
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 exit /b 1
)

pushd "%OUTPUT_DIR%"
if errorlevel 1 exit /b 1

cl /nologo /c "%SOURCE_DIR%hypothesis_f10_fixture.cpp" /Fo:hypothesis_f10_fixture.obj ^
    /O2 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 (popd & exit /b 1)

link /nologo hypothesis_f10_fixture.obj kernel32.lib ^
    /OUT:hypothesis_f10_fixture.exe /SUBSYSTEM:CONSOLE /ENTRY:hypothesis_f10_fixture_entry ^
    /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /BREPRO
if errorlevel 1 (popd & exit /b 1)

del /q hypothesis_f10_fixture.obj >nul 2>&1
del /q hypothesis_f10_fixture.lib hypothesis_f10_fixture.exp >nul 2>&1
popd
echo Built hypothesis_f10_fixture.exe without a PDB or C runtime.
exit /b 0
