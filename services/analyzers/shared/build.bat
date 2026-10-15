@echo off
call "%~dp0..\..\..\build.bat" shared_function_body %*
exit /b %errorlevel%
