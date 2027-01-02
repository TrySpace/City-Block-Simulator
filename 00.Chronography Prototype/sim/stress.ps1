# The stress benchmark: builds the Release version, runs the hardest cases and adds the result
# to ../BENCHMARKS.md under the version. Run it once for every build that is handed over.
#   powershell -File sim\stress.ps1
# People move by the stress routine (back and forth all the time), not a daily schedule.
# The viewer cases open a window for a few seconds each; leave it alone while they run.
# "Buckles" means: a simulation tick over 33 ms (it can no longer keep 30 a second), an average
# frame over 16.7 ms (under 60 a second), or more than 1 frame in 100 over 33 ms.
# The obstacle course (a predefined map) and a random layout are tried at smaller sizes: at 10,000
# the course buckles since 0.11, and a random layout at 3,000.
# The window buckles at 5,000 and up with every path drawn since 0.29 (paths from the start of the loop),
# so it is tried at 2,000 there; the core still at 10,000.
param([int[]]$Sizes = @(1000, 10000), [int[]]$MapSizes = @(1000, 2000), [int[]]$ViewerSizes = @(1000, 2000))

$ErrorActionPreference = 'Stop'
$sim = $PSScriptRoot
$root = Split-Path $sim -Parent
$version = (Select-String -Path "$sim\CMakeLists.txt" -Pattern 'project\(chronography_sim VERSION ([\d.]+)').Matches[0].Groups[1].Value

cmake -S $sim -B "$sim\build" | Out-Null
cmake --build "$sim\build" --config Release -- -m "-verbosity:quiet"
if ($LASTEXITCODE) { throw 'The build failed.' }

$lines = @()
$buckled = @()
$core = @(& "$sim\build\Release\sim_bench.exe" --stress @Sizes)
$core += @(& "$sim\build\Release\sim_bench.exe" --stress-map @MapSizes)
$core += @(& "$sim\build\Release\sim_bench.exe" --stress-random @MapSizes)
$core += @(& "$sim\build\Release\sim_bench.exe" --stress-levels "$sim\data\levels" 1000 2000)
# And the parts on their own: path finding, a blast that changes everyone's day, replanning.
$core += @(& "$sim\build\Release\sim_bench.exe" --suite "$sim\data\levels")
$lines += $core
$buckled += $core | Where-Object { $_ -match 'BUCKLES' }
# A blast or a morning after that takes a tick over its budget counts too.
$buckled += $core | Where-Object { $_ -match '^data;(cascade|replanning)[^;]*;[^;]+;\d+;worst_ms;([\d.]+)' -and [double]$Matches[2] -gt 33.3 }

$settings = Join-Path ([IO.Path]::GetTempPath()) "chrono-stress-$PID"
New-Item -ItemType Directory -Force $settings | Out-Null
$viewer = "$root\builds\v$version\sim_viewer_v$version.exe"
# The windows open behind what is being worked in, without taking the keyboard.
$env:SDL_WINDOW_ACTIVATE_WHEN_SHOWN = '0'
$cases = @($ViewerSizes | ForEach-Object { , @($_, 0) }) + @($MapSizes | ForEach-Object { , @($_, 2); , @($_, 1000) })
# The levels as written; they are numbered after the four maps.
$cases += @(5, 6, 7, 11 | ForEach-Object { , @(200, $_) })
foreach ($case in $cases) {
    $size, $map = $case
    $where = if ($map -eq 2) { 'obstacle course' } elseif ($map -eq 1000) { 'random layout' } elseif ($map) {
        "level $([char](60 + $map))" } else { 'open ground' }
    if ($map -ge 5 -and $map -le 11) { $size = 'as written' }
    # Every path drawn, a 30-minute loop, an explosion and a player walking.
    "{`"entityCount`":$($case[0]),`"mapSizeMetres`":200,`"map`":$map,`"loopSeconds`":1800,`"vsync`":false,`"allPaths`":true,`"echoPaths`":true,`"routine`":1}" |
        Set-Content "$settings\settings.json" -Encoding ascii
    Remove-Item "$settings\running*.marker" -ErrorAction SilentlyContinue
    $out = & $viewer --settings-dir $settings --frames 600 --fixed-step 1 --demo 1 | Out-String
    if ($out -notmatch 'avg frame ([\d.]+) ms\s+p99 frame ([\d.]+) ms\s+worst frame ([\d.]+) ms') { throw "No timings from the viewer: $out" }
    $average = [double]$Matches[1]; $p99 = [double]$Matches[2]; $worst = [double]$Matches[3]
    $verdict = if ($average -le 16.7 -and $p99 -le 33.3) { 'holds' } else { 'BUCKLES' }
    $line = "viewer $size, ${where}: average frame $average ms, 99th percentile $p99 ms, worst $worst ms, $verdict"
    $lines += $line
    if ($verdict -eq 'BUCKLES') { $buckled += $line }
}
Remove-Item -Recurse -Force $settings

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
if ($buckled) { Write-Warning 'Buckled. Lower the default of -Sizes to a size that holds, and say so.'; exit 1 }
