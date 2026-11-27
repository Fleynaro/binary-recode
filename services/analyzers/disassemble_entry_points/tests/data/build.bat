@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build a deterministic CRT-free MSVC x64 PE for Disassemble Entry Points.

where cl >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo ERROR: MSVC cl.exe is not available and vswhere.exe was not found.
        exit /b 1
    )
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL exit /b 1
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 exit /b 1
)

cl /nologo /c test_disassemble_entry_points.cpp /Fo:test_disassemble_entry_points.obj ^
    /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 exit /b 1
link /nologo test_disassemble_entry_points.obj /OUT:test_disassemble_entry_points.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF ^
    /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_disassemble_entry_points.obj test_disassemble_entry_points.lib test_disassemble_entry_points.exp >nul 2>&1
echo Built test_disassemble_entry_points.exe

ml64 /nologo /c test_external_entry_boundary.asm /Fo:test_external_entry_boundary.obj
if errorlevel 1 exit /b 1
link /nologo test_external_entry_boundary.obj /OUT:test_external_entry_boundary.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /EXPORT:preceding_entry /EXPORT:later_entry ^
    /EXPORT:branch_queue_entry /EXPORT:__security_check_cookie /Brepro
if errorlevel 1 exit /b 1
del /q test_external_entry_boundary.obj test_external_entry_boundary.lib test_external_entry_boundary.exp >nul 2>&1
echo Built test_external_entry_boundary.exe

ml64 /nologo /c test_call_fallthrough_commit_order.asm /Fo:test_call_fallthrough_commit_order.obj
if errorlevel 1 exit /b 1
link /nologo test_call_fallthrough_commit_order.obj /OUT:test_call_fallthrough_commit_order.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /EXPORT:discovered_target /Brepro
if errorlevel 1 exit /b 1
del /q test_call_fallthrough_commit_order.obj test_call_fallthrough_commit_order.lib test_call_fallthrough_commit_order.exp >nul 2>&1
echo Built test_call_fallthrough_commit_order.exe

ml64 /nologo /c test_call_commit_instruction_set_boundary.asm /Fo:test_call_commit_instruction_set_boundary.obj
if errorlevel 1 exit /b 1
link /nologo test_call_commit_instruction_set_boundary.obj /OUT:test_call_commit_instruction_set_boundary.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /EXPORT:discovered_target /Brepro
if errorlevel 1 exit /b 1
del /q test_call_commit_instruction_set_boundary.obj test_call_commit_instruction_set_boundary.lib test_call_commit_instruction_set_boundary.exp >nul 2>&1
echo Built test_call_commit_instruction_set_boundary.exe

ml64 /nologo /c test_forward_branch_revisits_fallthrough.asm /Fo:test_forward_branch_revisits_fallthrough.obj
if errorlevel 1 exit /b 1
link /nologo test_forward_branch_revisits_fallthrough.obj /OUT:test_forward_branch_revisits_fallthrough.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /Brepro
if errorlevel 1 exit /b 1
del /q test_forward_branch_revisits_fallthrough.obj test_forward_branch_revisits_fallthrough.lib test_forward_branch_revisits_fallthrough.exp >nul 2>&1
echo Built test_forward_branch_revisits_fallthrough.exe

ml64 /nologo /c test_overlapping_branch_paths_decode_twice.asm /Fo:test_overlapping_branch_paths_decode_twice.obj
if errorlevel 1 exit /b 1
link /nologo test_overlapping_branch_paths_decode_twice.obj /OUT:test_overlapping_branch_paths_decode_twice.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_bootstrap /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /Brepro
if errorlevel 1 exit /b 1
del /q test_overlapping_branch_paths_decode_twice.obj test_overlapping_branch_paths_decode_twice.lib test_overlapping_branch_paths_decode_twice.exp >nul 2>&1
echo Built test_overlapping_branch_paths_decode_twice.exe

ml64 /nologo /c test_placeholder_seed_batch_order.asm /Fo:test_placeholder_seed_batch_order.obj
if errorlevel 1 exit /b 1
link /nologo test_placeholder_seed_batch_order.obj /OUT:test_placeholder_seed_batch_order.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_branch_seed /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_branch_seed /EXPORT:fixture_fallthrough_seed /Brepro
if errorlevel 1 exit /b 1
del /q test_placeholder_seed_batch_order.obj test_placeholder_seed_batch_order.lib test_placeholder_seed_batch_order.exp >nul 2>&1
echo Built test_placeholder_seed_batch_order.exe

ml64 /nologo /c test_placeholder_same_phase_batch.asm /Fo:test_placeholder_same_phase_batch.obj
if errorlevel 1 exit /b 1
link /nologo test_placeholder_same_phase_batch.obj /OUT:test_placeholder_same_phase_batch.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_branch_seed /EXPORT:fixture_fallthrough_seed /Brepro
if errorlevel 1 exit /b 1
del /q test_placeholder_same_phase_batch.obj test_placeholder_same_phase_batch.lib test_placeholder_same_phase_batch.exp >nul 2>&1
echo Built test_placeholder_same_phase_batch.exe

ml64 /nologo /c test_placeholder_branch_to_existing_target.asm /Fo:test_placeholder_branch_to_existing_target.obj
if errorlevel 1 exit /b 1
link /nologo test_placeholder_branch_to_existing_target.obj /OUT:test_placeholder_branch_to_existing_target.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_branch_seed /EXPORT:fixture_fallthrough_seed /Brepro
if errorlevel 1 exit /b 1
del /q test_placeholder_branch_to_existing_target.obj test_placeholder_branch_to_existing_target.lib ^
    test_placeholder_branch_to_existing_target.exp >nul 2>&1
echo Built test_placeholder_branch_to_existing_target.exe

ml64 /nologo /c test_existing_fallthrough_revisits_prior_branch_block.asm /Fo:test_existing_fallthrough_revisits_prior_branch_block.obj
if errorlevel 1 exit /b 1
link /nologo test_existing_fallthrough_revisits_prior_branch_block.obj /OUT:test_existing_fallthrough_revisits_prior_branch_block.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /Brepro
if errorlevel 1 exit /b 1
del /q test_existing_fallthrough_revisits_prior_branch_block.obj ^
    test_existing_fallthrough_revisits_prior_branch_block.lib ^
    test_existing_fallthrough_revisits_prior_branch_block.exp >nul 2>&1
echo Built test_existing_fallthrough_revisits_prior_branch_block.exe

ml64 /nologo /c test_fallthrough_revisits_instruction_after_set_boundary.asm /Fo:test_fallthrough_revisits_instruction_after_set_boundary.obj
if errorlevel 1 exit /b 1
link /nologo test_fallthrough_revisits_instruction_after_set_boundary.obj /OUT:test_fallthrough_revisits_instruction_after_set_boundary.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /Brepro
if errorlevel 1 exit /b 1
del /q test_fallthrough_revisits_instruction_after_set_boundary.obj ^
    test_fallthrough_revisits_instruction_after_set_boundary.lib ^
    test_fallthrough_revisits_instruction_after_set_boundary.exp >nul 2>&1
echo Built test_fallthrough_revisits_instruction_after_set_boundary.exe

ml64 /nologo /c test_priority_branch_over_current_branch_after_set_boundary.asm /Fo:test_priority_branch_over_current_branch_after_set_boundary.obj
if errorlevel 1 exit /b 1
link /nologo test_priority_branch_over_current_branch_after_set_boundary.obj /OUT:test_priority_branch_over_current_branch_after_set_boundary.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /Brepro
if errorlevel 1 exit /b 1
del /q test_priority_branch_over_current_branch_after_set_boundary.obj ^
    test_priority_branch_over_current_branch_after_set_boundary.lib ^
    test_priority_branch_over_current_branch_after_set_boundary.exp >nul 2>&1
echo Built test_priority_branch_over_current_branch_after_set_boundary.exe

ml64 /nologo /c test_default_operand_references.asm /Fo:test_default_operand_references.obj
if errorlevel 1 exit /b 1
link /nologo test_default_operand_references.obj /OUT:test_default_operand_references.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE ^
    /BASE:0x140000000 /EXPORT:fixture_entry /Brepro
if errorlevel 1 exit /b 1
del /q test_default_operand_references.obj test_default_operand_references.lib test_default_operand_references.exp >nul 2>&1
echo Built test_default_operand_references.exe
exit /b 0
