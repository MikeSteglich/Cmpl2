@echo off
rem Startskript fuer cmpl unter Windows: setzt CMPLHOME

setlocal

set "CMPLHOME=%~dp0"
set "PATH=%CMPLHOME%;%PATH%"
set "PYTHONPATH=%CMPLHOME%pyCmpl\lib3;%PYTHONPATH%"

"%CMPLHOME%bin\cmpl.exe" %*

exit /b %ERRORLEVEL%
