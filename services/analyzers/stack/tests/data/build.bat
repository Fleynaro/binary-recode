@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build the deterministic CRT-free MSVC x64 Stack fixture with frame pointers.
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
cl /nologo /c test_stack.cpp /Fo:test_stack.obj /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 exit /b 1
ml64 /nologo /c test_stack_asm.asm /Fo:test_stack_asm.obj
if errorlevel 1 exit /b 1
link /nologo test_stack.obj test_stack_asm.obj /OUT:test_stack.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack.obj test_stack_asm.obj test_stack.lib test_stack.exp >nul 2>&1
echo Built test_stack.exe
exit /b 0
