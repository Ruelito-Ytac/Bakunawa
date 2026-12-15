# Runs Bakunawa from the editor binary (no packaging needed).
#   Tools/run.ps1                              play in a 1600x900 window
#   Tools/run.ps1 -Sim good                    headless balance run (no window, fixed 60 fps steps, as fast as it goes)
#   Tools/run.ps1 -Sim good -Shots "20,45"     rendered run that saves screenshots to Saved/Shots
#       -View "0,6,-6,180,-20"                 ...through a fixed camera (Godot x,y,z metres, Unreal yaw/pitch; yaw 0 = sea)
#       -Extra "-fxgallery"                    extra game arguments (-fxgallery: every effect plays every 2 s by the drum)
#   Tools/run.ps1 -Tests                       automation tests (Bakunawa.*), prints TEST COMPLETE. EXIT CODE: 0
#   Tools/run.ps1 -MakeAssets                  (re)creates the script-made materials, map and sounds
#       -Only "ground,foliage"                 ...just those steps (make_assets.py STEPS)
#       -WithModule                            ...run them in Bakunawa.uproject (needs the built module: the fonts step)
#   Tools/run.ps1 -FabAssets                   (re)makes the cook label + material flags for the Fab assets in Look.h
param(
    [string]$Sim = "",
    [string]$Shots = "",
    [string]$ShotDir = "",
    [double]$Speed = 1.0,
    [switch]$CamFollow,
    [string]$View = "",
    [string]$Extra = "",
    [switch]$Tests,
    [string]$Filter = "Bakunawa",
    [switch]$MakeAssets,
    [switch]$FabAssets,
    [switch]$WithModule,
    [string]$Only = "",
    [int]$ResX = 1600,
    [int]$ResY = 900
)
$UE = "D:\Epic Games\UE_5.9\Engine\Binaries\Win64"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$Proj = Join-Path $Root "Bakunawa.uproject"
New-Item -ItemType Directory -Force (Join-Path $Root "Saved") | Out-Null

if ($MakeAssets -or $FabAssets) {
    $name = $(if ($MakeAssets) { "make_assets" } else { "fab_assets" })
    $log = Join-Path $Root "Saved\$name.log"
    $env:BAKUNAWA_MAKE_ONLY = $Only
    $assetProj = $(if ($WithModule) { $Proj } else { Join-Path $Root "BakunawaAssets.uproject" })
    & "$UE\UnrealEditor-Cmd.exe" $assetProj -run=pythonscript `
        "-script=$Root\Tools\$name.py" -AllowCommandletRendering -unattended -nop4 -nosplash -stdout *> $log
    Select-String -Path $log -Pattern "\[$name\]|LogPython: Error" | ForEach-Object { $_.Line }
    exit $LASTEXITCODE
}

if ($Tests) {
    $log = Join-Path $Root "Saved\tests.log"
    & "$UE\UnrealEditor-Cmd.exe" $Proj "-ExecCmds=Automation RunTests $Filter; Quit" -unattended -nopause -nosplash `
        -NullRHI -nop4 -stdout -log *> $log
    Select-String -Path $log -Pattern 'Test Completed|TEST COMPLETE|Result=\{|Error:.*Automation' | ForEach-Object { $_.Line }
    exit $LASTEXITCODE
}

$a = @($Proj, "-game", "-log", "-nosplash", "-stdout", "-FullStdOutLogOutput")
if ($Sim -ne "") { $a += "-sim=$Sim" }
if ($Speed -ne 1.0) { $a += "-speed=$Speed" }
if ($CamFollow) { $a += "-camfollow" }
if ($View -ne "") { $a += "-shotview=$View" }
if ($Extra -ne "") { $a += ($Extra -split " ") }
if ($Shots -ne "") {
    if ($ShotDir -eq "") { $ShotDir = Join-Path $Root "Saved\Shots" }
    $a += "-shots=$Shots"; $a += "-shotdir=$ShotDir"
}
if ($Sim -ne "" -and $Shots -eq "") {
    # balance run: no rendering, fixed 1/60 s steps as fast as the CPU allows
    $a += @("-nullrhi", "-benchmark", "-fps=60", "-nosound", "-unattended")
} else {
    $a += @("-windowed", "-ResX=$ResX", "-ResY=$ResY")
}
if ($Sim -ne "" -and $Shots -eq "") {
    # Headless: the console build (UnrealEditor-Cmd.exe), waited on directly. (2026-12-13: UnrealEditor.exe started
    # with -nullrhi through Start-Process got a console Ctrl+C ~3 s in, every time, and so did this script.)
    $log = Join-Path $Root ("Saved\run_" + $Sim + "_" + (Get-Date -Format "HHmmss_fff") + ".log")
    & "$UE\UnrealEditor-Cmd.exe" @a "-abslog=$log" *> $null
    $code = $LASTEXITCODE
    Select-String -Path $log -Pattern 'LogBakunawa|Fatal error|Assertion failed' | ForEach-Object { $_.Line -replace '^.*LogBakunawa: (Display: )?', '' }
    exit $code
}
# UnrealEditor.exe is a windowed program, so PowerShell would not wait for it: start it and wait.
# Each run writes its own log (Saved\run_<sim|play>_<time>.log), so several sims can run at once.
$log = Join-Path $Root ("Saved\run_" + ($(if ($Sim) { $Sim } else { "play" })) + "_" + (Get-Date -Format "HHmmss_fff") + ".log")
$a += "-abslog=$log"
$p = Start-Process "$UE\UnrealEditor.exe" -ArgumentList ($a | ForEach-Object { if ($_ -match ' ') { "`"$_`"" } else { $_ } }) -PassThru -Wait
Select-String -Path $log -Pattern 'LogBakunawa|Fatal error|Assertion failed' | ForEach-Object { $_.Line -replace '^.*LogBakunawa: (Display: )?', '' }
exit $p.ExitCode
