# Test von CMPL mit CPLEX unter Windows (Windows PowerShell 5.1), Ergebnis in Ergebnis.txt
param([string]$Cplex = '', [string]$Solver = 'cplex', [switch]$NoAsk)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$cmpl = Join-Path $root 'cmpl\bin\cmpl.exe'
$utf8 = New-Object System.Text.UTF8Encoding $false

function Find-Cplex {
    $dirs = @()
    foreach ($e in Get-ChildItem Env:) { if ($e.Name -like 'CPLEX_STUDIO_DIR*') { $dirs += $e.Value } }
    foreach ($p in $env:ProgramFiles, ${env:ProgramFiles(x86)}, 'C:', 'C:\IBM', "$env:LOCALAPPDATA\Programs", $env:USERPROFILE) {
        if ($p) { foreach ($s in '', '\IBM\ILOG', '\IBM', '\ILOG') {
            $dirs += Get-ChildItem -Path "$p$s\CPLEX*" -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending | ForEach-Object { $_.FullName }
        } }
    }
    foreach ($d in $dirs) {
        $f = Get-ChildItem -Path "$d\cplex\bin\*\cplex.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($f) { return $f.FullName }
    }
    $c = Get-Command cplex.exe -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($c) { return $c.Source }
    return ''
}

# startet ein Programm: Exit-Code (oder "Zeitlimit") und Ausgabe
function Start-Program([string]$exe, [string]$arguments, [string]$dir, [hashtable]$vars, [int]$seconds, [string]$stdin = '') {
    $i = New-Object System.Diagnostics.ProcessStartInfo
    $i.FileName = $exe; $i.Arguments = $arguments; $i.WorkingDirectory = $dir
    $i.UseShellExecute = $false; $i.CreateNoWindow = $true
    $i.RedirectStandardInput = $true; $i.RedirectStandardOutput = $true; $i.RedirectStandardError = $true
    foreach ($k in $vars.Keys) { $i.EnvironmentVariables[$k] = $vars[$k] }
    $p = [System.Diagnostics.Process]::Start($i)
    $o = $p.StandardOutput.ReadToEndAsync(); $e = $p.StandardError.ReadToEndAsync()
    if ($stdin) { $p.StandardInput.WriteLine($stdin) }
    $p.StandardInput.Close()
    $code = 'Zeitlimit'
    if ($p.WaitForExit($seconds * 1000)) { $code = $p.ExitCode }
    else { & "$env:SystemRoot\System32\taskkill.exe" /T /F /PID $p.Id 2>&1 | Out-Null }
    [void]$o.Wait(5000); [void]$e.Wait(5000)
    $text = ''; if ($o.IsCompleted) { $text += $o.Result }; if ($e.IsCompleted) { $text += $e.Result }
    return @{ Code = $code; Text = $text }
}

if ($root -match '[^ -~]') {
    $m = "Der Pfad dieses Ordners enthaelt Umlaute oder Sonderzeichen: $root`r`nBitte den Ordner z. B. nach C:\CPLEX-Test verschieben und den Test dort starten."
    if ($NoAsk) { throw $m }
    Write-Host $m; exit 1
}

$lines = New-Object System.Collections.ArrayList
function Out([string]$t) { [void]$lines.Add($t.Replace($env:USERPROFILE, '%USERPROFILE%')) }

if (-not $Cplex -and $Solver -eq 'cplex') { $Cplex = Find-Cplex }
while ($Solver -eq 'cplex' -and -not ($Cplex -and (Test-Path -LiteralPath $Cplex -PathType Leaf))) {
    if ($NoAsk) { throw 'cplex.exe nicht gefunden' }
    Write-Host 'cplex.exe wurde nicht gefunden. Sie liegt meist in ...\CPLEX_Studio...\cplex\bin\x64_win64.'
    $Cplex = (Read-Host 'Pfad von cplex.exe (Datei oder Ordner, auch per Ziehen ins Fenster)').Trim().Trim('"')
    if ($Cplex -and (Test-Path -LiteralPath $Cplex -PathType Container)) { $Cplex = Join-Path $Cplex 'cplex.exe' }
}

$work = Join-Path $root 'arbeit'
if (Test-Path -LiteralPath $work) { Remove-Item -LiteralPath $work -Recurse -Force }
Copy-Item -LiteralPath (Join-Path $root 'modelle') -Destination $work -Recurse
$solvers = Join-Path $root 'solvers.txt'
$s = "HIGHS $root\cmpl\Thirdparty\Highs\highs.exe`r`n"
if ($Cplex) { $s += "CPLEX $Cplex`r`n" }
[IO.File]::WriteAllText($solvers, $s, [Text.Encoding]::Default)     # cmpl liest Pfade in der ANSI-Codepage von Windows

Out "CPLEX-Test fuer CMPL, $(Get-Date -Format 'yyyy-MM-dd HH:mm')"
Out "Windows: $([Environment]::OSVersion.Version), PowerShell $($PSVersionTable.PSVersion)"
$v = Start-Program $cmpl '-v' $work @{} 30
Out "CMPL: $(($v.Text -split "`n" | Where-Object { $_ -match 'version' } | Select-Object -First 1))".Trim()
if ($Cplex) {
    Out "CPLEX: $Cplex"
    $v = Start-Program $Cplex '-c quit' $work @{} 60
    foreach ($l in ($v.Text -split "`n" | Where-Object { $_ -match 'Optimizer|Community|Error|licen' } | Select-Object -First 4)) { Out "  $($l.Trim())" }
}
Out ''

$cases = [IO.File]::ReadAllText((Join-Path $root 'faelle.json'), $utf8) | ConvertFrom-Json
$n = 0; $failed = 0; $details = New-Object System.Collections.ArrayList
$watch = [Diagnostics.Stopwatch]::StartNew()
foreach ($c in $cases) {
    $n++
    Write-Progress -Activity 'CMPL mit CPLEX' -Status "$n von $($cases.Count): $($c.name)" -PercentComplete (100 * $n / $cases.Count)
    $vars = @{ CMPL_SOLVERS = $solvers }
    $sol = Join-Path $work 'ergebnis.json'
    if (Test-Path -LiteralPath $sol) { Remove-Item -LiteralPath $sol }
    $why = @()
    $tmp = Join-Path $work $(if ($c.temp) { $c.temp } else { 'tmp' })
    [void](New-Item -ItemType Directory -Force -Path $tmp)
    $vars['TMP'] = $tmp; $vars['TEMP'] = $tmp
    $r = @{ Code = ''; Text = '' }
    try {
        $r = Start-Program $cmpl "$($c.file) -solver $Solver -solution ergebnis.json -silent $($c.args)" $work $vars 60
        $j = $null
        if (Test-Path -LiteralPath $sol) { $j = [IO.File]::ReadAllText($sol, $utf8) | ConvertFrom-Json }
        $all = @(); if ($j) { $all = @($j.solutions | Where-Object { $_ }) }
        if ($r.Code -eq 'Zeitlimit') { $why += 'Zeitlimit von 60 Sekunden' }
        if ($c.text -and -not $r.Text.Contains($c.text)) { $why += "Meldung '$($c.text)' fehlt" }
        if ($c.noSolution -and (-not $j -or $all.Count -gt 0)) { $why += 'erwartet: keine Loesung' }
        if ($null -ne $c.objective) {
            if ($all.Count -eq 0) { $why += "keine Loesung, erwartet $($c.objective)" }
            else {
                $z = [double]$all[0].objectiveValue
                if ([Math]::Abs($z - $c.objective) -gt 1e-4 * (1 + [Math]::Abs($c.objective))) { $why += "Zielwert $z, erwartet $($c.objective)" }
                foreach ($e in $all[0].constraints) { if ($null -eq $e.activity -or [Math]::Abs($e.activity) -gt 1e100) { $why += "Wert von $($e.name): $($e.activity)" } }
            }
        }
        if ($all.Count -lt $c.minSolutions) { $why += "$($all.Count) Loesungen, erwartet mindestens $($c.minSolutions)" }
        foreach ($p in $c.values.PSObject.Properties) {
            $e = $null; if ($all.Count) { $e = $all[0].constraints | Where-Object { $_.name -eq $p.Name } | Select-Object -First 1 }
            if (-not $e -or [Math]::Abs($e.activity - $p.Value) -gt 1e-4) { $why += "Wert von $($p.Name): $($e.activity), erwartet $($p.Value)" }
        }
        $left = @(Get-ChildItem -LiteralPath $tmp -Force).Count
        if ($left) { $why += "$left temporaere Dateien uebrig"; Get-ChildItem -LiteralPath $tmp -Force | Remove-Item -Recurse -Force -ErrorAction SilentlyContinue }
    } catch { $why += "Fehler im Test: $($_.Exception.Message)" }
    if ($why.Count) {
        $failed++
        [void]$details.Add("### $($c.name): $($c.file) $($c.args)")
        foreach ($w in $why) { [void]$details.Add("  $w") }
        $t = $r.Text.Trim(); if ($t.Length -gt 3000) { $t = $t.Substring(0, 3000) + ' ...' }
        [void]$details.Add("  Exit-Code $($r.Code), Ausgabe:"); [void]$details.Add($t); [void]$details.Add('')
    }
}
Write-Progress -Activity 'CMPL mit CPLEX' -Completed
if ($Cplex) {
    # wie CMPL ohne kurzen Pfad: CPLEX startet im Ordner mit Umlaut und bekommt nur die Dateinamen
    $n++
    $d = Join-Path $work ('direkt ' + [char]0xFC)
    [void](New-Item -ItemType Directory -Force -Path $d)
    [IO.File]::WriteAllText((Join-Path $d 'i.lp'), "Maximize`r`n obj: x`r`nSubject To`r`n c: 2 x <= 7`r`nEnd`r`n")
    [IO.File]::WriteAllText((Join-Path $d 'i.cmd'), "read i.lp`r`noptimize`r`nwrite i.sol`r`n")
    $r = Start-Program $Cplex '-f i.cmd' $d @{} 60
    if (-not (Test-Path -LiteralPath (Join-Path $d 'i.sol'))) {
        $failed++
        [void]$details.Add('### CPLEX im Ordner mit Umlaut, ohne CMPL'); [void]$details.Add("  Exit-Code $($r.Code), Ausgabe:"); [void]$details.Add($r.Text.Trim())
    }
}
$sum = "$($n - $failed) von $n Tests bestanden, $failed abweichend ($([int]$watch.Elapsed.TotalSeconds) Sekunden)"
Out $sum; Out ''
foreach ($d in $details) { Out $d }
$result = Join-Path $root 'Ergebnis.txt'
[IO.File]::WriteAllText($result, ($lines -join "`r`n") + "`r`n", (New-Object System.Text.UTF8Encoding $true))
Write-Host ''
Write-Host $sum
Write-Host "Ergebnis: $result"
Write-Host 'Bitte diese Datei im Projekt hochladen.'
