# Packages Bakunawa for the web (Wasm: WebAssembly + WebGPU) into Dist\Web.
#   Tools/package_web.ps1                    Shipping: build + cook + stage + package to Dist\Web\Wasm, then check_stage.py
#   Tools/package_web.ps1 -Config Development  Dist\Web-Development: accepts ?args= links (logs in the browser console); never publish it
#   Tools/package_web.ps1 -SkipCook          rebuild the code and restage only (no recook)
# Play it locally: Dist\Web\Play_Bakunawa.bat (a local server with the headers the page needs; file:// never works).
# Needs emscripten 6.0.10 (exactly): emsdk in D:\emsdk (emsdk install 6.0.10 + emsdk activate 6.0.10). The script sets
# WASM_EMSDK_ROOT for its own run if neither it nor EMSDK is set. Settings: Platforms\Wasm\Config\WasmEngine.ini.
# Docs: D:\Epic Games\UE_5.9\Engine\Platforms\Wasm\Docs (GettingStarted.md, Deploy.md).
param([string]$Config = "Shipping", [switch]$SkipCook)
$ErrorActionPreference = "Stop"
$UE = "D:\Epic Games\UE_5.9"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$Proj = Join-Path $Root "Bakunawa.uproject"
# Shipping goes to Dist\Web (the one to publish); other configs to Dist\Web-<Config>, so a test stage never replaces it
$Out = Join-Path $Root $(if ($Config -eq "Shipping") { "Dist\Web" } else { "Dist\Web-$Config" })
New-Item -ItemType Directory -Force $Out, (Join-Path $Root "Saved") | Out-Null
$log = Join-Path $Root "Saved\package_web.log"

if (-not $env:WASM_EMSDK_ROOT -and -not $env:EMSDK) {
    $env:WASM_EMSDK_ROOT = "D:\emsdk"
}
$ver = Join-Path $env:WASM_EMSDK_ROOT "upstream\emscripten\emscripten-version.txt"
if ($env:WASM_EMSDK_ROOT -and -not (Test-Path $ver)) {
    Write-Host "No emscripten in $($env:WASM_EMSDK_ROOT): run 'emsdk install 6.0.10' and 'emsdk activate 6.0.10' there"; exit 1
}

$cook = if ($SkipCook) { "-skipcook" } else { "-cook" }
& "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Proj" -noP4 -platform=Wasm `
    "-clientconfig=$Config" -build $cook -stage -pak -iostore -package -archive "-archivedirectory=$Out" `
    "-AdditionalCookerOptions=-unattended -nopause -nosplash -nullrhi" -utf8output -unattended *> $log
$code = $LASTEXITCODE
Select-String -Path $log -Pattern 'BUILD SUCCESSFUL|BUILD FAILED|AutomationTool exiting|Error:' | Select-Object -Last 15 | ForEach-Object { $_.Line }
if ($code -ne 0) { Write-Host "RunUAT failed ($code), see $log"; exit $code }

$Stage = Join-Path $Out "Wasm"
& "$UE\Engine\Binaries\ThirdParty\Python3\3.13\Win64\python.exe" -I `
    "$UE\Engine\Platforms\Wasm\Build\Tools\deploy\check_stage.py" $Stage
$size = (Get-ChildItem $Stage -Recurse -File | Where-Object { $_.Extension -ne ".br" } | Measure-Object Length -Sum).Sum
$br = (Get-ChildItem $Stage -Recurse -File -Filter *.br | Measure-Object Length -Sum).Sum
"{0}: {1:N0} MB raw, {2:N0} MB of .br copies" -f $Stage, ($size / 1MB), ($br / 1MB)
