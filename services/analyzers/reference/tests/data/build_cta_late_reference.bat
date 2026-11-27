@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build a CRT-free PE whose CTA-discovered code reads a string through an ordinary RIP-relative operand.
where cl >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo ERROR: MSVC cl.exe and vswhere.exe are unavailable.
        exit /b 1
    )
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL exit /b 1
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 exit /b 1
)
cl /nologo /c reference_cta_late_reference.cpp /Fo:reference_cta_late_reference.obj /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 exit /b 1
link /nologo reference_cta_late_reference.obj /OUT:test_reference_cta_late_reference.exe /SUBSYSTEM:CONSOLE /ENTRY:cta_late_reference_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /DYNAMICBASE /Brepro
if errorlevel 1 exit /b 1
del /q reference_cta_late_reference.obj test_reference_cta_late_reference.lib test_reference_cta_late_reference.exp >nul 2>&1
echo Built test_reference_cta_late_reference.exe
exit /b 0
