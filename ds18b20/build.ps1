param([string]$Tools = "$env:TEMP\unoAvr14")
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$bin = "$Tools\avr\bin"
$core = "$Tools\avr-1.8.6\cores\arduino"
$flags = @('-Os','-mmcu=atmega328p','-DF_CPU=16000000UL','-DARDUINO_AVR_UNO','-ffunction-sections','-fdata-sections',"-I$core","-I$Tools\avr-1.8.6\variants\standard")
$soft = "$Tools\avr-1.8.6\libraries\SoftwareSerial\src"
$flags += @("-I$soft","-I$Tools\OneWire-2.3.8","-DARDUINO=10819")
$objects = foreach ($file in 'wiring.c','wiring_analog.c','wiring_digital.c','hooks.c','main.cpp','HardwareSerial.cpp','HardwareSerial0.cpp','Print.cpp','Stream.cpp','WString.cpp','abi.cpp','OneWire.cpp','SoftwareSerial.cpp','ds18b20.ino') {
    $source = if ($file -eq "ds18b20.ino") { $file } elseif ($file -eq "OneWire.cpp") { "$Tools\OneWire-2.3.8\$file" } elseif ($file -eq "SoftwareSerial.cpp") { "$soft\$file" } else { "$core\$file" }
    $obj = "$Tools\$file.o"
    if ($file.EndsWith('.c')) {
        & "$bin\avr-gcc" @flags -c $source -o $obj
    } else {
        & "$bin\avr-g++" @flags -std=gnu++11 -fno-exceptions -x c++ -c $source -o $obj
    }
    if ($LASTEXITCODE) { throw $file }
    $obj
}
& "$bin\avr-g++" -mmcu=atmega328p '-Wl,--gc-sections' @objects -lm -o "$Tools\ds18b20.elf"
if ($LASTEXITCODE) { throw 'Link failed' }
& "$bin\avr-objcopy" -O ihex -R .eeprom "$Tools\ds18b20.elf" ds18b20.hex
if ($LASTEXITCODE) { throw "HEX export failed" }
