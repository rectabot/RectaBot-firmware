<#
.SYNOPSIS
    Build a RectaBot firmware variant defined purely by variants/<name>/build.conf.

.DESCRIPTION
    All variants share ONE board map (boards/rectabot_v1_map.h) and ONE my_machine.h.
    A variant is just a build.conf with compile-wide options:

        N_AXIS=4                 # optional, default 3 (X/Y/Z)
        DEFINES=Y_GANGED=1       # optional, space-separated extra -D defines
        VERSION=1.0              # optional, used in the output .uf2 filename

    These are passed compile-wide (-DRECTABOT_N_AXIS / -DRECTABOT_DEFINES) so grbl
    core and the driver agree on N_AXIS / N_GANGED / N_ABC_MOTORS. No file swapping.
    Output: variants/<name>/grblHAL_RectaBot_<name>_v<VERSION>.uf2

.EXAMPLE
    ./scripts/build-variant.ps1 4axis-a-ganged-y
#>
param(
    [Parameter(Mandatory = $true)]
    [string]$Variant,
    [string]$CMake = "C:/Users/Filip/.pico-sdk/cmake/v3.31.5/bin/cmake.exe",
    [string]$Ninja = "C:/Users/Filip/.pico-sdk/ninja/v1.12.1/ninja.exe"
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent           # ...\Firmware
$vdir = Join-Path $root "variants\$Variant"
$conf = Join-Path $vdir 'build.conf'
if (-not (Test-Path $conf)) { throw "Unknown variant '$Variant' (no $conf)" }

# Parse build.conf (KEY=VALUE, '#' comments)
$naxis = $null; $defines = $null; $version = 'dev'
foreach ($line in Get-Content $conf) {
    $t = $line.Trim()
    if ($t -eq '' -or $t.StartsWith('#')) { continue }
    $kv = $t -split '=', 2
    if ($kv.Count -ne 2) { continue }
    $k = $kv[0].Trim(); $v = $kv[1].Trim()
    switch ($k) {
        'N_AXIS'  { $naxis = $v }
        'DEFINES' { $defines = $v }
        'VERSION' { $version = $v }
    }
}

if (-not (Test-Path $CMake)) { $CMake = 'cmake' }
$build = Join-Path $root "build-$Variant"

Write-Host "== Building variant '$Variant' (v$version)" -ForegroundColor Cyan
if ($naxis)   { Write-Host "   N_AXIS  = $naxis" } else { Write-Host "   N_AXIS  = default (3)" }
if ($defines) { Write-Host "   DEFINES = $defines" }

$cmakeArgs = @('-G', 'Ninja', '-S', $root, '-B', $build, "-DCMAKE_MAKE_PROGRAM=$Ninja")
if ($naxis)   { $cmakeArgs += "-DRECTABOT_N_AXIS=$naxis" }
if ($defines) { $cmakeArgs += "-DRECTABOT_DEFINES=$defines" }
# stamped into the firmware and reported by $I, so a flashed board can say which
# build it is running (see onReportOptions in driver.c)
$cmakeArgs += "-DRECTABOT_VARIANT=$Variant"
$cmakeArgs += "-DRECTABOT_FW_VERSION=$version"

& $CMake @cmakeArgs
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed ($LASTEXITCODE)" }
& $CMake --build $build
if ($LASTEXITCODE -ne 0) { throw "Build failed ($LASTEXITCODE)" }

$out = Join-Path $build 'grblHAL.uf2'
if (-not (Test-Path $out)) { throw "Build produced no grblHAL.uf2" }
$dest = Join-Path $vdir "grblHAL_RectaBot_${Variant}_v${version}.uf2"
Copy-Item $out $dest -Force
Write-Host "== Done -> $dest" -ForegroundColor Green
