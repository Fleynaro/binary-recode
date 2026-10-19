@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build a relocation-bearing CRT-free PE to isolate Ghidra Reference pointer-cell creation.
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
cl /nologo /c reference_pointer_cell.cpp /Fo:reference_pointer_cell.obj /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 exit /b 1
link /nologo reference_pointer_cell.obj /OUT:test_reference_pointer_cell.exe /SUBSYSTEM:CONSOLE /ENTRY:reference_pointer_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /BASE:0x140000000 /DYNAMICBASE /FIXED:NO /Brepro
if errorlevel 1 exit /b 1
del /q reference_pointer_cell.obj test_reference_pointer_cell.lib test_reference_pointer_cell.exp >nul 2>&1
echo Built test_reference_pointer_cell.exe
exit /b 0
