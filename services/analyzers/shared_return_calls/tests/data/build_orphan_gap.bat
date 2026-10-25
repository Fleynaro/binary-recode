@echo off
setlocal EnableExtensions EnableDelayedExpansion

where ml64 >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" exit /b 1
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL exit /b 1
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 exit /b 1
)

ml64 /nologo /c shared_return_orphan_gap.asm /Fo:shared_return_orphan_gap.obj
if errorlevel 1 exit /b 1
link /nologo shared_return_orphan_gap.obj /OUT:test_shared_return_orphan_gap.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_orphan_gap_previous /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_orphan_gap_previous /EXPORT:shared_return_orphan_gap_source /EXPORT:shared_return_orphan_gap_boundary /EXPORT:shared_return_orphan_gap_target
if errorlevel 1 exit /b 1
del /q shared_return_orphan_gap.obj test_shared_return_orphan_gap.lib test_shared_return_orphan_gap.exp >nul 2>&1
echo Built test_shared_return_orphan_gap.exe
exit /b 0
