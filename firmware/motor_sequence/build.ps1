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
    $f = @('-mcpu=cortex-m0plus','-mthumb','-Os','-Wall','-Wextra','-Werror','-ffreestanding','-fno-builtin','-std=gnu11',
           '-ffunction-sections','-fdata-sections')
    Invoke-Tool $compiler.FullName ($f + @('-c','main.c','-o','build/main.o'))
    Invoke-Tool $compiler.FullName @('-mcpu=cortex-m0plus','-mthumb','-nostdlib','-Tlink.ld','-Wl,--gc-sections,--build-id=none','build/main.o','-lgcc','-o','build/mopbot_motor_sequence.elf')
    Invoke-Tool "$t/arm-none-eabi-objcopy.exe" @('-O','ihex','build/mopbot_motor_sequence.elf','build/mopbot_motor_sequence.hex')
    Invoke-Tool "$t/arm-none-eabi-objcopy.exe" @('-O','binary','build/mopbot_motor_sequence.elf','build/mopbot_motor_sequence.bin')
    Invoke-Tool "$t/arm-none-eabi-size.exe" @('build/mopbot_motor_sequence.elf')
    & "$t/arm-none-eabi-nm.exe" 'build/mopbot_motor_sequence.elf' | Set-Content -Encoding ascii build/symbols.txt
    if ($LASTEXITCODE) { throw 'Symbol listing failed.' }
    Invoke-Tool "$env:LOCALAPPDATA/Programs/Python/Python313/python.exe" @('check_image.py')
    "HEX SHA256 " + (Get-FileHash build/mopbot_motor_sequence.hex -Algorithm SHA256).Hash
} finally { Pop-Location }
