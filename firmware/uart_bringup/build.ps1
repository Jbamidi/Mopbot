$ErrorActionPreference = 'Stop'
$taskCompiler = Get-ChildItem 'C:/ST/STM32CubeIDE_*/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin/arm-none-eabi-gcc.exe' | Select-Object -First 1
if (-not $taskCompiler) { throw 'STM32 ARM GCC compiler not found.' }
$taskBin = $taskCompiler.DirectoryName
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force build | Out-Null
    & $taskCompiler.FullName '-mcpu=cortex-m0plus' '-mthumb' '-std=gnu11' '-Os' '-g3' '-Wall' '-Wextra' '-Werror' '-ffreestanding' '-fno-builtin' '-ffunction-sections' '-fdata-sections' '-fno-unwind-tables' '-fno-asynchronous-unwind-tables' '-nostdlib' '-Tstm32g071rb.ld' '-Wl,--gc-sections,-Map=build/mopbot_uart.map,--build-id=none' main.c '-lgcc' '-o' build/mopbot_uart.elf
    if ($LASTEXITCODE) { throw 'Compilation failed.' }
    & "$taskBin/arm-none-eabi-objcopy.exe" '-O' 'ihex' build/mopbot_uart.elf build/mopbot_uart.hex
    if ($LASTEXITCODE) { throw 'HEX generation failed.' }
    & "$taskBin/arm-none-eabi-objcopy.exe" '-O' 'binary' build/mopbot_uart.elf build/mopbot_uart.bin
    if ($LASTEXITCODE) { throw 'BIN generation failed.' }
    & "$taskBin/arm-none-eabi-objdump.exe" '-d' '-h' build/mopbot_uart.elf | Set-Content build/mopbot_uart.disassembly.txt
    & "$taskBin/arm-none-eabi-size.exe" build/mopbot_uart.elf
    & "$taskBin/arm-none-eabi-nm.exe" '-n' build/mopbot_uart.elf | Set-Content build/mopbot_uart.symbols.txt
    if ($LASTEXITCODE) { throw 'Symbol export failed.' }
    $taskPython=Join-Path $env:LOCALAPPDATA 'Programs/Python/Python313/python.exe'
    & $taskPython check_image.py
    if ($LASTEXITCODE) { throw 'UART image checks failed.' }
    Get-FileHash build/mopbot_uart.hex,build/mopbot_uart.bin -Algorithm SHA256 | Format-List
} finally { Pop-Location }
