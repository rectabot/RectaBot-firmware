<#
.SYNOPSIS
    Build a RectaBot firmware variant from Firmware/variants/<name>/ and drop the
    resulting .uf2 back into that variant folder.

.DESCRIPTION
    Each variant folder contains its own my_machine.h, rectabot_v1_map.h and an
    optional build.conf (e.g. "N_AXIS=4"). This script temporarily copies those
    config files over the root Firmware/my_machine.h and boards/rectabot_v1_map.h,
    runs a CMake + Ninja build into build-<name>/, copies out
    grblHAL_RectaBot_<name>.uf2, then ALWAYS restores the original root files.

.EXAMPLE
    ./scripts/build-variant.ps1 4axis-ganged
#>
param(
    [Parameter(Mandatory = $true)]
    [string]$Variant,

    # Toolchain paths (defaults match the Raspberry Pi Pico VS Code extension layout).
    [string]$CMake = "C:/Users/Filip/.pico-sdk/cmake/v3.31.5/bin/cmake.exe",
    [string]$Ninja = "C:/Users/Filip/.pico-sdk/ninja/v1.12.1/ninja.exe"
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent           # ...\Firmware
$vdir = Join-Path $root "variants\$Variant"
if (-not (Test-Path $vdir)) { throw "Unknown variant '$Variant' (no folder $vdir)" }

$vMachine = Join-Path $vdir 'my_machine.h'
$vMap     = Join-Path $vdir 'rectabot_v1_map.h'
foreach ($f in @($vMachine, $vMap)) {
    if (-not (Test-Path $f)) { throw "Variant is missing $f" }
}

# Optional N_AXIS override from build.conf
$naxis = $null
$conf = Join-Path $vdir 'build.conf'
if (Test-Path $conf) {
    $line = Select-String -Path $conf -Pattern '^\s*N_AXIS\s*=\s*(\d+)' | Select-Object -First 1
    if ($line) { $naxis = $line.Matches[0].Groups[1].Value }
}

$rMachine = Join-Path $root 'my_machine.h'
$rMap     = Join-Path $root 'boards\rectabot_v1_map.h'
$build    = Join-Path $root "build-$Variant"

if (-not (Test-Path $CMake)) { $CMake = 'cmake' }   # fall back to PATH

Write-Host "== Building variant '$Variant'" -ForegroundColor Cyan
if ($naxis) { Write-Host "   N_AXIS override = $naxis" } else { Write-Host "   N_AXIS = default (3)" }

# Back up root config, swap in variant config
Copy-Item $rMachine "$rMachine.bak" -Force
Copy-Item $rMap     "$rMap.bak"     -Force
try {
    Copy-Item $vMachine $rMachine -Force
    Copy-Item $vMap     $rMap     -Force

    $cmakeArgs = @('-G', 'Ninja', '-S', $root, '-B', $build, "-DCMAKE_MAKE_PROGRAM=$Ninja")
    if ($naxis) { $cmakeArgs += "-DRECTABOT_N_AXIS=$naxis" }

    & $CMake @cmakeArgs
    if ($LASTEXITCODE -ne 0) { throw "CMake configure failed ($LASTEXITCODE)" }
    & $CMake --build $build
    if ($LASTEXITCODE -ne 0) { throw "Build failed ($LASTEXITCODE)" }

    $out = Join-Path $build 'grblHAL.uf2'
    if (-not (Test-Path $out)) { throw "Build produced no grblHAL.uf2" }
    $dest = Join-Path $vdir "grblHAL_RectaBot_$Variant.uf2"
    Copy-Item $out $dest -Force
    Write-Host "== Done -> $dest" -ForegroundColor Green
}
finally {
    # Always restore the root config, even if the build failed.
    Move-Item "$rMachine.bak" $rMachine -Force
    Move-Item "$rMap.bak"     $rMap     -Force
    Write-Host "   (root my_machine.h / board map restored)"
}
