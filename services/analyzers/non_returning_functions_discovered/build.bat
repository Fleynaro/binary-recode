@echo off
call "%~dp0..\..\..\build.bat" non_returning_functions_discovered %*
exit /b %errorlevel%
