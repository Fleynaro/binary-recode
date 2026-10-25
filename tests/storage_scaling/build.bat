@echo off
setlocal
call "%~dp0..\..\build.bat" storage_scaling %*
exit /b %errorlevel%
