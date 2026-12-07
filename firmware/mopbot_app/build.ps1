$ErrorActionPreference = 'Stop'
$taskCompiler = Get-ChildItem 'C:/ST/STM32CubeIDE_*/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin/arm-none-eabi-gcc.exe' | Select-Object -First 1
if (-not $taskCompiler) { throw 'CubeIDE ARM GCC not found.' }
$taskBin=$taskCompiler.DirectoryName
Push-Location $PSScriptRoot
try {
 New-Item -ItemType Directory -Force build | Out-Null
 $taskFlags=@('-mcpu=cortex-m0plus','-mthumb','-Os','-g3','-Wall','-Wextra','-Werror','-ffreestanding','-fno-builtin','-ffunction-sections','-fdata-sections','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-Isrc','-Ivendor')
 $taskObjects=@()
 foreach($taskSource in (Get-ChildItem src/*.c)) {
  $taskObject='build/'+$taskSource.BaseName+'.o'
  & $taskCompiler.FullName @taskFlags '-std=gnu11' '-c' $taskSource.FullName '-o' $taskObject
  if($LASTEXITCODE) { throw "C compilation failed: $taskSource" }
  $taskObjects += $taskObject
 }
 foreach($taskSource in @('src/tof_bridge.cpp','vendor/VL53L0X.cpp')) {
  $taskObject='build/'+[IO.Path]::GetFileNameWithoutExtension($taskSource)+'.o'
  & "$taskBin/arm-none-eabi-g++.exe" @taskFlags '-std=gnu++11' '-fno-exceptions' '-fno-rtti' '-fno-threadsafe-statics' '-c' $taskSource '-o' $taskObject
  if($LASTEXITCODE) { throw "C++ compilation failed: $taskSource" }
  $taskObjects += $taskObject
 }
 & $taskCompiler.FullName '-mcpu=cortex-m0plus' '-mthumb' '-nostdlib' '-Tstm32g071rb.ld' '-Wl,--gc-sections,--build-id=none,-Map=build/mopbot_app.map' @taskObjects '-lgcc' '-o' build/mopbot_app.elf
 if($LASTEXITCODE) { throw 'Link failed.' }
 & "$taskBin/arm-none-eabi-objcopy.exe" '-O' ihex build/mopbot_app.elf build/mopbot_app.hex
 if($LASTEXITCODE) { throw 'HEX failed.' }
 & "$taskBin/arm-none-eabi-objcopy.exe" '-O' binary build/mopbot_app.elf build/mopbot_app.bin
 if($LASTEXITCODE) { throw 'BIN failed.' }
 & "$taskBin/arm-none-eabi-nm.exe" '-n' build/mopbot_app.elf | Set-Content build/mopbot_app.symbols.txt
 if($LASTEXITCODE) { throw 'Symbols failed.' }
 & "$taskBin/arm-none-eabi-size.exe" build/mopbot_app.elf
 if($LASTEXITCODE) { throw 'Size failed.' }
 $taskPython=Join-Path $env:LOCALAPPDATA 'Programs/Python/Python313/python.exe'
 & $taskPython check_image.py
 if($LASTEXITCODE) { throw 'Checks failed; do not flash.' }
 Get-FileHash build/mopbot_app.hex -Algorithm SHA256
} finally { Pop-Location }
