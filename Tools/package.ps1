# Packages Bakunawa for Windows (Shipping) and zips it for the jam page.
#   Tools/package.ps1              build + cook + stage + archive to Build\Windows, then Build\Bakunawa-Win64.zip
#   Tools/package.ps1 -Check       also unzips to D:\BakunawaTest and runs a headless sim from that copy
# The ZIP includes the UE prerequisites installer (Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe),
# so a judge PC without Visual Studio can run it.
param([switch]$Check, [string]$Config = "Shipping")
$ErrorActionPreference = "Stop"
$UE = "D:\Epic Games\UE_5.9"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$Proj = Join-Path $Root "Bakunawa.uproject"
$Out = Join-Path $Root "Build"
$Zip = Join-Path $Out "Bakunawa-Win64.zip"
New-Item -ItemType Directory -Force $Out, (Join-Path $Root "Saved") | Out-Null
$log = Join-Path $Root "Saved\package.log"

& "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Proj" -noP4 -platform=Win64 `
    "-clientconfig=$Config" -build -cook -stage -pak -iostore -prereqs -archive "-archivedirectory=$Out" `
    -utf8output -unattended *> $log
$code = $LASTEXITCODE
Select-String -Path $log -Pattern 'BUILD SUCCESSFUL|BUILD FAILED|AutomationTool exiting|Error:' | Select-Object -Last 15 | ForEach-Object { $_.Line }
if ($code -ne 0) { Write-Host "RunUAT failed ($code), see $log"; exit $code }

$Staged = Join-Path $Out "Windows"
if (-not (Test-Path (Join-Path $Staged "Bakunawa.exe"))) { Write-Host "No Bakunawa.exe in $Staged"; exit 1 }
if (Test-Path $Zip) { Remove-Item $Zip -Force }
# Windows' tar (bsdtar) writes real ZIPs and has no 2 GB limit, unlike Compress-Archive in PowerShell 5.1.
Push-Location $Staged
try { tar -a -c -f $Zip * } finally { Pop-Location }
if (-not (Test-Path $Zip)) { Write-Host "ZIP not created"; exit 1 }
"{0}  {1:N0} MB" -f $Zip, ((Get-Item $Zip).Length / 1MB)

if ($Check) {
    $Test = "D:\BakunawaTest"
    if (Test-Path $Test) { Remove-Item $Test -Recurse -Force }
    New-Item -ItemType Directory -Force $Test | Out-Null
    tar -x -f $Zip -C $Test
    $prereq = Get-ChildItem $Test -Recurse -Filter "UEPrereqSetup_x64.exe" | Select-Object -First 1
    "prerequisites installer: " + $(if ($prereq) { $prereq.FullName } else { "MISSING" })
    $res = Join-Path $Test "sim_result.txt"
    $p = Start-Process (Join-Path $Test "Bakunawa.exe") -ArgumentList @("-sim=good", "-speed=3", "-simout=$res",
        "-nullrhi", "-benchmark", "-fps=60", "-nosound", "-unattended") -PassThru -Wait
    "exit code: $($p.ExitCode)"
    if (Test-Path $res) { Get-Content $res } else { Write-Host "no SIM RESULT written"; exit 1 }
}
