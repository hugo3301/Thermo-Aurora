param([Parameter(Mandatory)][ValidatePattern('^COM[0-9]+$')][string]$Port,
      [string]$Tools = "$env:TEMP\unoAvr14")
$ErrorActionPreference = 'Stop'
$device = pnputil /enum-devices /connected /bus USB | Out-String
if ($device -notmatch "(?i)USB\\VID_1A86&PID_7523[^\r\n]*\r?\n[^\r\n]*\($Port\)") {
    throw "No supported Arduino USB port on $Port"
}
Set-Location $PSScriptRoot
$hex = "ds18b20.hex"
& "$Tools\avrdude\bin\avrdude.exe" "-C$Tools\avrdude\etc\avrdude.conf" -p atmega328p -c arduino -P $Port -b 115200 -D -U "flash:w:${hex}:i"
if ($LASTEXITCODE) { throw 'Flash or verification failed' }


