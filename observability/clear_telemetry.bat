@echo off
setlocal EnableExtensions
pushd "%~dp0.." >nul
if errorlevel 1 (
    echo ERROR: Could not switch to the repository root.
    endlocal & exit /b 1
)

where.exe docker >nul 2>&1
if errorlevel 1 (
    echo ERROR: Docker CLI was not found. Install Docker Desktop and try again.
    set "EXIT_CODE=1"
    goto :done
)

echo This will stop the local ReCode observability stack and permanently delete
echo its Grafana, Loki log, and Tempo trace volumes.
echo.
set "CONFIRM="
set /p "CONFIRM=Type DELETE to continue: "
if /I not "%CONFIRM%"=="DELETE" goto :cancelled

REM Compose requires the admin-password setting to load its model even for `down`.
REM The checked-in example supplies a non-secret value because this command starts no containers.
docker compose --env-file observability\.env.example -f observability\compose.yaml down --volumes
if errorlevel 1 (
    echo ERROR: Docker Compose could not remove the observability volumes. See the error above.
    set "EXIT_CODE=1"
    goto :done
)

echo Local Grafana, Loki, and Tempo telemetry history has been cleared.
echo Run the repository-root observability.bat to start collecting telemetry again.
set "EXIT_CODE=0"
goto :done

:cancelled
echo Cancelled. No data was deleted.
set "EXIT_CODE=0"

:done
popd
endlocal & exit /b %EXIT_CODE%
