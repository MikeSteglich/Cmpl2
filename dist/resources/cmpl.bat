@echo off
rem Startskript fuer cmpl unter Windows: setzt CMPLHOME

setlocal

set "CMPLHOME=%~dp0"

"%CMPLHOME%bin\cmpl.exe" %*

exit /b %ERRORLEVEL%
