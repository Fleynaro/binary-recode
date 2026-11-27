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
link /nologo test_stack.obj test_stack_asm.obj /OUT:test_stack.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_entry /EXPORT:__chkstk /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack.obj test_stack_asm.obj test_stack.lib test_stack.exp >nul 2>&1

ml64 /nologo /c test_stack_loop_alias.asm /Fo:test_stack_loop_alias.obj
if errorlevel 1 exit /b 1
link /nologo test_stack_loop_alias.obj /OUT:test_stack_loop_alias.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_probe_loop_carried_alias_candidate /NODEFAULTLIB /OPT:NOREF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack_loop_alias.obj test_stack_loop_alias.lib test_stack_loop_alias.exp >nul 2>&1

ml64 /nologo /c test_stack_loop_repeated_reference.asm /Fo:test_stack_loop_repeated_reference.obj
if errorlevel 1 exit /b 1
link /nologo test_stack_loop_repeated_reference.obj /OUT:test_stack_loop_repeated_reference.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_probe_loop_repeated_reference_candidate /NODEFAULTLIB /OPT:NOREF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack_loop_repeated_reference.obj test_stack_loop_repeated_reference.lib test_stack_loop_repeated_reference.exp >nul 2>&1

ml64 /nologo /c test_stack_call_residual.asm /Fo:test_stack_call_residual.obj
if errorlevel 1 exit /b 1
link /nologo test_stack_call_residual.obj /OUT:test_stack_call_residual.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_probe_call_residual_candidate /EXPORT:__security_check_cookie /NODEFAULTLIB /OPT:NOREF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack_call_residual.obj test_stack_call_residual.lib test_stack_call_residual.exp >nul 2>&1

ml64 /nologo /c test_stack_wrap32.asm /Fo:test_stack_wrap32.obj
if errorlevel 1 exit /b 1
link /nologo test_stack_wrap32.obj /OUT:test_stack_wrap32.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_probe_wrapped_stack_offset_candidate /EXPORT:__chkstk /NODEFAULTLIB /OPT:NOREF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack_wrap32.obj test_stack_wrap32.lib test_stack_wrap32.exp >nul 2>&1

ml64 /nologo /c test_stack_branch_dynamic_offset.asm /Fo:test_stack_branch_dynamic_offset.obj
if errorlevel 1 exit /b 1
link /nologo test_stack_branch_dynamic_offset.obj /OUT:test_stack_branch_dynamic_offset.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_probe_branch_dynamic_offset_candidate /NODEFAULTLIB /OPT:NOREF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack_branch_dynamic_offset.obj test_stack_branch_dynamic_offset.lib test_stack_branch_dynamic_offset.exp >nul 2>&1

ml64 /nologo /c test_stack_preserved_nonvolatile.asm /Fo:test_stack_preserved_nonvolatile.obj
if errorlevel 1 exit /b 1
link /nologo test_stack_preserved_nonvolatile.obj /OUT:test_stack_preserved_nonvolatile.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_probe_preserved_nonvolatile_candidate /NODEFAULTLIB /OPT:NOREF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack_preserved_nonvolatile.obj test_stack_preserved_nonvolatile.lib test_stack_preserved_nonvolatile.exp >nul 2>&1

ml64 /nologo /c test_stack_vector_alias.asm /Fo:test_stack_vector_alias.obj
if errorlevel 1 exit /b 1
link /nologo test_stack_vector_alias.obj /OUT:test_stack_vector_alias.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_probe_vector_alias_candidate /NODEFAULTLIB /OPT:NOREF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack_vector_alias.obj test_stack_vector_alias.lib test_stack_vector_alias.exp >nul 2>&1

ml64 /nologo /c test_stack_subregister_constant.asm /Fo:test_stack_subregister_constant.obj
if errorlevel 1 exit /b 1
link /nologo test_stack_subregister_constant.obj /OUT:test_stack_subregister_constant.exe /SUBSYSTEM:CONSOLE /ENTRY:stack_probe_subregister_stack_alias_candidate /NODEFAULTLIB /OPT:NOREF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stack_subregister_constant.obj test_stack_subregister_constant.lib test_stack_subregister_constant.exp >nul 2>&1

echo Built test_stack.exe and eight focused Stack fixtures
exit /b 0
