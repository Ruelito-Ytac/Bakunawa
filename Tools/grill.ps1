# The night-village balance grill: many headless nights per player style, then one summary table.
#   Tools/grill.ps1 -Tag r0                                  5 runs each of good, ok, none, bellonly, wakeall
#   Tools/grill.ps1 -Tag sweep -Skills good -WakeTargets "0,3,6,9,12"   5 good runs per wake target
#   Tools/grill.ps1 -Tag r0 -SummaryOnly                     re-print the table of a finished tag
# Results: Saved/grill/<tag>/<skill>_w<target>_<n>.txt (the SIM RESULT line) and .log (the run's log).
# Each night is a headless UnrealEditor-Cmd run (fixed 60 fps steps, as fast as it goes), -Parallel at a time.
param(
    [string]$Tag = "grill",
    [string]$Skills = "good,ok,none,bellonly,wakeall",
    [int]$Runs = 5,
    [string]$WakeTargets = "",
    [int]$Parallel = 4,
    [string]$Extra = "",
    [switch]$SummaryOnly
)
$UE = "D:\Epic Games\UE_5.9\Engine\Binaries\Win64"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$Proj = Join-Path $Root "Bakunawa.uproject"
$Dir = Join-Path $Root "Saved\grill\$Tag"
New-Item -ItemType Directory -Force $Dir | Out-Null

if (-not $SummaryOnly) {
    $jobs = @()
    foreach ($s in ($Skills -split ",")) {
        $targets = $(if ($WakeTargets -ne "") { $WakeTargets -split "," } else { @("") })
        foreach ($w in $targets) {
            for ($i = 1; $i -le $Runs; $i++) {
                $name = "{0}_w{1}_{2}" -f $s, $(if ($w -ne "") { $w } else { "d" }), $i
                $a = @($Proj, "-game", "-log", "-nosplash", "-stdout", "-FullStdOutLogOutput", "-sim=$s",
                    "-nullrhi", "-benchmark", "-fps=60", "-nosound", "-unattended",
                    "-abslog=$Dir\$name.log", "-simout=$Dir\$name.txt")
                if ($w -ne "") { $a += "-waketarget=$w" }
                if ($Extra -ne "") { $a += ($Extra -split " ") }
                Remove-Item -ErrorAction SilentlyContinue "$Dir\$name.txt"
                while (@($jobs | Where-Object { $_.State -eq "Running" }).Count -ge $Parallel) {
                    Wait-Job -Any ($jobs | Where-Object { $_.State -eq "Running" }) | Out-Null
                }
                $jobs += Start-Job -ScriptBlock { param($exe, $args2) & $exe @args2 *> $null } -ArgumentList "$UE\UnrealEditor-Cmd.exe", $a
            }
        }
    }
    $jobs | Wait-Job | Out-Null
    $jobs | Remove-Job
}

function Mean($xs) { if ($xs.Count -eq 0) { return 0 } ($xs | Measure-Object -Average).Average }
$rows = @()
foreach ($f in Get-ChildItem "$Dir\*.txt") {
    $line = Get-Content $f.FullName | Where-Object { $_ -match "SIM RESULT" } | Select-Object -Last 1
    if (-not $line) { continue }
    $r = [ordered]@{}
    $r.Sim = [regex]::Match($line, "sim=(\S+)").Groups[1].Value
    $r.Wake = [regex]::Match($line, "waketarget=(\d+)").Groups[1].Value
    $r.Saved = $line -match "SAVED"
    $t = [regex]::Match($line, "time=(\d+):(\d+)")
    $r.Secs = [int]$t.Groups[1].Value * 60 + [int]$t.Groups[2].Value
    $r.Eaten = [double][regex]::Match($line, "max_eaten=([\d.]+)").Groups[1].Value
    $r.Calls = [int][regex]::Match($line, "calls=(\d+)").Groups[1].Value
    $r.Share = [regex]::Match($line, "share=(\{[^}]*\})").Groups[1].Value | ConvertFrom-Json
    $r.Life = [regex]::Match($line, "life=(\{[^}]*\})").Groups[1].Value | ConvertFrom-Json
    $rows += [pscustomobject]$r
}
$missing = @(Get-ChildItem "$Dir\*.log").Count - $rows.Count
"grill '$Tag': $($rows.Count) nights" + $(if ($missing -gt 0) { "  ($missing runs gave no SIM RESULT: see their .log)" } else { "" })
$table = foreach ($g in ($rows | Group-Object Sim, Wake | Sort-Object Name)) {
    $x = $g.Group
    $dodged = ($x | ForEach-Object { $_.Life.dodged } | Measure-Object -Sum).Sum
    $caught = ($x | ForEach-Object { $_.Life.caught } | Measure-Object -Sum).Sum
    $inj = ($x | ForEach-Object { $_.Life.injured } | Measure-Object -Sum).Sum
    $healed = ($x | ForEach-Object { $_.Life.healed_player + $_.Life.healed_friends } | Measure-Object -Sum).Sum
    $tmin = ($x.Secs | Measure-Object -Minimum).Minimum; $tmax = ($x.Secs | Measure-Object -Maximum).Maximum
    [pscustomobject]@{
        style = $x[0].Sim; wake = $x[0].Wake
        saved = "{0}/{1}" -f @($x | Where-Object Saved).Count, $x.Count
        time = "{0}:{1:00}-{2}:{3:00}" -f [int][math]::Floor($tmin / 60), ($tmin % 60), [int][math]::Floor($tmax / 60), ($tmax % 60)
        eaten = "{0:N2}" -f (Mean $x.Eaten)
        calls = "{0:N1}" -f (Mean $x.Calls)
        "you%" = "{0:N0}" -f (Mean ($x | ForEach-Object { $_.Share.player }))
        "friends%" = "{0:N0}" -f (Mean ($x | ForEach-Object { $_.Share.friends }))
        "village%" = "{0:N0}" -f (Mean ($x | ForEach-Object { $_.Share.villagers }))
        "bell%" = "{0:N0}" -f (Mean ($x | ForEach-Object { $_.Share.bell }))
        "youBell%" = "{0:N0}" -f (Mean ($x | ForEach-Object { $_.Share.player_at_bell }))
        hurt = "{0:N1}" -f ($inj / $x.Count)
        "healed%" = $(if ($inj -gt 0) { "{0:N0}" -f (100 * $healed / $inj) } else { "-" })
        "dodge%" = $(if ($dodged + $caught -gt 0) { "{0:N0}" -f (100 * $dodged / ($dodged + $caught)) } else { "-" })
        maxHurt = "{0:N1}" -f (($x | ForEach-Object { $_.Life.max_hurt } | Measure-Object -Maximum).Maximum)
        "drift%" = "{0:N1}" -f (Mean ($x | ForEach-Object { $_.Life.drift }))
    }
}
# a plain fixed-width table (Format-Table drops columns past the console's width)
$table = @($table)
if ($table.Count -gt 0) {
    $props = $table[0].PSObject.Properties.Name
    $w = @{}
    foreach ($p in $props) { $w[$p] = [math]::Max($p.Length, ($table | ForEach-Object { "$($_.$p)".Length } | Measure-Object -Maximum).Maximum) }
    ($props | ForEach-Object { $_.PadRight($w[$_]) }) -join "  "
    foreach ($r in $table) { ($props | ForEach-Object { "$($r.$_)".PadRight($w[$_]) }) -join "  " }
}
