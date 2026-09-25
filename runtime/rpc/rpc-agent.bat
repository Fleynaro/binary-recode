@echo off
setlocal
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0rpc-agent.ps1" %*
exit /b %errorlevel%
