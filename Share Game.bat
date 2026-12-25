@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Updater\Share.ps1" %* & exit /b
