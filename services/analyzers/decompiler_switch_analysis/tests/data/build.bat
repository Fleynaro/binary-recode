@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"

rem Build a deterministic CRT-free MSVC x64 PE for Decompiler Switch Analysis.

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

cl /nologo /c test_decompiler_switch_analysis.cpp /Fo:test_decompiler_switch_analysis.obj ^
    /O2 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- /W4 /WX /Brepro
if errorlevel 1 exit /b 1
link /nologo test_decompiler_switch_analysis.obj /OUT:test_decompiler_switch_analysis.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF ^
    /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1
del /q test_decompiler_switch_analysis.obj test_decompiler_switch_analysis.lib test_decompiler_switch_analysis.exp >nul 2>&1

ml64 /nologo /c test_switch_map_fixture.asm /Fo:test_switch_map_fixture.obj
if errorlevel 1 exit /b 1
link /nologo test_switch_map_fixture.obj /OUT:test_switch_map_fixture.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /EXPORT:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF ^
    /INCREMENTAL:NO /DEBUG:NONE /BASE:0x140000000 /Brepro
if errorlevel 1 exit /b 1
del /q test_switch_map_fixture.obj test_switch_map_fixture.lib test_switch_map_fixture.exp >nul 2>&1
py rebase_switch_fixture.py test_switch_map_fixture.exe
if errorlevel 1 exit /b 1

ml64 /nologo /c test_switch_call_gap.asm /Fo:test_switch_call_gap.obj
if errorlevel 1 exit /b 1
link /nologo test_switch_call_gap.obj /OUT:test_switch_call_gap.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:switch_call_gap_entry /EXPORT:switch_call_gap_entry /NODEFAULTLIB ^
    /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /BASE:0x140000000 /Brepro
if errorlevel 1 exit /b 1
del /q test_switch_call_gap.obj test_switch_call_gap.lib test_switch_call_gap.exp >nul 2>&1

py generate_switch_call_gap_127.py test_switch_call_gap_127.asm
if errorlevel 1 exit /b 1
ml64 /nologo /c test_switch_call_gap_127.asm /Fo:test_switch_call_gap_127.obj
if errorlevel 1 exit /b 1
link /nologo test_switch_call_gap_127.obj /OUT:test_switch_call_gap_127.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:switch_call_gap_127_entry /EXPORT:switch_call_gap_127_entry /NODEFAULTLIB ^
    /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /BASE:0x140000000 /Brepro
if errorlevel 1 exit /b 1
del /q test_switch_call_gap_127.asm test_switch_call_gap_127.obj ^
    test_switch_call_gap_127.lib test_switch_call_gap_127.exp >nul 2>&1

del /q test_switch_call_gap_127.generated.asm test_switch_call_gap_127.generated.obj >nul 2>&1
echo Built test_decompiler_switch_analysis.exe
echo Built test_switch_map_fixture.exe at RVA 0x14069A0B0
echo Built test_switch_call_gap.exe
echo Built test_switch_call_gap_127.exe
exit /b 0
