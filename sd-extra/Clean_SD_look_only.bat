@echo off
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0limpiar.ps1" -Idioma en -Mirar
echo.
pause
