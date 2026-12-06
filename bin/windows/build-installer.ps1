# Builds the Tabliato Windows installer with MSYS2 (UCRT64): Tabliato in Release against MSYS2's Qt 6 and poppler-qt6,
# then the Inno Setup installer (CPack, see packaging/windows/install.cmake).
#
#   powershell -ExecutionPolicy Bypass -File bin\windows\build-installer.ps1 [-InstallDeps] [-Clean]
#
#   -InstallDeps   install or update the MSYS2 packages Tabliato needs (pacman)
#   -Clean         delete the build directory first
#
# Output: bin\windows\tabliato-<version>.exe (version: project() in CMakeLists.txt).
#
# Requirements: MSYS2 (https://www.msys2.org, default C:\msys64), Inno Setup 6, TiMidity++ for Windows in
# windows\TiMidity++ (not in git). MSYS2 provides poppler-qt6 built with the same compiler and Qt as Tabliato:
# the Qt installer's MinGW Qt has no Poppler.
# Environment overrides: MSYS2_ROOT (default C:\msys64), ISCC (default: Inno Setup 6 in Program Files),
# TIMIDITY_DIR (default windows\TiMidity++).

param(
    [switch]$InstallDeps,
    [switch]$Clean
)

$ErrorActionPreference = 'Stop'

function Step($message) { Write-Host "`n==> $message" -ForegroundColor Green }
function Fail($message) { Write-Host "Error: $message" -ForegroundColor Red; exit 1 }
function Default($value, $fallback) { if ($value) { $value } else { $fallback } }
function Run {  # Run <program> <args...>: native commands do not throw on failure
    $program, $arguments = $args
    & $program @arguments
    if ($LASTEXITCODE -ne 0) { Fail "$program failed (exit code $LASTEXITCODE)" }
}

$Root  = (Resolve-Path "$PSScriptRoot\..\..").Path
$Build = Join-Path $Root 'build-win'
$Out   = Join-Path $Root 'bin\windows'

if ($Clean -and (Test-Path $Build)) {
    Step "Deleting $Build"
    Remove-Item -Recurse -Force $Build
}

# ── Tools ─────────────────────────────────────────────────────────────────────────
$Msys     = Default $env:MSYS2_ROOT 'C:\msys64'
$Ucrt     = Join-Path $Msys 'ucrt64'
$Timidity = Default $env:TIMIDITY_DIR (Join-Path $Root 'windows\TiMidity++')
$Iscc     = Default $env:ISCC "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (-not (Test-Path $Iscc)) { $Iscc = "$env:ProgramFiles\Inno Setup 6\ISCC.exe" }

if (-not (Test-Path "$Msys\usr\bin\bash.exe")) { Fail "MSYS2 not found in '$Msys' (set MSYS2_ROOT)" }
if (-not (Test-Path $Iscc)) { Fail "Inno Setup 6 (ISCC.exe) not found (set ISCC)" }
if (-not (Test-Path "$Timidity\timidity.exe")) { Fail "TiMidity++ not found in '$Timidity' (set TIMIDITY_DIR)" }

if ($InstallDeps) {
    Step 'Installing the MSYS2 packages'
    $packages = 'gcc', 'cmake', 'ninja', 'pkgconf', 'qt6-base', 'qt6-multimedia', 'qt6-svg',
                'qt6-tools', 'qt6-translations', 'poppler-qt6' | ForEach-Object { "mingw-w64-ucrt-x86_64-$_" }
    Run "$Msys\usr\bin\bash.exe" -lc "pacman -S --needed --noconfirm $($packages -join ' ')"
}

# Only MSYS2's UCRT64 tools and DLLs in PATH: no other Qt or MinGW can be picked up.
$env:PATH = "$Ucrt\bin;$env:SystemRoot\System32;$env:SystemRoot"
foreach ($tool in 'cmake', 'ninja', 'g++', 'pkg-config') {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) { Fail "$tool not found in $Ucrt\bin (run with -InstallDeps)" }
}

# ── 1. Tabliato, Release ──────────────────────────────────────────────────────────
Step 'Configuring Tabliato (Release)'
Run cmake -S $Root -B $Build -G Ninja `
    -DCMAKE_BUILD_TYPE=Release `
    "-DCMAKE_PREFIX_PATH=$Ucrt" `
    "-DCMAKE_CXX_COMPILER=$Ucrt/bin/g++.exe" `
    "-DTABLIATO_TIMIDITY_DIR=$Timidity"

Step 'Building Tabliato'
Run cmake --build $Build --parallel

# ── 2. Installer ──────────────────────────────────────────────────────────────────
Step 'Packaging'
Push-Location $Build
try { Run cpack -G INNOSETUP -D "CPACK_INNOSETUP_EXECUTABLE=$Iscc" } finally { Pop-Location }

New-Item -ItemType Directory -Force $Out | Out-Null
$setup = Get-ChildItem "$Build\tabliato-*.exe" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (-not $setup) { Fail 'cpack produced no installer' }
Move-Item -Force $setup.FullName $Out
$setup = Join-Path $Out $setup.Name

# ── 3. Check: every DLL the installed files need is in the package or in Windows ──
Step 'Checking the package'
$stage = Get-ChildItem -Directory "$Build\_CPack_Packages\*\INNOSETUP\*" | Select-Object -First 1 -ExpandProperty FullName
$objdump = "$Ucrt\bin\objdump.exe"
if ($stage -and (Test-Path $objdump)) {
    $shipped = @{}
    Get-ChildItem -Recurse -File $stage -Include *.dll, *.exe | ForEach-Object { $shipped[$_.Name.ToLower()] = $true }
    $missing = @()
    # TiMidity++ is a prebuilt program with its own DLLs: only Tabliato and the Qt plugins are checked
    Get-ChildItem -Recurse -File $stage -Include *.dll, *.exe | Where-Object { $_.FullName -notlike '*\TiMidity++\*' } | ForEach-Object {
        $binary = $_
        & $objdump -p $binary.FullName | Select-String 'DLL Name: (.+)$' | ForEach-Object {
            $dll = $_.Matches[0].Groups[1].Value.Trim().ToLower()
            if (-not $shipped[$dll] -and -not (Test-Path "$env:SystemRoot\System32\$dll") -and $dll -notlike 'api-ms-win-*' -and $dll -notlike 'ext-ms-*') {
                $missing += "$($binary.Name) -> $dll"
            }
        }
    }
    if ($missing) { $missing | Sort-Object -Unique | ForEach-Object { Write-Host "  missing: $_" }; Fail 'the installer is not self-contained' }
    Write-Host 'All DLLs resolved (installer or Windows).'
} else {
    Write-Host 'Staging directory or objdump not found: check skipped.'
}

Write-Host "`nInstaller: $setup ($([math]::Round((Get-Item $setup).Length / 1MB)) MB)"
