# Licence test (server only, no client). Builds AF_Weapons unsigned and the helper mod testmod\AFLicTest,
# starts DayZDiag as a dedicated server on port 2502 with Bohemia's stock Chernarus mission, and prints
# every [AFLT] and [AF_Weapons] line from the server's script log, plus script errors.
#
#   powershell -ExecutionPolicy Bypass -File test\licence\run_licence.ps1 -Cache none   # live answer only
#   powershell -ExecutionPolicy Bypass -File test\licence\run_licence.ps1 -Cache good   # a valid saved licence
#   powershell -ExecutionPolicy Bypass -File test\licence\run_licence.ps1 -Cache bad    # a saved licence with a broken signature
#
# This PC is not on the licence whitelist, so the live answer is AF_DENIED: the AF weapons must stay
# (nothing deleted) and be locked. Never signs anything and never touches the release key. DayZ may be
# shared: the script refuses to start while any DayZ is running and only stops the server it started.
param([ValidateSet('none', 'good', 'bad')][string]$Cache = 'none', [int]$Port = 2502)
$ErrorActionPreference = 'Stop'

$here  = $PSScriptRoot
$repo  = Split-Path (Split-Path $here -Parent) -Parent
$tools = 'C:\Program Files (x86)\Steam\steamapps\common\DayZ Tools'
$dayz  = 'C:\Program Files (x86)\Steam\steamapps\common\DayZ'
$exe   = Join-Path $dayz 'DayZDiag_x64.exe'
$run   = Join-Path $here 'run'                      # not in git
$prof  = Join-Path $run 'profiles'
$temp  = Join-Path $env:TEMP 'AFLicTest_build'
foreach ($p in @($tools, $exe)) { if (-not (Test-Path $p)) { throw "Missing: $p" } }

$running = Get-Process DayZDiag_x64, DayZ_x64, DayZServer_x64 -ErrorAction SilentlyContinue
if ($running) { throw "DayZ is already running ($($running.Name -join ', ')). Not starting the test." }
New-Item -ItemType Directory -Force $run, $prof, $temp | Out-Null

# 1) The mod, unsigned (same AddonBuilder call as build.bat, without -sign).
$modDir = Join-Path $run '@AF_WeaponsPack'
$p = Start-Process (Join-Path $tools 'Bin\AddonBuilder\AddonBuilder.exe') -ArgumentList @(
    "`"$(Join-Path $repo 'source\AF_Weapons')`"", "`"$(Join-Path $modDir 'Addons')`"", '-clear', '-prefix=AF_Weapons',
    "-project=`"$(Join-Path $repo 'source')`"", "-include=`"$(Join-Path $repo 'build_include.txt')`"",
    "-temp=`"$temp\mod`"", "-toolsDirectory=`"$tools`""
) -RedirectStandardOutput (Join-Path $run 'addonbuilder_mod.log') -NoNewWindow -PassThru -Wait
if ($p.ExitCode -ne 0 -or -not (Test-Path (Join-Path $modDir 'Addons\AF_Weapons.pbo'))) { throw "Could not build AF_Weapons (see $run\addonbuilder_mod.log)." }

# 2) The helper mod: scripts only, never signed, never shipped.
$helper = Join-Path $run '@AFLicTest'
$p = Start-Process (Join-Path $tools 'Bin\AddonBuilder\AddonBuilder.exe') -ArgumentList @(
    "`"$(Join-Path $here 'testmod\AFLicTest')`"", "`"$(Join-Path $helper 'Addons')`"", '-clear', '-packonly', '-prefix=AFLicTest',
    "-project=`"$(Join-Path $here 'testmod')`"", "-temp=`"$temp\helper`"", "-toolsDirectory=`"$tools`""
) -RedirectStandardOutput (Join-Path $run 'addonbuilder_helper.log') -NoNewWindow -PassThru -Wait
if ($p.ExitCode -ne 0 -or -not (Test-Path (Join-Path $helper 'Addons\AFLicTest.pbo'))) { throw 'Could not build the helper mod.' }

# 3) The mission: Bohemia's stock Chernarus files, fresh storage each run.
$stock = Join-Path (Split-Path $repo -Parent) 'DayZ-Central-Economy\dayzOffline.chernarusplus'
if (-not (Test-Path $stock)) {
    git clone --depth 1 https://github.com/BohemiaInteractive/DayZ-Central-Economy.git (Join-Path (Split-Path $repo -Parent) 'DayZ-Central-Economy')
}
$mission = Join-Path $run 'AFLT.ChernarusPlus'
if (-not (Test-Path (Join-Path $mission 'db\globals.xml'))) {
    New-Item -ItemType Directory -Force $mission | Out-Null
    Copy-Item (Join-Path $stock '*') $mission -Recurse -Force
}
Get-ChildItem $mission -Directory -Filter 'storage_*' | Remove-Item -Recurse -Force -Confirm:$false
Remove-Item (Join-Path $prof 'AF_WeaponsPack_License.txt') -ErrorAction SilentlyContinue   # the helper writes it per -Cache

# 4) Run until the helper says DONE (or 10 minutes: loading takes ~4 on a laptop, then the report waits 160 s), then stop that server only.
$start = Get-Date
$mods = """-mod=$modDir;$helper"""
$server = Start-Process $exe -WorkingDirectory $dayz -PassThru -ArgumentList @(
    '-server', """-config=$here\serverDZ.cfg""", "-port=$Port", """-mission=$mission""", $mods,
    """-profiles=$prof""", "-afltcache=$Cache", '-doLogs', '-scriptDebug=true')
"server started, pid $($server.Id), cache '$Cache', port $Port"

function Read-Log {
    $log = Get-ChildItem $prof -Filter 'script_*.log' -ErrorAction SilentlyContinue |
        Where-Object LastWriteTime -gt $start | Sort-Object LastWriteTime | Select-Object -Last 1
    if (-not $log) { return '' }
    $fs = [IO.File]::Open($log.FullName, 'Open', 'Read', 'ReadWrite'); $sr = New-Object IO.StreamReader $fs
    $text = $sr.ReadToEnd(); $sr.Close(); $fs.Close()
    return $text
}

$text = ''; $deadline = $start.AddSeconds(600)
while ((Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 5
    $text = Read-Log
    if ($text -match '\[AFLT\] DONE') { break }
    if ($server.HasExited) { break }
}
if (-not $server.HasExited) { Stop-Process -Id $server.Id -Force }

"---- [AFLT] / [AF_Weapons] lines ----"
($text -split "`r?`n") | Where-Object { $_ -match '\[AFLT\]|\[AF_Weapons\]' }
"---- script errors ----"
($text -split "`r?`n") | Where-Object { $_ -match 'SCRIPT\s+\(E\)|Can''t compile|NULL pointer|error' } | Select-Object -First 40
if ($text -notmatch '\[AFLT\] DONE') { "NOT FINISHED: no '[AFLT] DONE' (see $prof for script/crash logs)" }
"---- saved licence file ----"
$f = Join-Path $prof 'AF_WeaponsPack_License.txt'
if (Test-Path $f) { Get-Content $f | ForEach-Object { if ($_.Length -gt 70) { $_.Substring(0, 70) + '...' } else { $_ } } } else { '(none)' }
