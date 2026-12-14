@echo off
rem Drag your Tsukihime game folder onto this file. See README.txt.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0make-god.ps1" "%~1"
echo.
pause
