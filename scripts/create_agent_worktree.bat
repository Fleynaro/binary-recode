@echo off
setlocal EnableExtensions DisableDelayedExpansion

rem Create matching backend and frontend worktrees with a shared workspace file.

set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..") do set "BACKEND_SOURCE=%%~fI"
for %%I in ("%SCRIPT_DIR%..\..") do set "WORKSPACE_ROOT=%%~fI"

set "FRONTEND_SOURCE=%WORKSPACE_ROOT%\re-vscode"
set "WORKTREES_ROOT=%WORKSPACE_ROOT%\wt"
set "TEMPLATE_PATH=%SCRIPT_DIR%templates\re.code-workspace"

if not exist "%BACKEND_SOURCE%\.git" (
    echo ERROR: Backend Git repository was not found at "%BACKEND_SOURCE%".
    exit /b 1
)
if not exist "%FRONTEND_SOURCE%\.git" (
    if exist "%FRONTEND_SOURCE%" (
        echo ERROR: The frontend path exists but is not a Git repository: "%FRONTEND_SOURCE%".
        exit /b 1
    )

    echo Frontend Git repository was not found at "%FRONTEND_SOURCE%".
    choice /C YN /N /M "Run scripts\setup_multi_workspace.bat to set it up now? [Y/N] "
    if errorlevel 2 (
        echo ERROR: Frontend setup was declined.
        exit /b 1
    )

    call "%SCRIPT_DIR%setup_multi_workspace.bat"
    if errorlevel 1 (
        echo ERROR: Frontend setup failed.
        exit /b 1
    )
    if not exist "%FRONTEND_SOURCE%\.git" (
        echo ERROR: Frontend Git repository is still unavailable at "%FRONTEND_SOURCE%".
        exit /b 1
    )
)
if not exist "%TEMPLATE_PATH%" (
    echo ERROR: Workspace template was not found at "%TEMPLATE_PATH%".
    exit /b 1
)

set "WORKTREE_NAME=%~1"
if defined WORKTREE_NAME goto validate_name

set /a WORKER_INDEX=1
:select_default_name
set "WORKTREE_NAME=worker-%WORKER_INDEX%"
set "GROUP_DIR=%WORKTREES_ROOT%\%WORKTREE_NAME%"
if exist "%GROUP_DIR%" (
    set /a WORKER_INDEX+=1
    goto select_default_name
)
goto validate_name

:validate_name
if "%~2" neq "" (
    echo ERROR: Only one worktree name argument is supported.
    exit /b 2
)

set "GROUP_DIR=%WORKTREES_ROOT%\%WORKTREE_NAME%"
if exist "%GROUP_DIR%" (
    echo ERROR: Worktree group already exists at "%GROUP_DIR%".
    echo Remediation: choose another name or remove the existing group after reviewing its work.
    exit /b 1
)

set "BACKEND_BRANCH_NAME=re/%WORKTREE_NAME%"
set "FRONTEND_BRANCH_NAME=re-vscode/%WORKTREE_NAME%"
git -C "%BACKEND_SOURCE%" check-ref-format --branch "%BACKEND_BRANCH_NAME%" >nul 2>&1
if errorlevel 1 (
    echo ERROR: "%WORKTREE_NAME%" is not valid for a Git worktree name.
    echo Remediation: use a name without spaces or Git ref characters such as ~ ^ : ? * [ or backslash.
    exit /b 2
)

git -C "%BACKEND_SOURCE%" show-ref --verify --quiet "refs/heads/%BACKEND_BRANCH_NAME%"
if not errorlevel 1 (
    echo ERROR: Backend branch "%BACKEND_BRANCH_NAME%" already exists.
    echo Remediation: choose another worktree name.
    exit /b 1
)
git -C "%FRONTEND_SOURCE%" check-ref-format --branch "%FRONTEND_BRANCH_NAME%" >nul 2>&1
if errorlevel 1 (
    echo ERROR: "%WORKTREE_NAME%" is not valid for a Git worktree name.
    exit /b 2
)
git -C "%FRONTEND_SOURCE%" show-ref --verify --quiet "refs/heads/%FRONTEND_BRANCH_NAME%"
if not errorlevel 1 (
    echo ERROR: Frontend branch "%FRONTEND_BRANCH_NAME%" already exists.
    echo Remediation: choose another worktree name.
    exit /b 1
)

set "BACKEND_WORKTREE=%GROUP_DIR%\re"
set "FRONTEND_WORKTREE=%GROUP_DIR%\re-vscode"
set "WORKSPACE_FILE=%GROUP_DIR%\%WORKTREE_NAME%.code-workspace"

mkdir "%GROUP_DIR%" >nul 2>&1
if errorlevel 1 (
    echo ERROR: Could not create worktree group directory "%GROUP_DIR%".
    exit /b 1
)

echo Creating backend worktree at "%BACKEND_WORKTREE%"...
git -C "%BACKEND_SOURCE%" worktree add -b "%BACKEND_BRANCH_NAME%" "%BACKEND_WORKTREE%"
if errorlevel 1 goto creation_failed

echo Creating frontend worktree at "%FRONTEND_WORKTREE%"...
git -C "%FRONTEND_SOURCE%" worktree add -b "%FRONTEND_BRANCH_NAME%" "%FRONTEND_WORKTREE%"
if errorlevel 1 goto creation_failed

rem Copy each checkout's root environment files after Git creates the clean worktrees.
call :copy_root_env_files "%BACKEND_SOURCE%" "%BACKEND_WORKTREE%"
if errorlevel 1 goto creation_failed
call :copy_root_env_files "%FRONTEND_SOURCE%" "%FRONTEND_WORKTREE%"
if errorlevel 1 goto creation_failed

copy /Y "%TEMPLATE_PATH%" "%WORKSPACE_FILE%" >nul
if errorlevel 1 goto creation_failed

where code >nul 2>&1
if errorlevel 1 (
    echo WARNING: VS Code CLI was not found in PATH. Worktree was created but not added to the current workspace.
) else (
    echo Adding worktree group to the current VS Code workspace...
    code --add "%GROUP_DIR%"
    if errorlevel 1 echo WARNING: Could not add the worktree group to the current VS Code workspace.
)

echo.
echo Agent worktree is ready: %WORKTREE_NAME%
echo Open "%WORKSPACE_FILE%" in VS Code.
echo Backend:  "%BACKEND_WORKTREE%"
echo Frontend: "%FRONTEND_WORKTREE%"
exit /b 0

:creation_failed
echo ERROR: Could not create the complete backend/frontend worktree pair.
echo Cleaning up the partial worktree and branch.
git -C "%FRONTEND_SOURCE%" worktree remove --force "%FRONTEND_WORKTREE%" >nul 2>&1
git -C "%FRONTEND_SOURCE%" branch -D "%FRONTEND_BRANCH_NAME%" >nul 2>&1
git -C "%BACKEND_SOURCE%" worktree remove --force "%BACKEND_WORKTREE%" >nul 2>&1
git -C "%BACKEND_SOURCE%" branch -D "%BACKEND_BRANCH_NAME%" >nul 2>&1
rmdir /S /Q "%GROUP_DIR%" >nul 2>&1
exit /b 1

:copy_root_env_files
rem Copy all root-level .env-prefixed files while leaving unrelated worktree files alone.
rem %~1 is the source checkout root and %~2 is its newly created worktree root.
for %%F in ("%~1\.env*") do if exist "%%~fF" (
    copy /Y "%%~fF" "%~2\%%~nxF" >nul
    if errorlevel 1 exit /b 1
)
exit /b 0
