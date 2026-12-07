$ErrorActionPreference = 'Stop'
$taskCompiler = Get-ChildItem 'C:/ST/STM32CubeIDE_*/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin/arm-none-eabi-gcc.exe' | Select-Object -First 1
if (-not $taskCompiler) { throw 'STM32 ARM GCC compiler not found.' }
$taskBin = $taskCompiler.DirectoryName
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force build | Out-Null
    & $taskCompiler.FullName '-mcpu=cortex-m0plus' '-mthumb' '-std=gnu11' '-Os' '-g3' '-Wall' '-Wextra' '-Werror' '-ffreestanding' '-fno-builtin' '-ffunction-sections' '-fdata-sections' '-fno-unwind-tables' '-fno-asynchronous-unwind-tables' '-nostdlib' '-Tstm32g071rb.ld' '-Wl,--gc-sections,-Map=build/mopbot_bmi270_motion.map,--build-id=none' main.c '-o' build/mopbot_bmi270_motion.elf
    if ($LASTEXITCODE) { throw 'Compilation failed.' }
    & "$taskBin/arm-none-eabi-objcopy.exe" '-O' 'ihex' build/mopbot_bmi270_motion.elf build/mopbot_bmi270_motion.hex
    if ($LASTEXITCODE) { throw 'HEX generation failed.' }
    & "$taskBin/arm-none-eabi-objcopy.exe" '-O' 'binary' build/mopbot_bmi270_motion.elf build/mopbot_bmi270_motion.bin
    if ($LASTEXITCODE) { throw 'BIN generation failed.' }
    & "$taskBin/arm-none-eabi-objdump.exe" '-d' '-h' build/mopbot_bmi270_motion.elf | Set-Content build/mopbot_bmi270_motion.disassembly.txt
    if ($LASTEXITCODE) { throw 'Disassembly failed.' }
    & "$taskBin/arm-none-eabi-nm.exe" '-n' build/mopbot_bmi270_motion.elf | Set-Content build/mopbot_bmi270_motion.symbols.txt
    if ($LASTEXITCODE) { throw 'Symbol export failed.' }
    & "$taskBin/arm-none-eabi-size.exe" build/mopbot_bmi270_motion.elf
    if ($LASTEXITCODE) { throw 'Size check failed.' }
    $taskPython = Join-Path $env:LOCALAPPDATA 'Programs/Python/Python313/python.exe'
    if (-not (Test-Path $taskPython)) { throw 'Python313 executable not found for image tests.' }
    & $taskPython check_image.py
    if ($LASTEXITCODE) { throw 'Image/control-flow checks failed; do not flash.' }
    Get-FileHash build/mopbot_bmi270_motion.hex,build/mopbot_bmi270_motion.bin -Algorithm SHA256 | Format-List
} finally { Pop-Location }
