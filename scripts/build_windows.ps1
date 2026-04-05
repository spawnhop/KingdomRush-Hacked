param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Debug",
    [string]$Generator = $env:CMAKE_GENERATOR
)

$ErrorActionPreference = "Stop"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$Build = Join-Path $Root "build\win32"

if (-not $Generator) { $Generator = "Visual Studio 17 2022" }

cmake -S $Root -B $Build -G $Generator -A Win32
if ($LASTEXITCODE -ne 0) {
    Write-Host "cmake failed. Try: `$env:CMAKE_GENERATOR='Visual Studio 16 2019'" -ForegroundColor Yellow
    exit $LASTEXITCODE
}

cmake --build $Build --config $Configuration --target KingdomRush
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Build completed: $Build\bin\KingdomRush\$Configuration\KingdomRush.exe"
