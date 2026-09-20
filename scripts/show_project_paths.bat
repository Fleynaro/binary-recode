@echo off
setlocal EnableExtensions DisableDelayedExpansion

rem Print the absolute checkout paths from the workspace location beside this repository.

set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..\..") do set "WORKSPACE_ROOT=%%~fI"

set "WORKSPACE_FILE=%WORKSPACE_ROOT%\binary-recode.code-workspace"

if not exist "%WORKSPACE_FILE%" goto :workspace_not_found

set "BACKEND_DIR=%WORKSPACE_ROOT%\binary-recode"
set "FRONTEND_DIR=%WORKSPACE_ROOT%\binary-recode-vscode"

echo Backend: %BACKEND_DIR%
echo Frontend: %FRONTEND_DIR%

exit /b 0

:workspace_not_found
echo ERROR: The shared workspace was not found at "%WORKSPACE_FILE%".
echo Remediation: run "scripts\setup_multi_workspace.bat" first (from backend).
exit /b 1
