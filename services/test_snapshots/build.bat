@echo off
setlocal
call "%~dp0..\..\build.bat" test_snapshots %*
exit /b %errorlevel%
