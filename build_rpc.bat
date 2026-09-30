@echo off
rem Build the RPC targets and forward every additional build option.
call "%~dp0build.bat" rpc %*
exit /b %errorlevel%
