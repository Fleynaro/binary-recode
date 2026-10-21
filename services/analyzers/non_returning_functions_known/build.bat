@echo off
call "%~dp0..\..\..\build.bat" non_returning_functions_known %*
exit /b %errorlevel%
