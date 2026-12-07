@echo off
setlocal

set "ELF=C:\Users\UAP 1150\AppData\Local\Temp\arduino_build_159391\esp32VIT.ino.elf"
set "ADDR2LINE=C:\Users\UAP 1150\AppData\Local\Arduino15\packages\esp32\tools\esp-x32\2601\bin\xtensa-esp32-elf-addr2line"

if "%~1"=="" (
    echo Usage: decode-esp32.bat address1 address2 ...
    exit /b 1
)

"%ADDR2LINE%" -pfiaC -e "%ELF%" %*

pause