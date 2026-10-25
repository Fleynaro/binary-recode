@echo off
setlocal EnableExtensions EnableDelayedExpansion
pushd "%~dp0"

rem Build a tiny CRT-free PE whose entry LEA points at otherwise unowned valid code.
where link >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo ERROR: MSVC link.exe, ml64.exe, and vswhere.exe are unavailable.
        popd
        exit /b 1
    )
    for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
    if not defined VSINSTALL (
        echo ERROR: An MSVC x64 toolchain was not found.
        popd
        exit /b 1
    )
    call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
    if errorlevel 1 (
        popd
        exit /b 1
    )
)
where ml64 >nul 2>&1
if errorlevel 1 (
    echo ERROR: ml64.exe is unavailable after initializing the x64 toolchain.
    popd
    exit /b 1
)

ml64 /nologo /c /Foreference_found_code_bookmark.obj reference_found_code_bookmark.asm
if errorlevel 1 (
    popd
    exit /b 1
)
link /nologo reference_found_code_bookmark.obj /OUT:test_reference_found_code_bookmark.exe /SUBSYSTEM:CONSOLE /ENTRY:reference_found_code_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /BASE:0x140000000 /DYNAMICBASE /FIXED:NO /Brepro /EXPORT:reference_found_code_entry
if errorlevel 1 (
    popd
    exit /b 1
)

del /q reference_found_code_bookmark.obj test_reference_found_code_bookmark.lib test_reference_found_code_bookmark.exp >nul 2>&1
echo Built test_reference_found_code_bookmark.exe
popd
exit /b 0
