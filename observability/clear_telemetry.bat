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
echo its Loki log and Tempo trace volumes.
echo Grafana data and its Viewer service-account token will be preserved.
echo.
set "CONFIRM="
set /p "CONFIRM=Type DELETE to continue: "
if /I not "%CONFIRM%"=="DELETE" goto :cancelled

REM Compose requires the admin-password setting to load its model even for `down`.
REM The checked-in example supplies a non-secret value because this command starts no containers.
docker compose --env-file observability\.env.example -f observability\compose.yaml down
if errorlevel 1 (
    echo ERROR: Docker Compose could not stop the observability stack. See the error above.
    set "EXIT_CODE=1"
    goto :done
)

REM These names come from the pinned Compose project name; Grafana state is intentionally retained.
call :remove_volume recode-observability_loki-data
if errorlevel 1 goto :volume_removal_failed
call :remove_volume recode-observability_tempo-data
if errorlevel 1 goto :volume_removal_failed

echo Local Loki log and Tempo trace history has been cleared.
echo Grafana data and its Viewer service-account token were preserved.
echo Run the repository-root observability.bat to start collecting telemetry again.
set "EXIT_CODE=0"
goto :done

:cancelled
echo Cancelled. No data was deleted.
set "EXIT_CODE=0"

:done
popd
endlocal & exit /b %EXIT_CODE%

:volume_removal_failed
echo ERROR: Docker could not remove a Loki or Tempo data volume. See the error above.
set "EXIT_CODE=1"
goto :done

:remove_volume
REM Skip volumes already absent so repeated resets remain safe and idempotent.
docker volume inspect "%~1" >nul 2>&1
if errorlevel 1 (
    docker volume ls >nul 2>&1
    if errorlevel 1 exit /b 1
    exit /b 0
)
docker volume rm "%~1" >nul
if errorlevel 1 exit /b 1
exit /b 0
