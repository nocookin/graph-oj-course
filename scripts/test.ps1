param(
    [string]$Compiler = 'g++',
    [string[]]$CompilerFlags = @()
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root '.build'
$null = New-Item -ItemType Directory -Force -Path $build

$sources = @(
    (Join-Path $root 'src/graph_queries.cpp')
    (Join-Path $root 'src/general_matching.cpp')
    (Join-Path $root 'src/coloring_planarity.cpp')
)
$flags = @('-std=c++17', '-O2', '-Wall', '-Wextra', '-pedantic', '-I', (Join-Path $root 'include')) + $CompilerFlags
$tests = Join-Path $build 'test_graph.exe'
$cli = Join-Path $build 'graph_cli.exe'

& $Compiler @flags @sources (Join-Path $root 'tests/test_graph.cpp') -o $tests
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $Compiler @flags @sources (Join-Path $root 'examples/graph_cli.cpp') -o $cli
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $tests
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

foreach ($sample in @(@{ Stem = 'weighted'; Command = 'dijkstra' }, @{ Stem = 'flow'; Command = 'flow' })) {
    $inputFile = Join-Path $root ('examples/' + $sample.Stem + '.in')
    $outputFile = Join-Path $root ('examples/' + $sample.Stem + '.out')
    $actual = @(Get-Content -LiteralPath $inputFile | & $cli $sample.Command)
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    $expected = @(Get-Content -LiteralPath $outputFile)
    if (($actual -join "`n") -cne ($expected -join "`n")) {
        throw "Unexpected output for $($sample.Stem): $($actual -join ' / ')"
    }
}

'Both CLI examples passed.'
