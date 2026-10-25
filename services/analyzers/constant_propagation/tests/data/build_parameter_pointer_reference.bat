@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Keep ProgramFiles(x86) expansion outside the parenthesized error block; cmd.exe parses its closing parenthesis as syntax there.
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"

where ml64 >nul 2>&1
if errorlevel 1 (
    if not exist "!VSWHERE!" (
        echo ERROR: MASM ml64.exe is not available and vswhere.exe was not found.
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

ml64 /nologo /c test_parameter_pointer_reference.asm /Fo:test_parameter_pointer_reference.obj
if errorlevel 1 exit /b 1
link /nologo test_parameter_pointer_reference.obj /OUT:test_parameter_pointer_reference.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /EXPORT:fixture_entry /EXPORT:parameter_reference_text ^
    /EXPORT:parameter_reference_text_interior_add ^
    /EXPORT:parameter_reference_partial_text /EXPORT:parameter_reference_partial_write ^
    /EXPORT:parameter_reference_call_partial_text /EXPORT:parameter_reference_call_partial_write ^
    /EXPORT:parameter_reference_branch_partial_text /EXPORT:parameter_reference_branch_partial_decoy ^
    /EXPORT:parameter_reference_branch_text_add /EXPORT:parameter_reference_branch_decoy_add ^
    /EXPORT:parameter_reference_branch_partial_write ^
    /EXPORT:parameter_reference_branch_no_call_text /EXPORT:parameter_reference_branch_no_call_decoy ^
    /EXPORT:parameter_reference_branch_no_call_text_add /EXPORT:parameter_reference_branch_no_call_decoy_add ^
    /EXPORT:parameter_reference_branch_no_call_write ^
    /EXPORT:parameter_reference_aligned_reference_text /EXPORT:parameter_reference_aligned_reference_lea ^
    /EXPORT:parameter_reference_branch_lea /EXPORT:parameter_reference_lea_overwrite_text ^
    /EXPORT:parameter_reference_lea_overwrite_decoy /EXPORT:parameter_reference_many_branch_entry ^
    /EXPORT:parameter_reference_many_branch_target_00 /EXPORT:parameter_reference_many_branch_target_01 ^
    /EXPORT:parameter_reference_many_branch_target_02 /EXPORT:parameter_reference_many_branch_target_03 ^
    /EXPORT:parameter_reference_many_branch_target_04 /EXPORT:parameter_reference_many_branch_target_05 ^
    /EXPORT:parameter_reference_many_branch_target_06 /EXPORT:parameter_reference_many_branch_target_07 ^
    /EXPORT:parameter_reference_many_branch_target_08 /EXPORT:parameter_reference_many_branch_target_09 ^
    /EXPORT:parameter_reference_many_branch_target_10 /EXPORT:parameter_reference_many_branch_target_11 ^
    /EXPORT:parameter_reference_many_branch_target_12 /EXPORT:parameter_reference_many_branch_target_13 ^
    /EXPORT:parameter_reference_many_branch_target_14 /EXPORT:parameter_reference_many_branch_target_15 ^
    /EXPORT:parameter_reference_many_branch_target_16 /EXPORT:parameter_reference_many_branch_target_17 ^
    /EXPORT:parameter_reference_many_branch_target_18 /EXPORT:parameter_reference_many_branch_target_19 ^
    /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /BASE:0x140000000 /Brepro
if errorlevel 1 exit /b 1
del /q test_parameter_pointer_reference.obj test_parameter_pointer_reference.lib ^
    test_parameter_pointer_reference.exp >nul 2>&1
echo Built test_parameter_pointer_reference.exe
exit /b 0
