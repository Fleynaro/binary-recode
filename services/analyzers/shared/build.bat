@echo off
call "%~dp0..\..\build.bat" shared %*
exit /b %errorlevel%
