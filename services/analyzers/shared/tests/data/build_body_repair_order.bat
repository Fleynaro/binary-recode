@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build the deterministic PE used to compare Ghidra's provider-body repair ordering.
where ml64 >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo ERROR: ml64.exe is not available and vswhere.exe was not found.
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

ml64 /nologo /c test_body_repair_order.asm /Fo:test_body_repair_order.obj
if errorlevel 1 exit /b 1
link /nologo test_body_repair_order.obj /OUT:test_body_repair_order.exe /SUBSYSTEM:CONSOLE /ENTRY:repair_order_fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:repair_order_fixture_entry /EXPORT:repair_order_low_candidate /EXPORT:repair_order_high_candidate
if errorlevel 1 exit /b 1
del /q test_body_repair_order.obj test_body_repair_order.lib test_body_repair_order.exp >nul 2>&1
echo Built test_body_repair_order.exe
exit /b 0
