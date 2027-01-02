# The stress benchmark: builds the Release version, runs the cases and adds the result to
# ../BENCHMARKS.md under the version.
#   powershell -File sim\stress.ps1           the full run, about 19 minutes: every fifth version
#   powershell -File sim\stress.ps1 -Short    the key numbers at 1,000, a minute or two: every other
#                                             build; run the full one if they are clearly slower
# Whether a loop replays exactly is the tests' business (sim_tests), headless and at full speed.
# What runs here at normal speed does so to measure the CPU use of normal play, which a faster
# run cannot.
# People move by the stress routine (back and forth all the time), not a daily schedule.
# The viewer cases open a window for a few seconds each, showing only the map under a label that
# says a benchmark is running; leave it alone. Runs with the side panels are placed off screen.
# "Buckles" means: a simulation tick over 33 ms (it can no longer keep 30 a second), an average
# frame over 16.7 ms (under 60 a second), or more than 1 frame in 100 over 33 ms.
# The obstacle course (a predefined map) and a random layout are tried at smaller sizes: at 10,000
# the course buckles since 0.11, and a random layout at 3,000.
# The window buckles at 5,000 and up with every path drawn since 0.29 (paths from the start of the loop),
# so it is tried at 2,000 there; the core still at 10,000.
param([int[]]$Sizes = @(1000, 2000, 3000, 5000, 10000), [int[]]$MapSizes = @(1000, 2000, 3000, 5000, 10000),
    [int[]]$ViewerSizes = @(1000, 2000), [int]$CapSeconds = 300, [switch]$Short)

$ErrorActionPreference = 'Stop'
$sim = $PSScriptRoot
$root = Split-Path $sim -Parent
$version = (Select-String -Path "$sim\CMakeLists.txt" -Pattern 'project\(chronography_sim VERSION ([\d.]+)').Matches[0].Groups[1].Value

# How long building and each part of the run take, kept apart from how the game does.
$times = @()
$whole = [Diagnostics.Stopwatch]::StartNew()
function Add-Time($aspect, $part, $seconds) {
    $script:times += [string]::Format([Globalization.CultureInfo]::InvariantCulture, 'data;{0};{1};0;seconds;{2:0.0}', $aspect, $part, $seconds)
}
function Measure-Part($part, [scriptblock]$do) {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    & $do
    Add-Time 'duration' $part $watch.Elapsed.TotalSeconds
}
function Invoke-Build([string[]]$more) {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    cmake --build "$sim\build" --config Release @more -- -m "-verbosity:quiet" | Out-Host
    if ($LASTEXITCODE) { throw 'The build failed.' }
    $watch.Elapsed.TotalSeconds
}

cmake -S $sim -B "$sim\build" | Out-Null
if (-not $Short) { Add-Time 'build' 'clean' (Invoke-Build @('--clean-first')) }
else { $null = Invoke-Build @() }
# A usual rebuild: one file of the core and the viewer's one changed.
foreach ($file in "$sim\core\src\simulation.cpp", "$sim\viewer\main.cpp") { (Get-Item $file).LastWriteTime = Get-Date }
Add-Time 'build' 'rebuild' (Invoke-Build @())

$lines = @()
$buckled = @()
if ($Short) { $ViewerSizes = @(1000) }
# One process to a size, stopped if it takes longer than the cap: recorded, and the run goes on.
function Invoke-Capped([string]$flag, [string]$scenario, [int]$size) {
    $out = Join-Path ([IO.Path]::GetTempPath()) "chrono-core-$PID.txt"
    $run = Start-Process "$sim\build\Release\sim_bench.exe" -ArgumentList $flag, $size -RedirectStandardOutput $out -NoNewWindow -PassThru
    $late = -not $run.WaitForExit($CapSeconds * 1000)
    if ($late) { $run.Kill(); $run.WaitForExit() }
    Get-Content $out
    Remove-Item $out
    if ($late) {
        "data;everything together;$scenario;$size;capped_s;$CapSeconds"
        "$scenario ${size}: stopped after $CapSeconds s, BUCKLES"
    }
}
$core = @()
if (-not $Short) {
    $core += Measure-Part 'core' { foreach ($n in $Sizes) { Invoke-Capped '--stress' 'open ground' $n } }
    $core += Measure-Part 'maps' { foreach ($n in $MapSizes) { Invoke-Capped '--stress-map' 'obstacle course' $n } }
    $core += Measure-Part 'random' { foreach ($n in $MapSizes) { Invoke-Capped '--stress-random' 'random layout' $n } }
    $core += Measure-Part 'levels' { & "$sim\build\Release\sim_bench.exe" --stress-levels "$sim\data\levels" 1000 2000 }
    # And the parts on their own: path finding, a blast that changes everyone's day, replanning.
    $core += Measure-Part 'suite' { & "$sim\build\Release\sim_bench.exe" --suite "$sim\data\levels" }
}
$lines += $core
$buckled += $core | Where-Object { $_ -match 'BUCKLES' }
# A blast or a morning after that takes a tick over its budget counts too.
$buckled += $core | Where-Object { $_ -match '^data;(cascade|replanning)[^;]*;[^;]+;\d+;worst_ms;([\d.]+)' -and [double]$Matches[2] -gt 33.3 }

$settings = Join-Path ([IO.Path]::GetTempPath()) "chrono-stress-$PID"
New-Item -ItemType Directory -Force $settings | Out-Null
$viewer = "$root\builds\v$version\sim_viewer_v$version.exe"
# The windows open behind what is being worked in, without taking the keyboard.
$env:SDL_WINDOW_ACTIVATE_WHEN_SHOWN = '0'
# Only crowds: what is wanted of a window is that it stays responsive with many.
$cases = @(2000, 5000 | ForEach-Object { , @($_, 0); , @($_, 2); , @($_, 1000) })
if ($Short) { $cases = @() }
$windows = [Diagnostics.Stopwatch]::StartNew()
foreach ($case in $cases) {
    $size, $map = $case
    $where = if ($map -eq 2) { 'obstacle course' } elseif ($map -eq 1000) { 'random layout' } elseif ($map) {
        "level $([char](60 + $map))" } else { 'open ground' }
    # Every path drawn, a 30-minute loop, an explosion and a player walking.
    "{`"entityCount`":$($case[0]),`"mapSizeMetres`":200,`"map`":$map,`"loopSeconds`":1800,`"vsync`":false,`"allPaths`":true,`"echoPaths`":true,`"routine`":1}" |
        Set-Content "$settings\settings.json" -Encoding ascii
    Remove-Item "$settings\running*.marker" -ErrorAction SilentlyContinue
    $out = & $viewer --settings-dir $settings --frames 600 --fixed-step 1 --demo 1 --map-only 1 | Out-String
    if ($out -notmatch 'avg frame ([\d.]+) ms\s+p99 frame ([\d.]+) ms\s+worst frame ([\d.]+) ms') { throw "No timings from the viewer: $out" }
    $average = [double]$Matches[1]; $p99 = [double]$Matches[2]; $worst = [double]$Matches[3]
    $verdict = if ($average -le 16.7 -and $p99 -le 33.3) { 'holds' } else { 'BUCKLES' }
    $line = "viewer $size, ${where}: average frame $average ms, 99th percentile $p99 ms, worst $worst ms, $verdict"
    $lines += $line
    if ($verdict -eq 'BUCKLES') { $buckled += $line }
}
# The same map, people and commands without a window, with the map only, and with the panels:
# as fast as it goes for the time a tick or frame takes, and at normal speed for the CPU.
function Invoke-Viewer([string[]]$more) {
    Remove-Item "$settings\running*.marker" -ErrorAction SilentlyContinue
    $out = & $viewer --settings-dir $settings @more | Out-String
    if ($out -notmatch 'avg frame ([\d.]+) ms\s+p99 frame [\d.]+ ms\s+worst frame ([\d.]+) ms') { throw "No timings from the viewer: $out" }
    $found = @{ avg = [double]$Matches[1]; worst = [double]$Matches[2] }
    if ($out -notmatch 'max tick ([\d.]+) ms') { throw "No tick times from the viewer: $out" }
    $found.tick = [double]$Matches[1]
    if ($out -notmatch 'cpu avg ([\d.]+) max ([\d.]+)\s+cores (\d+)\s+memory ([\d.]+) MB') { throw "No CPU use from the viewer: $out" }
    $found.cpu = [double]$Matches[1]; $found.cpuMax = [double]$Matches[2]; $found.cores = [int]$Matches[3]; $found.memory = [double]$Matches[4]
    $found
}
function Format-Data($aspect, $scenario, $size, $values) {
    foreach ($metric in $values.Keys) {
        [string]::Format([Globalization.CultureInfo]::InvariantCulture, 'data;{0};{1};{2};{3};{4:0.000}',
            $aspect, $scenario, $size, $metric, $values[$metric])
    }
}
# One big blast at normal speed on the same map at the same moment every run, without a window
# and with the map only.
$bomb = '{"entityCount":1000,"mapSizeMetres":200,"map":1000,"loopSeconds":1800,"vsync":false,"allPaths":true,"echoPaths":true,"routine":1}'
if (-not $Short) { Add-Time 'duration' 'windows' $windows.Elapsed.TotalSeconds }
$bomb | Set-Content "$settings\bomb.json" -Encoding ascii
$part = [Diagnostics.Stopwatch]::StartNew()
$lines += @(& "$sim\build\Release\sim_bench.exe" --big-bomb "$settings\bomb.json")
Copy-Item "$settings\bomb.json" "$settings\settings.json" -Force
Remove-Item "$settings\running*.marker" -ErrorAction SilentlyContinue
$run = Invoke-Viewer @('--frames', '1800', '--paced', '1', '--map-only', '1', '--demo', '2')
$lines += @(Format-Data 'big bomb' 'map only' 1000 ([ordered]@{ tick_worst_ms = $run.tick; frame_worst_ms = $run.worst
            cpu_avg_core = $run.cpu; cpu_max_core = $run.cpuMax }))
Add-Time 'duration' 'big bomb' $part.Elapsed.TotalSeconds
$part.Restart()
foreach ($size in $ViewerSizes) {
    "{`"entityCount`":$size,`"mapSizeMetres`":200,`"map`":1000,`"loopSeconds`":1800,`"vsync`":false,`"allPaths`":true,`"echoPaths`":true,`"routine`":1}" |
        Set-Content "$settings\settings.json" -Encoding ascii
    # Twice over: the settings are written back by the viewer, so they are kept for both.
    Copy-Item "$settings\settings.json" "$settings\compare.json" -Force
    $lines += @(& "$sim\build\Release\sim_bench.exe" --headless "$settings\compare.json")
    if ($Short) { continue }  # the headless numbers are enough
    foreach ($mode in @(@{ name = 'map only'; flag = '--map-only' }, @{ name = 'with panels'; flag = '--panels-hidden' })) {
        Copy-Item "$settings\compare.json" "$settings\settings.json" -Force
        $fast = Invoke-Viewer @('--demo', '1', '--frames', '600', '--fixed-step', '1', $mode.flag, '1')
        Copy-Item "$settings\compare.json" "$settings\settings.json" -Force
        $paced = Invoke-Viewer @('--demo', '1', '--frames', '1200', '--paced', '1', $mode.flag, '1')
        $values = [ordered]@{ avg_ms = $fast.avg; worst_ms = $fast.worst; memory_mb = $paced.memory
            cpu_avg_core = $paced.cpu; cpu_max_core = $paced.cpuMax
            cpu_avg_all = $paced.cpu / $paced.cores; cpu_max_all = $paced.cpuMax / $paced.cores }
        $lines += @(Format-Data 'compare' $mode.name $size $values)
    }
    # Skipping about the timeline in a window with the map only.
    Copy-Item "$settings\compare.json" "$settings\settings.json" -Force
    Remove-Item "$settings\running*.marker" -ErrorAction SilentlyContinue
    $out = & $viewer --settings-dir $settings --demo 1 --frames 1100 --fixed-step 1 --map-only 1 --skip-sweep 1 | Out-String
    if ($out -notmatch 'avg skip ([\d.]+) ms\s+worst skip ([\d.]+) ms') { throw "No skip times from the viewer: $out" }
    $lines += @(Format-Data 'skip' 'map view' $size ([ordered]@{ skip_avg_ms = [double]$Matches[1]; skip_worst_ms = [double]$Matches[2] }))
}
Remove-Item -Recurse -Force $settings
Add-Time 'duration' 'headless' $part.Elapsed.TotalSeconds
Add-Time 'duration' 'total' $whole.Elapsed.TotalSeconds
$lines += $times

$file = "$root\BENCHMARKS.md"
if (-not (Test-Path $file)) {
    "# Stress benchmark`nOne entry per build, newest last, from ``sim/stress.ps1`` (which says what is run and what buckling means)." |
        Set-Content $file -Encoding utf8
}
$pc = (Get-CimInstance Win32_Processor).Name.Trim()
$entry = @('', "## $version, $(Get-Date -Format "yyyy-MM-dd HH:mm"), $pc", '```') + $lines + '```'
Add-Content $file $entry -Encoding utf8
$lines
# Every run so far, drawn, in a window of its own.
& "$sim\report.ps1"
if ($buckled) { Write-Warning "Over budget in $($buckled.Count) lines; at the large sizes that is expected, at 1,000 it is not." }
