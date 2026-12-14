# Packages Bakunawa for Windows (Shipping) and zips it for the jam page.
#   Tools/package.ps1              build + cook + stage + archive to Dist\Windows, then Dist\Bakunawa-Win64.zip
#   Tools/package.ps1 -Check       also unzips to D:\BakunawaTest and runs a headless sim from that copy
# The ZIP includes the Visual C++ runtime installer (Engine\Extras\Redist\en-us\vc_redist.x64.exe; UE 5.9 stages it
# in place of the old UEPrereqSetup), so a judge PC without Visual Studio can run it. Debug symbols (.pdb) and
# staging manifests stay in Dist\Windows for crash reports but are left out of the ZIP.
param([switch]$Check, [switch]$SkipBuild, [string]$Config = "Shipping")
$ErrorActionPreference = "Stop"
$UE = "D:\Epic Games\UE_5.9"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$Proj = Join-Path $Root "Bakunawa.uproject"
$Out = Join-Path $Root "Dist"   # not Build\: Build\Windows\Application.ico is the game icon (Tools/make_logo.py)
$Zip = Join-Path $Out "Bakunawa-Win64.zip"
New-Item -ItemType Directory -Force $Out, (Join-Path $Root "Saved") | Out-Null
$log = Join-Path $Root "Saved\package.log"
# Windows' own tar (bsdtar): Git's GNU tar, if first on PATH, reads "D:" as a remote host.
$Tar = Join-Path $env:SystemRoot "System32\tar.exe"

if (-not $SkipBuild) {

& "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Proj" -noP4 -platform=Win64 `
    "-clientconfig=$Config" -build -cook -stage -pak -iostore -prereqs -archive "-archivedirectory=$Out" `
    -utf8output -unattended *> $log
$code = $LASTEXITCODE
Select-String -Path $log -Pattern 'BUILD SUCCESSFUL|BUILD FAILED|AutomationTool exiting|Error:' | Select-Object -Last 15 | ForEach-Object { $_.Line }
if ($code -ne 0) { Write-Host "RunUAT failed ($code), see $log"; exit $code }
}

$Staged = Join-Path $Out "Windows"
if (-not (Test-Path (Join-Path $Staged "Bakunawa.exe"))) { Write-Host "No Bakunawa.exe in $Staged"; exit 1 }
if (Test-Path $Zip) { Remove-Item $Zip -Force }
@"
BAKUNAWA - Wake the Village
===========================
Start: double-click Bakunawa.exe.
If it does not start, run Engine\Extras\Redist\en-us\vc_redist.x64.exe once, then try again.

The Bakunawa is swallowing the moon. Wake the sleeping village and bang your pots ON THE DRUM BEAT
so the whole village makes enough noise to make it give the moon back.

Controls
  WASD          move
  Mouse         look
  Space         jump
  Left click/J  bang your pot (on the beat!)
  Esc           free the mouse (click to grab it again)
  R             restart
  [  ]          move the beat timing earlier / later if your hits feel off
"@ | Out-File -Encoding ascii (Join-Path $Staged "README.txt")
# Windows' tar (bsdtar) writes real ZIPs and has no 2 GB limit, unlike Compress-Archive in PowerShell 5.1.
Push-Location $Staged
try { & $Tar -a -c -f $Zip --exclude "*.pdb" --exclude "Manifest_*" --exclude "FileOpenOrder" * } finally { Pop-Location }
if (-not (Test-Path $Zip)) { Write-Host "ZIP not created"; exit 1 }
"{0}  {1:N0} MB" -f $Zip, ((Get-Item $Zip).Length / 1MB)

if ($Check) {
    $Test = "D:\BakunawaTest"
    if (Test-Path $Test) { Remove-Item $Test -Recurse -Force }
    New-Item -ItemType Directory -Force $Test | Out-Null
    & $Tar -x -f $Zip -C $Test
    $prereq = Get-ChildItem $Test -Recurse -Filter "vc_redist.x64.exe" | Select-Object -First 1
    "prerequisites installer: " + $(if ($prereq) { $prereq.FullName } else { "MISSING" })
    $res = Join-Path $Test "sim_result.txt"
    $p = Start-Process (Join-Path $Test "Bakunawa.exe") -ArgumentList @("-sim=good", "-simout=$res",
        "-nullrhi", "-benchmark", "-fps=60", "-nosound", "-unattended") -PassThru -Wait
    "exit code: $($p.ExitCode)"
    if (Test-Path $res) { Get-Content $res } else { Write-Host "no SIM RESULT written"; exit 1 }
}
