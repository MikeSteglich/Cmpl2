@echo off
rem Terminal, in dem cmpl und pyCmpl dieser CMPL-Laufzeit sofort nutzbar sind (Linux und macOS: cmplShell).
rem Wird von Cmpl Studio mit "Terminal mit CMPL oeffnen" gestartet.

title CMPL
rem cmpl schreibt UTF-8
chcp 65001 >nul

for %%I in ("%~dp0..") do set "CMPLHOME=%%~fI\"
set "PATH=%CMPLHOME%;%PATH%"
set "PYTHONPATH=%CMPLHOME%pyCmpl\lib3;%PYTHONPATH%"
set "PROMPT=CMPL $P$G "

cd /d "%USERPROFILE%"
echo Terminal with CMPL
echo.
echo   cmpl model.cmpl      solves a model
echo   cmpl -help           shows all options
echo   python script.py     runs a script with pyCMPL (needs Python 3.8 or later)
echo.
cmd /k
