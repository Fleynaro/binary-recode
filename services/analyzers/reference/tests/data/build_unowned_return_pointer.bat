@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build a relocatable CRT-free PE for constant propagation at Reference-discovered unowned return code.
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
cl /nologo /c reference_unowned_return_pointer.cpp /Fo:reference_unowned_return_pointer.obj /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 exit /b 1
link /nologo reference_unowned_return_pointer.obj /OUT:test_reference_unowned_return_pointer.exe /SUBSYSTEM:CONSOLE /ENTRY:reference_unowned_return_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /BASE:0x140000000 /DYNAMICBASE /FIXED:NO /Brepro
if errorlevel 1 exit /b 1
del /q reference_unowned_return_pointer.obj test_reference_unowned_return_pointer.lib test_reference_unowned_return_pointer.exp >nul 2>&1
echo Built test_reference_unowned_return_pointer.exe
exit /b 0
