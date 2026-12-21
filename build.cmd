@echo off
setlocal
set "PATH=D:\AuroraTools\Qt\5.15.2\mingw81_64\bin;D:\AuroraTools\Qt\Tools\mingw810_64\bin;%PATH%"
cd /d "%~dp0"
if not exist build mkdir build
cd /d "%~dp0build"
qmake ..\app\ru.tpu.Thermo.pro CONFIG+=release || exit /b 1
mingw32-make -j4

