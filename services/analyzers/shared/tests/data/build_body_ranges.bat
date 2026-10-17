@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build a deterministic PE containing a jump target beyond its .pdata row.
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

ml64 /nologo /c test_body_ranges.asm /Fo:test_body_ranges.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c test_body_ranges_cold.asm /Fo:test_body_ranges_cold.obj
if errorlevel 1 exit /b 1
link /nologo test_body_ranges.obj test_body_ranges_cold.obj /OUT:test_body_ranges.exe /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:fixture_entry /EXPORT:body_root /EXPORT:body_tail_root
if errorlevel 1 exit /b 1
del /q test_body_ranges.obj test_body_ranges_cold.obj test_body_ranges.lib test_body_ranges.exp >nul 2>&1
echo Built test_body_ranges.exe
exit /b 0
