$ErrorActionPreference = 'Stop'
$taskCompiler = Get-ChildItem 'C:/ST/STM32CubeIDE_*/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin/arm-none-eabi-gcc.exe' | Select-Object -First 1
if (-not $taskCompiler) { throw 'STM32 ARM GCC compiler not found.' }
$taskBin = $taskCompiler.DirectoryName
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force build | Out-Null
    & $taskCompiler.FullName '-mcpu=cortex-m0plus' '-mthumb' '-std=gnu11' '-Os' '-g3' '-Wall' '-Wextra' '-Werror' '-ffreestanding' '-fno-builtin' '-ffunction-sections' '-fdata-sections' '-fno-unwind-tables' '-fno-asynchronous-unwind-tables' '-nostdlib' '-Tstm32g071rb.ld' '-Wl,--gc-sections,-Map=build/mopbot_right_motor_burst.map,--build-id=none' main.c '-o' build/mopbot_right_motor_burst.elf
    if ($LASTEXITCODE) { throw 'Compilation failed.' }
    & "$taskBin/arm-none-eabi-objcopy.exe" '-O' 'ihex' build/mopbot_right_motor_burst.elf build/mopbot_right_motor_burst.hex
    if ($LASTEXITCODE) { throw 'HEX generation failed.' }
    & "$taskBin/arm-none-eabi-objcopy.exe" '-O' 'binary' build/mopbot_right_motor_burst.elf build/mopbot_right_motor_burst.bin
    if ($LASTEXITCODE) { throw 'BIN generation failed.' }
    & "$taskBin/arm-none-eabi-objdump.exe" '-d' '-h' build/mopbot_right_motor_burst.elf | Set-Content build/mopbot_right_motor_burst.disassembly.txt
    & "$taskBin/arm-none-eabi-size.exe" build/mopbot_right_motor_burst.elf
    Get-FileHash build/mopbot_right_motor_burst.hex,build/mopbot_right_motor_burst.bin -Algorithm SHA256 | Format-List
} finally { Pop-Location }
