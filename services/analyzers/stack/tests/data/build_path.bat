@echo off
setlocal EnableExtensions EnableDelayedExpansion

where cl >nul 2>&1
if errorlevel 1 goto :setup_visual_studio
where ml64 >nul 2>&1
if errorlevel 1 goto :setup_visual_studio
goto :build_fixture

:setup_visual_studio
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" exit /b 1
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL exit /b 1
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 exit /b 1

:build_fixture
ml64 /nologo /c test_stack_path_asm.asm /Fo:test_stack_path_asm.obj
if errorlevel 1 exit /b 1
link /nologo test_stack_path_asm.obj /OUT:test_stack_path.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack_path_asm.obj test_stack_path.lib test_stack_path.exp >nul 2>&1
echo Built test_stack_path.exe
exit /b 0
