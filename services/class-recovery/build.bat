@echo off
rem Runs the focused Program Semantic Model build and test workflow from the repository root.
setlocal
set "SCRIPT_DIR=%~dp0"
call "%SCRIPT_DIR%..\..\build.bat" class_recovery %*
exit /b %errorlevel%
