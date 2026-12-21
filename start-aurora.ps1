param([switch]$Install)
$ErrorActionPreference = 'Stop'
$env:PATH="D:\AuroraOS\bin;D:\DockerDesktop\resources\bin;$env:PATH"
if (!(Get-NetTCPConnection -LocalPort 18735 -State Listen -ErrorAction SilentlyContinue)) {
    New-Item -ItemType Directory -Force "$PSScriptRoot\runtime" | Out-Null
    Start-Process D:\AuroraTools\env\Scripts\python.exe -ArgumentList "`"$PSScriptRoot\bridge\bridge.py`"" -WindowStyle Hidden -RedirectStandardOutput "$PSScriptRoot\runtime\bridge.log" -RedirectStandardError "$PSScriptRoot\runtime\bridge.err"
}
Push-Location D:\project_avrora
try {
    if (!(Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Where-Object MainWindowTitle -eq 'AuroraOS-5.2.1.200')) {
        sfdk emulator start AuroraOS-5.2.1.200
        if ($LASTEXITCODE) {throw 'Emulator start failed'}
    }
    if ($Install) {
        sfdk -c 'device=Aurora OS эмулятор 5.2.1.200' -c target=AuroraOS-5.2.1.200-x86_64 deploy --sdk --keepUserData Thermo-x86_64/RPMS/ru.tpu.Thermo-1.0.0-3.x86_64.rpm
        if ($LASTEXITCODE) {throw 'Deployment failed'}
    }
    sfdk emulator exec -- invoker --type=silica-qt5 --single-instance --no-wait /usr/bin/ru.tpu.Thermo
    if ($LASTEXITCODE) {
        sfdk emulator exec -- pidof ru.tpu.Thermo
        if ($LASTEXITCODE) {throw 'Launch failed'}
    }
} finally {Pop-Location}
