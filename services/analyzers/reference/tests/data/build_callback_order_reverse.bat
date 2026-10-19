@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build a deterministic CRT-free x64 PE for the reverse CTA callback-order regression.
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
cl /nologo /c reference_callback_order_reverse.cpp /Fo:reference_callback_order_reverse.obj /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 exit /b 1
link /nologo reference_callback_order_reverse.obj /OUT:test_reference_callback_order_reverse.exe /SUBSYSTEM:CONSOLE /ENTRY:reference_callback_order_reverse_entry_point /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /FIXED /Brepro
if errorlevel 1 exit /b 1
del /q reference_callback_order_reverse.obj test_reference_callback_order_reverse.lib test_reference_callback_order_reverse.exp >nul 2>&1
echo Built test_reference_callback_order_reverse.exe
exit /b 0
