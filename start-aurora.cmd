@echo off
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0start-aurora.ps1"
if errorlevel 1 pause
