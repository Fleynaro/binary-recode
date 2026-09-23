@echo off
setlocal EnableExtensions DisableDelayedExpansion

rem Remove a matching backend/frontend agent worktree pair and its branches.

set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..") do set "BACKEND_SOURCE=%%~fI"
for %%I in ("%SCRIPT_DIR%..\..") do set "WORKSPACE_ROOT=%%~fI"

set "FRONTEND_SOURCE=%WORKSPACE_ROOT%\re-vscode"
set "WORKTREES_ROOT=%WORKSPACE_ROOT%\wt"

if not exist "%BACKEND_SOURCE%\.git" (
    echo ERROR: Backend Git repository was not found at "%BACKEND_SOURCE%".
    exit /b 1
)
if not exist "%FRONTEND_SOURCE%\.git" (
    echo ERROR: Frontend Git repository was not found at "%FRONTEND_SOURCE%".
    exit /b 1
)

set "WORKTREE_NAME=%~1"
if not defined WORKTREE_NAME (
    echo ERROR: A worktree name is required.
    echo Usage: %~nx0 worktree-name
    exit /b 2
)
if "%~2" neq "" (
    echo ERROR: Only one worktree name argument is supported.
    exit /b 2
)

set "BACKEND_BRANCH_NAME=re/%WORKTREE_NAME%"
set "FRONTEND_BRANCH_NAME=re-vscode/%WORKTREE_NAME%"
git -C "%BACKEND_SOURCE%" check-ref-format --branch "%BACKEND_BRANCH_NAME%" >nul 2>&1
if errorlevel 1 (
    echo ERROR: "%WORKTREE_NAME%" is not a valid worktree name.
    exit /b 2
)

set "GROUP_DIR=%WORKTREES_ROOT%\%WORKTREE_NAME%"
set "BACKEND_WORKTREE=%GROUP_DIR%\re"
set "FRONTEND_WORKTREE=%GROUP_DIR%\re-vscode"

echo Removing backend worktree at "%BACKEND_WORKTREE%"...
git -C "%BACKEND_SOURCE%" worktree remove --force "%BACKEND_WORKTREE%" >nul 2>&1
if errorlevel 1 if exist "%BACKEND_WORKTREE%" (
    echo WARNING: Backend worktree could not be removed by Git.
)

echo Removing frontend worktree at "%FRONTEND_WORKTREE%"...
git -C "%FRONTEND_SOURCE%" worktree remove --force "%FRONTEND_WORKTREE%" >nul 2>&1
if errorlevel 1 if exist "%FRONTEND_WORKTREE%" (
    echo WARNING: Frontend worktree could not be removed by Git.
)

echo Removing branch "%BACKEND_BRANCH_NAME%" from backend...
git -C "%BACKEND_SOURCE%" branch -D "%BACKEND_BRANCH_NAME%" >nul 2>&1
if errorlevel 1 echo WARNING: Backend branch was not removed or did not exist.

echo Removing branch "%FRONTEND_BRANCH_NAME%" from frontend...
git -C "%FRONTEND_SOURCE%" branch -D "%FRONTEND_BRANCH_NAME%" >nul 2>&1
if errorlevel 1 echo WARNING: Frontend branch was not removed or did not exist.

git -C "%BACKEND_SOURCE%" worktree prune
git -C "%FRONTEND_SOURCE%" worktree prune

if exist "%GROUP_DIR%" (
    echo Removing worktree group and its workspace file at "%GROUP_DIR%"...
    attrib -R "%GROUP_DIR%\*" /S /D >nul 2>&1
    rmdir /S /Q "%GROUP_DIR%"
)
if exist "%GROUP_DIR%" (
    echo ERROR: Worktree group directory could not be removed: "%GROUP_DIR%".
    exit /b 1
)

where code >nul 2>&1
if errorlevel 1 (
    echo WARNING: VS Code CLI was not found in PATH. The worktree was not removed from the current workspace.
) else (
    echo Removing worktree group from the current VS Code workspace...
    code --remove "%GROUP_DIR%"
    if errorlevel 1 echo WARNING: Could not remove the worktree group from the current VS Code workspace.
)

echo.
echo Agent worktree removed: %WORKTREE_NAME%
exit /b 0
