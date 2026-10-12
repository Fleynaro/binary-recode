@echo off
rem Runs the focused Global DFG service build and test workflow from the repository root.
setlocal
set "SCRIPT_DIR=%~dp0"
call "%SCRIPT_DIR%..\..\..\build.bat" global_dfg %*
exit /b %errorlevel%
