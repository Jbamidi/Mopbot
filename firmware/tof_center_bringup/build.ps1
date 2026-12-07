$ErrorActionPreference = 'Stop'
$taskCompiler = Get-ChildItem 'C:/ST/STM32CubeIDE_*/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin/arm-none-eabi-gcc.exe' | Select-Object -First 1
if (-not $taskCompiler) { throw 'STM32 ARM GCC compiler not found.' }
$taskBin = $taskCompiler.DirectoryName
Push-Location $PSScriptRoot
try {
 New-Item -ItemType Directory -Force build | Out-Null
 $taskFlags = @('-mcpu=cortex-m0plus','-mthumb','-Os','-g3','-Wall','-Wextra','-Werror','-ffreestanding','-fno-builtin','-ffunction-sections','-fdata-sections','-fno-unwind-tables','-fno-asynchronous-unwind-tables')
 & $taskCompiler.FullName @taskFlags '-std=gnu11' '-c' main.c '-o' build/main.o
 if ($LASTEXITCODE) { throw 'Main compilation failed.' }
 foreach ($taskSource in @('bridge.cpp','vendor/VL53L0X.cpp')) {
  $taskObject = 'build/' + [IO.Path]::GetFileNameWithoutExtension($taskSource) + '.o'
  & "$taskBin/arm-none-eabi-g++.exe" @taskFlags '-std=gnu++11' '-fno-exceptions' '-fno-rtti' '-fno-threadsafe-statics' '-Ivendor' '-I.' '-c' $taskSource '-o' $taskObject
  if ($LASTEXITCODE) { throw "C++ compilation failed: $taskSource" }
 }
 & $taskCompiler.FullName '-mcpu=cortex-m0plus' '-mthumb' '-nostdlib' '-Tstm32g071rb.ld' '-Wl,--gc-sections,-Map=build/mopbot_tof_center.map,--build-id=none' build/main.o build/bridge.o build/VL53L0X.o '-lgcc' '-o' build/mopbot_tof_center.elf
 if ($LASTEXITCODE) { throw 'Link failed.' }
 & "$taskBin/arm-none-eabi-objcopy.exe" '-O' 'ihex' build/mopbot_tof_center.elf build/mopbot_tof_center.hex
 if ($LASTEXITCODE) { throw 'HEX generation failed.' }
 & "$taskBin/arm-none-eabi-objcopy.exe" '-O' 'binary' build/mopbot_tof_center.elf build/mopbot_tof_center.bin
 if ($LASTEXITCODE) { throw 'BIN generation failed.' }
 & "$taskBin/arm-none-eabi-nm.exe" '-n' build/mopbot_tof_center.elf | Set-Content build/mopbot_tof_center.symbols.txt
 if ($LASTEXITCODE) { throw 'Symbols failed.' }
 & "$taskBin/arm-none-eabi-size.exe" build/mopbot_tof_center.elf
 if ($LASTEXITCODE) { throw 'Size failed.' }
 $taskPython = Join-Path $env:LOCALAPPDATA 'Programs/Python/Python313/python.exe'
 & $taskPython check_image.py
 if ($LASTEXITCODE) { throw 'Image/control-flow checks failed; do not flash.' }
 Get-FileHash build/mopbot_tof_center.hex,build/mopbot_tof_center.bin -Algorithm SHA256 | Format-List
} finally { Pop-Location }
