@echo off
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0monitor.ps1"
if errorlevel 1 pause
