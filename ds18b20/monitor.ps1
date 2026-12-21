$ErrorActionPreference = 'Stop'

$Host.UI.RawUI.WindowTitle = 'Arduino Uno | DS18B20'
Write-Host '  Arduino Uno   /   DS18B20    |    Выход: Ctrl+C' -ForegroundColor Cyan
Write-Host '  Время      Показание       Температура'
while ($true) {
    $serial = $null
    try {
        $devices = @(Get-ChildItem 'HKLM:\SYSTEM\CurrentControlSet\Enum\USB\VID_1A86&PID_7523' | ForEach-Object {
            (Get-ItemProperty -LiteralPath ($_.PSPath + '\Device Parameters') -ErrorAction SilentlyContinue).PortName
        } | Where-Object { $_ -and $_ -in [IO.Ports.SerialPort]::GetPortNames() })
        if ($devices.Count -ne 1) { throw 'Подключите одну плату с CH340' }
        $serial = New-Object System.IO.Ports.SerialPort($devices[0],9600)
        $serial.ReadTimeout = 4500
        $serial.Open()
        Write-Host "  $($serial.PortName) подключён. Ожидаю данные..." -ForegroundColor Cyan
        
        while ($true) {
            $line = $serial.ReadLine().Trim()
            $color = 'Yellow'
            $text = switch -Regex ($line) {
                '^T1,DS18B20,(-?\d+\.\d+),OK$' {
                    $color = 'Green'
                    "$($Matches[1]) °C"
                }
                ',NO_SENSOR$' { 'Нет датчика. Проверьте D3 и питание.' }
                ',TIMEOUT$' { 'Нет ответа после измерения' }
                ',BAD_DATA$' { 'Ошибка данных или CRC' }
                ',RANGE$' { 'Вне диапазона DS18B20' }
                default { 'Проверьте прошивку DS18B20' }
            }
            $row = '  {0:HH:mm:ss}   {1}' -f (Get-Date),$text
            Write-Host $row -ForegroundColor $color
            Set-Content "$env:TEMP\uno-ds18b20-last.txt" $row -Encoding UTF8 -ErrorAction SilentlyContinue
        }
    } catch {
        Write-Host "  $($_.Exception.Message) Повтор через 3 с." -ForegroundColor Yellow
    } finally { if ($serial) { $serial.Dispose() } }
    Start-Sleep 3
}
