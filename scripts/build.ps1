$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    $env:PATH = "$env:LOCALAPPDATA\Programs\Blood\bin;C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\x64\bin;$env:PATH"
    & blood test
    if ($LASTEXITCODE -ne 0) { throw "blood test failed" }
    & blood check
    if ($LASTEXITCODE -ne 0) { throw "blood check failed" }
    & blood build bloodbird.main -o bloodbird.exe
    if ($LASTEXITCODE -ne 0) { throw "blood build failed" }
    # Blood currently emits a Windows console-subsystem PE for native apps; mark the
    # desktop executable as GUI-subsystem so Windows does not open a console window.
    $path = Join-Path $root "bloodbird.exe"
    $bytes = [System.IO.File]::ReadAllBytes($path)
    $pe = [BitConverter]::ToInt32($bytes, 0x3c)
    $subsystemOffset = $pe + 24 + 68
    $bytes[$subsystemOffset] = 2
    $bytes[$subsystemOffset + 1] = 0
    [System.IO.File]::WriteAllBytes($path, $bytes)
    Write-Host "Built $path (GUI subsystem 2)"
} finally {
    Pop-Location
}
