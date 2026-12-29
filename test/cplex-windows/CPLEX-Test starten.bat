@echo off
cd /d "%~dp0"
if not exist "test.ps1" goto zip
if not exist "cmpl\bin\cmpl.exe" goto zip
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0test.ps1"
echo.
pause
exit /b
:zip
echo Bitte zuerst das ZIP entpacken: Rechtsklick auf die Datei, "Alle extrahieren".
pause
