@echo off
rem Double-click: builds the tabliato Windows installer from scratch (see build-installer.ps1).
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-installer.ps1" -Clean %*
pause
