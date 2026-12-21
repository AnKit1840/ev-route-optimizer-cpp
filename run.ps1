param(
    [ValidateSet('cli', 'tests', 'benchmark')]
    [string]$Target = 'cli',
    [string]$BenchmarkOutput = 'benchmarks/results.csv'
)

$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
$previousPath = $env:PATH
try {
    if (Test-Path '.toolchain/mingw64/bin') {
        $env:PATH = (Join-Path $PSScriptRoot '.toolchain/mingw64/bin') + ';' + $env:PATH
    }

    $binary = @{
        cli = 'ev_cli'
        tests = 'ev_tests'
        benchmark = 'ev_benchmark'
    }[$Target]

    if ($Target -eq 'benchmark') {
        & "./build-direct/$binary.exe" $BenchmarkOutput
    } elseif ($MyInvocation.ExpectingInput) {
        $input | & "./build-direct/$binary.exe"
    } else {
        & "./build-direct/$binary.exe"
    }

    if ($LASTEXITCODE -ne 0) {
        throw "$binary exited with code $LASTEXITCODE"
    }
} finally {
    $env:PATH = $previousPath
    Pop-Location
}
