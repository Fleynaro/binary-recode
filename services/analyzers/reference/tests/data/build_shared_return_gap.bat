@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build the deterministic PE for a Reference-discovered jump whose destination has no function metadata.
where cl >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo ERROR: MSVC cl.exe, ml64.exe, and vswhere.exe are unavailable.
        exit /b 1
    )
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL exit /b 1
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 exit /b 1
)
where ml64 >nul 2>&1
if errorlevel 1 (
    echo ERROR: ml64.exe is unavailable after initializing the x64 toolchain.
    exit /b 1
)

pushd "%~dp0"
cl /nologo /c reference_shared_return_gap.cpp /Fo:reference_shared_return_gap.obj /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 goto :failed
ml64 /nologo /c /Foreference_shared_return_gap_asm.obj reference_shared_return_gap.asm
if errorlevel 1 goto :failed
link /nologo reference_shared_return_gap.obj reference_shared_return_gap_asm.obj /OUT:test_reference_shared_return_gap.exe /SUBSYSTEM:CONSOLE /ENTRY:reference_shared_return_gap_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /FIXED /Brepro
if errorlevel 1 goto :failed

del /q reference_shared_return_gap.obj reference_shared_return_gap_asm.obj test_reference_shared_return_gap.lib test_reference_shared_return_gap.exp >nul 2>&1
echo Built test_reference_shared_return_gap.exe
popd
exit /b 0

:failed
popd
exit /b 1
