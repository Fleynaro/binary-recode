@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build an optimized CRT-free MSVC x64 Shared Return Calls fixture.
where cl >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" exit /b 1
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL exit /b 1
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 exit /b 1
)
cl /nologo /c test_shared_return_calls.cpp /Fo:test_shared_return_calls.obj /O2 /Oi- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 exit /b 1

rem MASM supplies code-section NOP bytes whose final instruction falls through directly into the unseeded target.
where ml64 >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" exit /b 1
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL exit /b 1
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 exit /b 1
)
ml64 /nologo /c shared_return_gap_prefix.asm /Fo:shared_return_gap_prefix.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_instruction_trigger.asm /Fo:shared_return_instruction_trigger.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_jmp_thunk.asm /Fo:shared_return_jmp_thunk.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_conditional.asm /Fo:shared_return_conditional.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_conditional_target.asm /Fo:shared_return_conditional_target.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_backward_body.asm /Fo:shared_return_backward_body.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_cache_history.asm /Fo:shared_return_cache_history.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_late_reference.asm /Fo:shared_return_late_reference.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_callback_batch.asm /Fo:shared_return_callback_batch.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_forward_body_overlap.asm /Fo:shared_return_forward_body_overlap.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_owned_forward_thunk_target.asm /Fo:shared_return_owned_forward_thunk_target.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_thunk_placeholder_repair.asm /Fo:shared_return_thunk_placeholder_repair.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_thunk_backward_body_repair.asm /Fo:shared_return_thunk_backward_body_repair.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_thunk_interleaved_body.asm /Fo:shared_return_thunk_interleaved_body.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_backward_owned_thunk.asm /Fo:shared_return_backward_owned_thunk.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_backward_separate_source_owned_thunk.asm /Fo:shared_return_backward_separate_source_owned_thunk.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c shared_return_embedded_tailjump_thunk.asm /Fo:shared_return_embedded_tailjump_thunk.obj
if errorlevel 1 exit /b 1

link /nologo test_shared_return_calls.obj shared_return_gap_prefix.obj shared_return_instruction_trigger.obj shared_return_jmp_thunk.obj shared_return_conditional.obj shared_return_conditional_target.obj shared_return_backward_body.obj shared_return_late_reference.obj /OUT:test_shared_return_calls.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_calls_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_conditional_gap_source /EXPORT:shared_return_conditional_gap_boundary /EXPORT:shared_return_gap_jump_source /EXPORT:shared_return_gap_jump_before_boundary /EXPORT:shared_return_gap_jump_boundary /EXPORT:shared_return_backward_body_owner /EXPORT:shared_return_instruction_trigger /EXPORT:shared_return_late_reference_source
if errorlevel 1 exit /b 1
link /nologo shared_return_cache_history.obj /OUT:test_shared_return_cache_history.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_cache_owner /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_cache_previous /EXPORT:shared_return_cache_owner /EXPORT:shared_return_cache_next /EXPORT:shared_return_cache_final_target /EXPORT:shared_return_cache_seed_target /EXPORT:shared_return_cache_conditional_source /EXPORT:shared_return_cache_seed_source /EXPORT:shared_return_cache_forward_source /EXPORT:shared_return_cache_later_source /EXPORT:shared_return_cache_terminal_target
if errorlevel 1 exit /b 1
link /nologo shared_return_callback_batch.obj /OUT:test_shared_return_callback_batch.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_callback_previous /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_callback_previous /EXPORT:shared_return_callback_first_boundary /EXPORT:shared_return_callback_first_jump /EXPORT:shared_return_callback_owner /EXPORT:shared_return_callback_owned_target /EXPORT:shared_return_callback_new_boundary /EXPORT:shared_return_callback_late_jump /EXPORT:shared_return_callback_instruction_trigger /EXPORT:shared_return_callback_next_boundary
if errorlevel 1 exit /b 1
link /nologo shared_return_forward_body_overlap.obj /OUT:test_shared_return_forward_body_overlap.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_forward_body_candidate /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_forward_body_candidate /EXPORT:shared_return_forward_body_owner /EXPORT:shared_return_forward_body_target
if errorlevel 1 exit /b 1
link /nologo shared_return_owned_forward_thunk_target.obj /OUT:test_shared_return_owned_forward_thunk_target.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_owned_forward_thunk_owner /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_owned_forward_thunk_owner /EXPORT:shared_return_owned_forward_thunk_wrapper /EXPORT:shared_return_owned_forward_thunk_target /EXPORT:shared_return_later_owner_thunk_wrapper /EXPORT:shared_return_later_owner_thunk_owner /EXPORT:shared_return_later_owner_thunk_target /EXPORT:shared_return_nested_thunk_owner /EXPORT:shared_return_nested_thunk_outer /EXPORT:shared_return_nested_thunk_target /EXPORT:shared_return_nested_thunk_inner
if errorlevel 1 exit /b 1
link /nologo shared_return_thunk_placeholder_repair.obj /OUT:test_shared_return_thunk_placeholder_repair.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_thunk_placeholder_wrapper /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_thunk_placeholder_wrapper
if errorlevel 1 exit /b 1
link /nologo shared_return_thunk_backward_body_repair.obj /OUT:test_shared_return_thunk_backward_body_repair.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_thunk_placeholder_backward_wrapper /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_thunk_placeholder_backward_wrapper
if errorlevel 1 exit /b 1
link /nologo shared_return_thunk_interleaved_body.obj /OUT:test_shared_return_thunk_interleaved_body.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_thunk_interleaved_wrapper /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_thunk_interleaved_wrapper /EXPORT:shared_return_thunk_interleaved_caller /EXPORT:shared_return_thunk_interleaved_successor
if errorlevel 1 exit /b 1
link /nologo shared_return_backward_owned_thunk.obj /OUT:test_shared_return_backward_owned_thunk.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_owned_thunk_owner /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_owned_thunk_destination /EXPORT:shared_return_owned_thunk_owner /EXPORT:shared_return_owned_thunk_boundary
if errorlevel 1 exit /b 1
link /nologo shared_return_backward_separate_source_owned_thunk.obj /OUT:test_shared_return_backward_separate_source_owned_thunk.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_separate_source_thunk_owner /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_separate_source_thunk_destination /EXPORT:shared_return_separate_source_thunk_source /EXPORT:shared_return_separate_source_thunk_caller /EXPORT:shared_return_separate_source_thunk_owner /EXPORT:shared_return_separate_source_thunk_boundary
if errorlevel 1 exit /b 1
link /nologo shared_return_embedded_tailjump_thunk.obj /OUT:test_shared_return_embedded_tailjump_thunk.exe /SUBSYSTEM:CONSOLE /ENTRY:shared_return_embedded_tail_thunk_owner /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /EXPORT:shared_return_embedded_tail_thunk_destination /EXPORT:shared_return_embedded_tail_thunk_metric /EXPORT:shared_return_embedded_tail_thunk_caller /EXPORT:shared_return_embedded_tail_thunk_owner /EXPORT:shared_return_embedded_tail_thunk_boundary
if errorlevel 1 exit /b 1
del /q test_shared_return_calls.obj shared_return_gap_prefix.obj shared_return_instruction_trigger.obj shared_return_jmp_thunk.obj shared_return_conditional.obj shared_return_conditional_target.obj shared_return_backward_body.obj shared_return_cache_history.obj shared_return_late_reference.obj shared_return_callback_batch.obj shared_return_forward_body_overlap.obj shared_return_thunk_placeholder_repair.obj shared_return_thunk_backward_body_repair.obj shared_return_backward_owned_thunk.obj shared_return_backward_separate_source_owned_thunk.obj shared_return_embedded_tailjump_thunk.obj test_shared_return_calls.lib test_shared_return_calls.exp shared_return_cache_history.lib shared_return_cache_history.exp test_shared_return_callback_batch.lib test_shared_return_callback_batch.exp test_shared_return_forward_body_overlap.lib test_shared_return_forward_body_overlap.exp test_shared_return_thunk_placeholder_repair.lib test_shared_return_thunk_placeholder_repair.exp test_shared_return_thunk_backward_body_repair.lib test_shared_return_thunk_backward_body_repair.exp test_shared_return_backward_owned_thunk.lib test_shared_return_backward_owned_thunk.exp test_shared_return_backward_separate_source_owned_thunk.lib test_shared_return_backward_separate_source_owned_thunk.exp test_shared_return_embedded_tailjump_thunk.lib test_shared_return_embedded_tailjump_thunk.exp >nul 2>&1
echo Built test_shared_return_calls.exe
echo Built test_shared_return_cache_history.exe
echo Built test_shared_return_callback_batch.exe
echo Built test_shared_return_forward_body_overlap.exe
echo Built test_shared_return_owned_forward_thunk_target.exe
echo Built test_shared_return_thunk_placeholder_repair.exe
echo Built test_shared_return_thunk_backward_body_repair.exe
echo Built test_shared_return_thunk_interleaved_body.exe
echo Built test_shared_return_backward_owned_thunk.exe
echo Built test_shared_return_backward_separate_source_owned_thunk.exe
echo Built test_shared_return_embedded_tailjump_thunk.exe
del /q shared_return_thunk_interleaved_body.obj test_shared_return_thunk_interleaved_body.lib test_shared_return_thunk_interleaved_body.exp shared_return_backward_separate_source_owned_thunk.obj test_shared_return_backward_separate_source_owned_thunk.lib test_shared_return_backward_separate_source_owned_thunk.exp shared_return_embedded_tailjump_thunk.obj test_shared_return_embedded_tailjump_thunk.lib test_shared_return_embedded_tailjump_thunk.exp >nul 2>&1
del /q shared_return_owned_forward_thunk_target.obj test_shared_return_owned_forward_thunk_target.lib test_shared_return_owned_forward_thunk_target.exp >nul 2>&1
exit /b 0
