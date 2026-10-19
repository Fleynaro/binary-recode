@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Keep this independent port on the repository's MSVC/Ninja/vcpkg build path.
call "%~dp0..\..\build.bat" analyzers_new %*
exit /b %ERRORLEVEL%
