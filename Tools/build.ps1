# Compiles the game module. Exit 0 = compiled.
#   Tools/build.ps1                 editor build (needed for -game runs from the editor binary and tests)
#   Tools/build.ps1 -Target Bakunawa -Config Shipping
param([string]$Target = "BakunawaEditor", [string]$Config = "Development")
$ErrorActionPreference = "Stop"
$UE = "D:\Epic Games\UE_5.9"
$Proj = Join-Path $PSScriptRoot "..\Bakunawa.uproject" | Resolve-Path
& "$UE\Engine\Build\BatchFiles\Build.bat" $Target Win64 $Config "-Project=$Proj" -WaitMutex -NoHotReload
exit $LASTEXITCODE
