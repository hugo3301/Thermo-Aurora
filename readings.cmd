@echo off
cd /d "%~dp0"
if not exist runtime\bridge.log (
  echo Start start-aurora.cmd first.
  pause
  exit /b 1
)
powershell.exe -NoProfile -Command "Get-Content -LiteralPath 'runtime\bridge.log' -Tail 10 -Wait"
