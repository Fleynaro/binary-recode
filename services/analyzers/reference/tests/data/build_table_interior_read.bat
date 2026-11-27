@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build the deterministic CRT-free x64 fixture for Reference's table/code callback ordering.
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
cl /nologo /c reference_table_interior_read.cpp /Fo:reference_table_interior_read.obj /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 exit /b 1
link /nologo reference_table_interior_read.obj /OUT:test_reference_table_interior_read.exe /SUBSYSTEM:CONSOLE /ENTRY:reference_table_interior_entry_point /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /FIXED /Brepro
if errorlevel 1 exit /b 1
del /q reference_table_interior_read.obj test_reference_table_interior_read.lib test_reference_table_interior_read.exp >nul 2>&1
echo Built test_reference_table_interior_read.exe
exit /b 0
