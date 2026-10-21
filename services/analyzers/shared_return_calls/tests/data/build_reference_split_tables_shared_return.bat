@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build the small PE used to compare Shared Return callback timing across separate pointer-table batches.
where cl >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo ERROR: MSVC cl.exe, ml64.exe, and vswhere.exe are unavailable.
        exit /b 1
    )
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL exit /b 1
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 exit /b 1
)
where ml64 >nul 2>&1
if errorlevel 1 (
    echo ERROR: ml64.exe is unavailable after initializing the x64 toolchain.
    exit /b 1
)

pushd "%~dp0"
cl /nologo /c reference_split_tables_shared_return.cpp /Fo:reference_split_tables_shared_return.obj /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 goto :failed
ml64 /nologo /c /Foreference_late_shared_return_asm.obj reference_late_shared_return.asm
if errorlevel 1 goto :failed
link /nologo reference_split_tables_shared_return.obj reference_late_shared_return_asm.obj /OUT:test_reference_split_tables_shared_return.exe /SUBSYSTEM:CONSOLE /ENTRY:reference_split_tables_shared_return_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /FIXED /Brepro /EXPORT:reference_late_shared_return_previous_boundary /EXPORT:reference_late_shared_return_known_target /EXPORT:reference_late_shared_return_next_boundary
if errorlevel 1 goto :failed

del /q reference_split_tables_shared_return.obj reference_late_shared_return_asm.obj test_reference_split_tables_shared_return.lib test_reference_split_tables_shared_return.exp >nul 2>&1
echo Built test_reference_split_tables_shared_return.exe
popd
exit /b 0

:failed
popd
exit /b 1
