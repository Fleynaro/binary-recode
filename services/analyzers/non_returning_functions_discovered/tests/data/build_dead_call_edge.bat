@echo off
rem Builds the fixture for flow-repair traversal through ordinary calls in dead post-no-return code.
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
where ml64 >nul 2>&1
if errorlevel 1 (
  set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
  for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
  if not defined VSINSTALL exit /b 1
  call "!VSINSTALL!\Common7\Tools\VsDevCmd.bat" -arch=x64
  if errorlevel 1 exit /b 1
)
ml64 /nologo /c test_non_returning_dead_call_edge.asm /Fo:test_non_returning_dead_call_edge.obj
if errorlevel 1 exit /b 1
link /nologo test_non_returning_dead_call_edge.obj /OUT:test_non_returning_dead_call_edge.exe /SUBSYSTEM:CONSOLE /ENTRY:fixture_entry /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /INCREMENTAL:NO /DEBUG:NONE /Brepro /MAP:test_non_returning_dead_call_edge.map /EXPORT:fixture_entry
if errorlevel 1 exit /b 1
del /q test_non_returning_dead_call_edge.obj test_non_returning_dead_call_edge.lib test_non_returning_dead_call_edge.exp >nul 2>&1
echo Built test_non_returning_dead_call_edge.exe
