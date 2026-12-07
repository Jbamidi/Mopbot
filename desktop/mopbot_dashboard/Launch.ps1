param([switch]$Demo, [switch]$Setup)
$ErrorActionPreference = 'Stop'
$taskPython = Join-Path $env:LOCALAPPDATA 'Programs/Python/Python313/python.exe'
if (-not (Test-Path -LiteralPath $taskPython)) {
    $taskPython = (Get-Command python -ErrorAction Stop).Source
}
if ($Setup) {
    & $taskPython -m pip install -r "$PSScriptRoot/requirements.txt"
} else {
    $taskArgs = @("$PSScriptRoot/server.py")
    if ($Demo) { $taskArgs += '--demo' }
    & $taskPython @taskArgs
}
if ($LASTEXITCODE) { Write-Host 'Dashboard stopped with an error. Run Setup.cmd if pyserial is missing.'; Read-Host 'Press Enter' }
