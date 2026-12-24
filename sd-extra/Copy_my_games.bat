@echo off
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0extra.ps1" -Idioma en
echo.
pause
