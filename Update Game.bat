@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Updater\Update.ps1" %* & exit /b
