@echo off
setlocal EnableExtensions EnableDelayedExpansion
pushd "%~dp0"

rem Build the CRT-free PE used to isolate Reference-triggered call discovery.
where cl >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo ERROR: MSVC cl.exe, ml64.exe, and vswhere.exe are unavailable.
        popd
        exit /b 1
    )
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL (
        echo ERROR: An MSVC x64 toolchain was not found.
        popd
        exit /b 1
    )
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 (
        popd
        exit /b 1
    )
)
where ml64 >nul 2>&1
if errorlevel 1 (
    echo ERROR: ml64.exe is unavailable after initializing the x64 toolchain.
    popd
    exit /b 1
)

cl /nologo /c reference_discovered_calls.cpp /Fo:reference_discovered_calls.obj /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 (
    popd
    exit /b 1
)
ml64 /nologo /c /Foreference_discovered_calls_asm.obj reference_discovered_calls.asm
if errorlevel 1 (
    popd
    exit /b 1
)
link /nologo reference_discovered_calls.obj reference_discovered_calls_asm.obj /OUT:test_reference_discovered_calls.exe /SUBSYSTEM:CONSOLE /ENTRY:reference_discovered_call_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 (
    popd
    exit /b 1
)

del /q reference_discovered_calls.obj reference_discovered_calls_asm.obj >nul 2>&1
del /q test_reference_discovered_calls.lib test_reference_discovered_calls.exp >nul 2>&1
echo Built test_reference_discovered_calls.exe
popd
exit /b 0
