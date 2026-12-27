# Build FPGA images and copy hex/mif files into the core repository.
# Run from PowerShell:
#   powershell -ExecutionPolicy Bypass -File tools\experiments\build_and_copy.ps1

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (-not (Test-Path (Join-Path $Root "Makefile"))) {
    $Root = "C:\git\odometros"
}
$Core = "C:\git\risc-v-custom-core"

Write-Host "WSL build custom_core + neorv32"
wsl -e bash -lc "cd /mnt/c/git/odometros && make PLATFORM=custom_core && make PLATFORM=neorv32 && python3 tools/image/hex2mif.py build/custom_core/kernel.hex build/custom_core/kernel.mif && python3 tools/image/hex2mif.py build/neorv32/kernel.hex build/neorv32/kernel.mif"
if ($LASTEXITCODE -ne 0) {
    throw "firmware build failed"
}

Copy-Item (Join-Path $Root "build\custom_core\kernel.hex") (Join-Path $Core "programs\kernel.hex") -Force
Copy-Item (Join-Path $Root "build\custom_core\kernel.mif") (Join-Path $Core "programs\kernel.mif") -Force
Copy-Item (Join-Path $Root "build\neorv32\kernel.hex") (Join-Path $Core "programs\neorv32_kernel.hex") -Force
Copy-Item (Join-Path $Root "build\neorv32\kernel.mif") (Join-Path $Core "programs\neorv32_kernel.mif") -Force
Write-Host "Copied kernel.hex/.mif and neorv32_kernel.hex/.mif"
