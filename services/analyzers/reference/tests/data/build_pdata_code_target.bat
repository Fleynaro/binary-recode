@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build the CRT-free x64 PE used to isolate .pdata-backed Reference code discovery.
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
cl /nologo /c reference_pdata_code_target.cpp /Fo:reference_pdata_code_target.obj /Od /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 exit /b 1
link /nologo reference_pdata_code_target.obj /OUT:test_reference_pdata_code_target.exe /SUBSYSTEM:CONSOLE /ENTRY:reference_pdata_entry_point /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /FIXED /Brepro
if errorlevel 1 exit /b 1
del /q reference_pdata_code_target.obj test_reference_pdata_code_target.lib test_reference_pdata_code_target.exp >nul 2>&1
echo Built test_reference_pdata_code_target.exe
exit /b 0
