# Release the USB port for uploading firmware.
$path = Join-Path $PSScriptRoot 'bridge.py'
Get-CimInstance Win32_Process -Filter "Name='python.exe'" | Where-Object {
    $_.CommandLine -and $_.CommandLine.TrimEnd('"').EndsWith($path,[StringComparison]::OrdinalIgnoreCase)
} | ForEach-Object {Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue}

