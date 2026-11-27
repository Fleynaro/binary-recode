@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build the fixture as a deterministic, CRT-free MSVC x64 PE.
where cl >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo ERROR: MSVC cl.exe is not available and vswhere.exe was not found.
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

cl /nologo /c test_constant_propagation.cpp /Fo:test_constant_propagation.obj ^
    /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- ^
    /W4 /WX /Brepro
if errorlevel 1 exit /b 1
link /nologo test_constant_propagation.obj /OUT:test_constant_propagation.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_constant_propagation.obj test_constant_propagation.lib test_constant_propagation.exp >nul 2>&1
echo Built test_constant_propagation.exe

cl /nologo /c test_stored_pointer_reference.cpp /Fo:test_stored_pointer_reference.obj ^
    /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- ^
    /W4 /WX /Brepro
if errorlevel 1 exit /b 1
cl /nologo /c test_indirect_call_target.cpp /Fo:test_indirect_call_target.obj ^
    /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- ^
    /W4 /WX /Brepro
if errorlevel 1 exit /b 1
link /nologo test_stored_pointer_reference.obj test_indirect_call_target.obj /OUT:test_stored_pointer_reference.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_stored_pointer_reference.obj test_indirect_call_target.obj ^
    test_stored_pointer_reference.lib test_stored_pointer_reference.exp >nul 2>&1
echo Built test_stored_pointer_reference.exe

ml64 /nologo /c test_indirect_rva_call.asm /Fo:test_indirect_rva_call.obj
if errorlevel 1 exit /b 1
link /nologo test_indirect_rva_call.obj /OUT:test_indirect_rva_call.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /Brepro
if errorlevel 1 exit /b 1
del /q test_indirect_rva_call.obj test_indirect_rva_call.lib test_indirect_rva_call.exp >nul 2>&1
echo Built test_indirect_rva_call.exe

ml64 /nologo /c test_computed_call_within_parent.asm /Fo:test_computed_call_within_parent.obj
if errorlevel 1 exit /b 1
link /nologo test_computed_call_within_parent.obj /OUT:test_computed_call_within_parent.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /Brepro
if errorlevel 1 exit /b 1
del /q test_computed_call_within_parent.obj test_computed_call_within_parent.lib test_computed_call_within_parent.exp >nul 2>&1
echo Built test_computed_call_within_parent.exe

ml64 /nologo /c test_call_return_stack_alias.asm /Fo:test_call_return_stack_alias.obj
if errorlevel 1 exit /b 1
link /nologo test_call_return_stack_alias.obj /OUT:test_call_return_stack_alias.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /Brepro
if errorlevel 1 exit /b 1
del /q test_call_return_stack_alias.obj test_call_return_stack_alias.lib test_call_return_stack_alias.exp >nul 2>&1
echo Built test_call_return_stack_alias.exe

ml64 /nologo /c test_indirect_stack_jump.asm /Fo:test_indirect_stack_jump.obj
if errorlevel 1 exit /b 1
link /nologo test_indirect_stack_jump.obj /OUT:test_indirect_stack_jump.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /EXPORT:orphan_stack_jump /EXPORT:computed_jump_site ^
    /EXPORT:computed_target /Brepro
if errorlevel 1 exit /b 1
del /q test_indirect_stack_jump.obj test_indirect_stack_jump.lib test_indirect_stack_jump.exp >nul 2>&1
echo Built test_indirect_stack_jump.exe

ml64 /nologo /c test_indirect_stack_xchg_jump.asm /Fo:test_indirect_stack_xchg_jump.obj
if errorlevel 1 exit /b 1
link /nologo test_indirect_stack_xchg_jump.obj /OUT:test_indirect_stack_xchg_jump.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /EXPORT:orphan_stack_jump /EXPORT:computed_jump_site ^
    /EXPORT:computed_target /Brepro
if errorlevel 1 exit /b 1
del /q test_indirect_stack_xchg_jump.obj test_indirect_stack_xchg_jump.lib test_indirect_stack_xchg_jump.exp >nul 2>&1
echo Built test_indirect_stack_xchg_jump.exe
exit /b 0
