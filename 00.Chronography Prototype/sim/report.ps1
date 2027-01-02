# Reads every run in ..\BENCHMARKS.md into one history (benchmarks\history.csv and history.js)
# and opens benchmarks\report.html on it. stress.ps1 calls this after each run.
#   powershell -File sim\report.ps1 [-NoOpen]
param([switch]$NoOpen)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$out = Join-Path $root 'benchmarks'
New-Item -ItemType Directory -Force $out | Out-Null
$invariant = [Globalization.CultureInfo]::InvariantCulture

$versions = [ordered]@{}
$version = $null
foreach ($line in Get-Content (Join-Path $root 'BENCHMARKS.md') -Encoding UTF8) {
    if ($line -match '^## ([\d.]+), ([\d-]+(?: \d\d:\d\d)?), (.+)$') {
        $version = $Matches[1]
        # A version run twice counts as its last run.
        $versions[$version] = @{ v = $version; date = $Matches[2]; pc = $Matches[3]; rows = [Collections.ArrayList]@() }
        continue
    }
    if (-not $version) { continue }
    $rows = $versions[$version].rows
    $holds = $line -notmatch 'BUCKLES'
    function Add-Row($aspect, $scenario, $size, $metric, $value, $ok) {
        $null = $rows.Add([pscustomobject]@{ aspect = $aspect; scenario = $scenario; size = $size; metric = $metric
                value = [double]::Parse($value, $invariant); holds = $ok })
    }
    if ($line -match '^data;([^;]+);([^;]+);(\d+);([^;]+);([\d.]+)') {
        $limit = $Matches[4] -ne 'worst_ms' -or $Matches[1] -eq 'pathfinding' -or $Matches[1] -eq 'route cap' -or $Matches[1] -eq 'compare' -or [double]::Parse($Matches[5], $invariant) -le 33.3
        if ($Matches[4] -eq 'capped_s') { $limit = $false }
        Add-Row $Matches[1] $Matches[2] $Matches[3] $Matches[4] $Matches[5] $limit
    }
    elseif ($line -match '^core (\d+)(?:, (.+?))?: (.*)$') {
        $size = $Matches[1]; $scenario = $Matches[2]; $rest = $Matches[3]
        if (-not $scenario) { $scenario = 'open ground' }
        # The levels as written have the people they have, whatever the count.
        if ($scenario -match 'as written') { $size = '' }
        $scenario = $scenario.ToLower()
        if ($rest -match 'worst tick ([\d.]+) ms') { Add-Row 'everything together' $scenario $size 'worst_ms' $Matches[1] $holds }
        if ($rest -match 'build ([\d.]+) ms') { Add-Row 'everything together' $scenario $size 'build_ms' $Matches[1] $holds }
        if ($rest -match 'worst skip ([\d.]+) ms') { Add-Row 'everything together' $scenario $size 'skip_ms' $Matches[1] $holds }
    }
    elseif ($line -match '^viewer (\d+|as written), (.+?): average frame ([\d.]+) ms, 99th percentile ([\d.]+) ms, worst ([\d.]+) ms') {
        $size = $Matches[1]; $scenario = $Matches[2].ToLower(); $a = $Matches[3]; $p = $Matches[4]; $w = $Matches[5]
        if ($size -eq 'as written') { $size = '' }
        Add-Row 'window' $scenario $size 'avg_ms' $a $holds
        Add-Row 'window' $scenario $size 'p99_ms' $p $holds
        Add-Row 'window' $scenario $size 'frame_worst_ms' $w $holds
    }
}

$csv = foreach ($v in $versions.Values) {
    foreach ($r in $v.rows) {
        [pscustomobject]@{ version = $v.v; date = $v.date; aspect = $r.aspect; scenario = $r.scenario; size = $r.size
            metric = $r.metric; value = $r.value.ToString($invariant); holds = $r.holds }
    }
}
$csv | Export-Csv (Join-Path $out 'history.csv') -NoTypeInformation -Encoding UTF8

$stress = Get-Content (Join-Path $PSScriptRoot 'stress.ps1') -Raw
$caps = if ($stress -match 'param\(\[int\[\]\]\$Sizes = @\(([\d, ]+)\), \[int\[\]\]\$MapSizes = @\(([\d, ]+)\), \[int\[\]\]\$ViewerSizes = @\(([\d, ]+)\)') {
    @{ core = $Matches[1]; maps = $Matches[2]; window = $Matches[3] }
} else { @{} }
$data = @{ caps = $caps; versions = @($versions.Values | ForEach-Object {
            @{ v = $_.v; date = $_.date; pc = $_.pc; rows = @($_.rows | ForEach-Object {
                        , @($_.aspect, $_.scenario, "$($_.size)", $_.metric, $_.value, [int]$_.holds) }) } }) }
"window.HISTORY = $($data | ConvertTo-Json -Depth 6 -Compress);" | Set-Content (Join-Path $out 'history.js') -Encoding UTF8

# Runs made on another computer come as a table of their own, not through BENCHMARKS.md.
$other = Join-Path $out 'history-ME10.csv'
if (Test-Path $other) {
    $number = { param($text) [double]::Parse($text, $invariant) }
    $there = @{ versions = @(Import-Csv $other | Group-Object version | ForEach-Object {
                $first = $_.Group[0]
                @{ v = $first.version; date = $first.date; pc = $first.machine; rows = @($_.Group | ForEach-Object {
                            , @($_.aspect, $_.scenario, $_.size, $_.metric, (& $number $_.value), 1,
                                (& $number $_.min), (& $number $_.max)) }) } }) }
    "window.HISTORY_ME10 = $($there | ConvertTo-Json -Depth 6 -Compress);" | Set-Content (Join-Path $out 'history-ME10.js') -Encoding UTF8
}

if (-not $NoOpen) { Start-Process (Join-Path $out 'report.html') }
