@echo off
setlocal EnableExtensions DisableDelayedExpansion

rem Run any PyGhidra script with the validated user environment and preserve its complete argument list.

if "%GHIDRA_INSTALL_DIR%"=="" (
    echo ERROR: GHIDRA_INSTALL_DIR is not set.
    exit /b 1
)

if not exist "%GHIDRA_INSTALL_DIR%\Ghidra\application.properties" (
    echo ERROR: Ghidra installation was not found at "%GHIDRA_INSTALL_DIR%".
    exit /b 1
)

set "GHIDRA_PYTHON="
for /d %%D in ("%APPDATA%\ghidra\ghidra_*") do (
    if exist "%%~fD\venv\Scripts\python.exe" if exist "%%~fD\venv\Lib\site-packages\pyghidra\__init__.py" (
        set "GHIDRA_PYTHON=%%~fD\venv\Scripts\python.exe"
    )
)

if not defined GHIDRA_PYTHON (
    echo ERROR: A PyGhidra virtual environment was not found under "%APPDATA%\ghidra".
    echo Remediation: run "%GHIDRA_INSTALL_DIR%\support\pyghidraRun.bat" once and install PyGhidra into its venv.
    exit /b 1
)

if "%~1"=="" (
    echo Usage: %~nx0 ^<script.py^> [script arguments...]
    exit /b 2
)

set "SCRIPT_PATH=%~1"
if not exist "%SCRIPT_PATH%" set "SCRIPT_PATH=%~dp0%~1"
if not exist "%SCRIPT_PATH%" (
    echo ERROR: Python script was not found: "%~1".
    exit /b 2
)

shift
rem SHIFT exposes only nine positional slots; accumulate each original argument so long CLI invocations are not cut off.
set "SCRIPT_ARGUMENTS="
:forward_script_arguments
if "%~1"=="" goto launch_script
set "SCRIPT_ARGUMENTS=%SCRIPT_ARGUMENTS% %1"
shift
goto forward_script_arguments

:launch_script
"%GHIDRA_PYTHON%" "%SCRIPT_PATH%"%SCRIPT_ARGUMENTS%
exit /b %ERRORLEVEL%
