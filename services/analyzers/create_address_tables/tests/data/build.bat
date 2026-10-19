@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build a deterministic CRT-free MSVC x64 PE for Create Address Tables.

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

cl /nologo /c test_create_address_tables.cpp /Fo:test_create_address_tables.obj ^
    /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- ^
    /W4 /WX /Brepro
if errorlevel 1 exit /b 1

link /nologo test_create_address_tables.obj /OUT:test_create_address_tables.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF ^
    /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1

cl /nologo /c test_create_address_tables_offcut.cpp /Fo:test_create_address_tables_offcut.obj ^
    /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- ^
    /W4 /WX /Brepro
if errorlevel 1 exit /b 1

link /nologo test_create_address_tables_offcut.obj /OUT:test_create_address_tables_offcut.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:offcut_fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF ^
    /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1

cl /nologo /c test_create_address_tables_reference_boundary.cpp /Fo:test_create_address_tables_reference_boundary.obj ^
    /O1 /Ob0 /Oi- /Oy- /GS- /GR- /EHs-c- /GL- /Gy- /Gw- /Zc:inline- ^
    /W4 /WX /Brepro
if errorlevel 1 exit /b 1

link /nologo test_create_address_tables_reference_boundary.obj /OUT:test_create_address_tables_reference_boundary.exe ^
    /SUBSYSTEM:CONSOLE /ENTRY:reference_boundary_fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF ^
    /INCREMENTAL:NO /DEBUG:NONE /Brepro
if errorlevel 1 exit /b 1

del /q test_create_address_tables.obj test_create_address_tables_offcut.obj ^
    test_create_address_tables_reference_boundary.obj test_create_address_tables.lib ^
    test_create_address_tables_offcut.lib test_create_address_tables_reference_boundary.lib ^
    test_create_address_tables.exp test_create_address_tables_offcut.exp ^
    test_create_address_tables_reference_boundary.exp >nul 2>&1
echo Built all Create Address Tables fixture executables
exit /b 0
