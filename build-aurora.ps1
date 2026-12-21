param([ValidateSet("x86_64","aarch64")][string]$Arch="x86_64")
$ErrorActionPreference="Stop"
$env:PATH="D:\AuroraOS\bin;D:\DockerDesktop\resources\bin;$env:PATH"
$work="D:\project_avrora\Thermo-$Arch"
New-Item -ItemType Directory -Force "$work\rpm" | Out-Null
Get-ChildItem "$PSScriptRoot\app" -File | Copy-Item -Destination $work -Force
Copy-Item "$PSScriptRoot\app\rpm\*.spec" -Destination "$work\rpm" -Force
Copy-Item "$PSScriptRoot\app\icons" -Recurse -Destination $work -Force
Push-Location $work
try {
    sfdk -c "target=AuroraOS-5.2.1.200-$Arch" build -j 4
    if ($LASTEXITCODE) {throw "RPM build failed"}
    $rpm="RPMS/ru.tpu.Thermo-1.0.0-3.$Arch.rpm"
    sfdk engine exec -- rpmsign-external sign -k ../.auroraos-regular-keys/regular_key.pem -c ../.auroraos-regular-keys/regular_cert.pem $rpm
    if ($LASTEXITCODE) {throw "Signing failed"}
    sfdk engine exec -- rpm-validator -p regular --color never $rpm
    if ($LASTEXITCODE) {throw "Validation failed"}
} finally {Pop-Location}



