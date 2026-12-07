$ErrorActionPreference = 'Stop'
$compiler = Get-ChildItem 'C:/ST/STM32CubeIDE_*/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin/arm-none-eabi-gcc.exe' | Select-Object -First 1
if (-not $compiler) { throw 'CubeIDE ARM GCC not found.' }
$t = $compiler.DirectoryName
function Invoke-Tool([string]$exe, [string[]]$toolArgs) {
    & $exe @toolArgs
    if ($LASTEXITCODE) { throw "Failed: $exe" }
}
Push-Location $PSScriptRoot
try {
    if (Test-Path build) { Remove-Item build/* -Include *.hex, *.elf, *.bin, *.o, symbols.txt }
    New-Item -ItemType Directory -Force build | Out-Null
    $f = @('-mcpu=cortex-m0plus','-mthumb','-Os','-Wall','-Wextra','-Werror','-ffreestanding','-fno-builtin',
           '-ffunction-sections','-fdata-sections','-I../mopbot_app/src','-I../mopbot_app/vendor')
    $x = $f + @('-std=gnu++11','-fno-exceptions','-fno-rtti','-fno-threadsafe-statics')
    Invoke-Tool $compiler.FullName ($f + @('-std=gnu11','-c','main.c','-o','build/main.o'))
    Invoke-Tool "$t/arm-none-eabi-g++.exe" ($x + @('-c','bridge.cpp','-o','build/bridge.o'))
    Invoke-Tool "$t/arm-none-eabi-g++.exe" ($x + @('-c','../mopbot_app/vendor/VL53L0X.cpp','-o','build/VL53L0X.o'))
    Invoke-Tool $compiler.FullName @('-mcpu=cortex-m0plus','-mthumb','-nostdlib','-Tlink.ld','-Wl,--gc-sections,--build-id=none','build/main.o','build/bridge.o','build/VL53L0X.o','-lgcc','-o','build/mopbot_tof_diag.elf')
    Invoke-Tool "$t/arm-none-eabi-objcopy.exe" @('-O','ihex','build/mopbot_tof_diag.elf','build/mopbot_tof_diag.hex')
    Invoke-Tool "$t/arm-none-eabi-objcopy.exe" @('-O','binary','build/mopbot_tof_diag.elf','build/mopbot_tof_diag.bin')
    Invoke-Tool "$t/arm-none-eabi-size.exe" @('build/mopbot_tof_diag.elf')
    & "$t/arm-none-eabi-nm.exe" 'build/mopbot_tof_diag.elf' | Set-Content -Encoding ascii build/symbols.txt
    if ($LASTEXITCODE) { throw 'Symbol listing failed.' }
    Invoke-Tool "$env:LOCALAPPDATA/Programs/Python/Python313/python.exe" @('check_image.py')
    "HEX SHA256 " + (Get-FileHash build/mopbot_tof_diag.hex -Algorithm SHA256).Hash
} finally { Pop-Location }
