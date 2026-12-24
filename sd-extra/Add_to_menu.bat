@echo off
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0extra.ps1" -SoloMenu -Idioma en
echo.
pause
