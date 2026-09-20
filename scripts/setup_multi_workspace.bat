@echo off
setlocal EnableExtensions DisableDelayedExpansion

rem Prepare a sibling frontend checkout and the shared backend/frontend workspace.
rem The paths are derived from this script, so the command works from any directory.

set "SCRIPT_DIR=%~dp0"
rem The workspace root is the parent of the backend repository, two levels above this script.
for %%I in ("%SCRIPT_DIR%..\..") do set "WORKSPACE_ROOT=%%~fI"

set "FRONTEND_DIR=%WORKSPACE_ROOT%\binary-recode-vscode"
set "TEMPLATE_PATH=%SCRIPT_DIR%templates\binary-recode.code-workspace"
set "WORKSPACE_PATH=%WORKSPACE_ROOT%\binary-recode.code-workspace"
set "FRONTEND_REPOSITORY=git@github.com:Fleynaro/binary-recode-vscode.git"

if not exist "%TEMPLATE_PATH%" (
    echo ERROR: Workspace template was not found at "%TEMPLATE_PATH%".
    exit /b 1
)

if exist "%FRONTEND_DIR%\*" (
    echo Frontend already exists at "%FRONTEND_DIR%". Skipping clone.
) else if exist "%FRONTEND_DIR%" (
    echo ERROR: The frontend path exists but is not a directory: "%FRONTEND_DIR%".
    exit /b 1
) else (
    where git >nul 2>&1
    if errorlevel 1 (
        echo ERROR: Git was not found in PATH. Install Git or add it to PATH before running this script.
        exit /b 1
    )

    echo Cloning frontend into "%FRONTEND_DIR%"...
    git clone "%FRONTEND_REPOSITORY%" "%FRONTEND_DIR%"
    if errorlevel 1 (
        echo ERROR: Frontend clone failed.
        exit /b 1
    )
)

if exist "%WORKSPACE_PATH%\*" (
    echo ERROR: The workspace path exists but is a directory: "%WORKSPACE_PATH%".
    exit /b 1
)

if not exist "%WORKSPACE_PATH%" (
    copy /Y "%TEMPLATE_PATH%" "%WORKSPACE_PATH%" >nul
    if errorlevel 1 (
        echo ERROR: Could not create "%WORKSPACE_PATH%" from the template.
        exit /b 1
    )
    echo Created workspace at "%WORKSPACE_PATH%".
) else (
    rem Text comparison keeps equivalent files with different final line endings idempotent.
    rem FC returns 0 for identical files, 1 for different files, and 2 for an error.
    fc "%TEMPLATE_PATH%" "%WORKSPACE_PATH%" >nul
    if not errorlevel 1 (
        echo Workspace already matches the template. Skipping replacement.
    ) else if errorlevel 2 (
        echo ERROR: Could not compare the workspace with its template.
        exit /b 1
    ) else (
        echo The workspace differs from the template.
        choice /C YN /N /M "Replace the existing workspace with the template? [Y/N] "
        if errorlevel 2 (
            echo Existing workspace kept.
        ) else (
            copy /Y "%TEMPLATE_PATH%" "%WORKSPACE_PATH%" >nul
            if errorlevel 1 (
                echo ERROR: Could not replace "%WORKSPACE_PATH%".
                exit /b 1
            )
            echo Replaced workspace from the updated template.
        )
    )
)

echo.
echo Multi-workspace is ready. Open "%WORKSPACE_PATH%" in VS Code.
echo You can work directly there with both the backend and frontend projects.
exit /b 0
