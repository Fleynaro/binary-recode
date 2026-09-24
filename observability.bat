@echo off
setlocal
pushd "%~dp0" >nul
if errorlevel 1 exit /b 1

where.exe node >nul 2>&1
if errorlevel 1 (
    echo ERROR: Node.js is required to prepare the local Grafana credential.
    set "EXIT_CODE=1"
    goto failed
)

where.exe docker >nul 2>&1
if errorlevel 1 (
    echo ERROR: Docker Desktop with Docker Compose is required.
    set "EXIT_CODE=1"
    goto failed
)

node observability\prepare_local_env.mjs
if errorlevel 1 goto failed

if not defined GRAFANA_PORT (
    set "GRAFANA_PORT=3001"
    for /f "usebackq tokens=1,* delims==" %%A in (".env") do if /I "%%A"=="GRAFANA_PORT" set "GRAFANA_PORT=%%B"
)

docker compose --env-file .env -f observability\compose.yaml up -d --wait
if errorlevel 1 goto failed

docker compose --env-file .env -f observability\compose.yaml --profile mcp-bootstrap run --rm grafana-mcp-bootstrap
if errorlevel 1 goto failed

echo ReCode observability is ready at http://127.0.0.1:%GRAFANA_PORT%.
echo Grafana UI login: username admin; password is GRAFANA_ADMIN_PASSWORD in the repository-root .env file.
echo Kilo's read-only Grafana MCP is registered in .kilo\kilo.jsonc.
popd
endlocal & exit /b 0

:failed
if not defined EXIT_CODE set "EXIT_CODE=%ERRORLEVEL%"
if "%EXIT_CODE%"=="0" set "EXIT_CODE=1"
echo Observability startup failed. Inspect Docker Compose service logs for details.
popd
endlocal & exit /b %EXIT_CODE%
