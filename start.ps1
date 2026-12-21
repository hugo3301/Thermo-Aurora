$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$env:PATH="D:\AuroraTools\Qt\5.15.2\mingw81_64\bin;D:\AuroraTools\Qt\Tools\mingw810_64\bin;$env:PATH"
$env:QT_QUICK_BACKEND="software"
if (!(Test-Path .\build\release\ru.tpu.Thermo.exe)) {
    & .\build.cmd
    if ($LASTEXITCODE) {throw 'Build failed'}
}
if (!(Get-NetTCPConnection -State Listen -LocalPort 18735 -ErrorAction SilentlyContinue)) {
    New-Item -ItemType Directory -Force "$PSScriptRoot\runtime" | Out-Null
    Start-Process D:\AuroraTools\env\Scripts\python.exe -ArgumentList "`"$PSScriptRoot\bridge\bridge.py`"" -WindowStyle Hidden -RedirectStandardOutput "$PSScriptRoot\runtime\bridge.log" -RedirectStandardError "$PSScriptRoot\runtime\bridge.err"
}
if (!(Get-Process ru.tpu.Thermo -ErrorAction SilentlyContinue)) {
    Start-Process "$PSScriptRoot\build\release\ru.tpu.Thermo.exe" -WindowStyle Normal
}
