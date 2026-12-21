param([string]$Compiler = "")

$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (-not $Compiler) {
        if (Test-Path '.toolchain/mingw64/bin/g++.exe') {
            $compilerPath = (Resolve-Path '.toolchain/mingw64/bin/g++.exe').Path
            # Use the 8.3 short path so MinGW doesn't trip on spaces in the toolchain prefix.
            $Compiler = (& cmd.exe /c "for %I in (`"$compilerPath`") do @echo %~sI").Trim()
        } else {
            $Compiler = 'g++'
        }
    }

    New-Item -ItemType Directory -Force build-direct | Out-Null

    $sources = @(
        Get-ChildItem src -Recurse -Filter *.cpp |
            Where-Object Name -ne 'main.cpp' |
            ForEach-Object FullName
    )
    $flags = @(
        '-no-canonical-prefixes',
        '-std=c++14',
        '-O2',
        '-Wall',
        '-Wextra',
        '-Wpedantic',
        '-Wconversion',
        '-Wshadow',
        '-Werror',
        '-Iinclude',
        '-Isrc',
        '-Itests'
    )

    $targets = @(
        @('ev_cli', 'src/main.cpp'),
        @('ev_tests', 'tests/tests.cpp'),
        @('ev_benchmark', 'benchmarks/benchmark.cpp')
    )

    foreach ($target in $targets) {
        & $Compiler @flags @sources $target[1] -o "build-direct/$($target[0]).exe"
        if ($LASTEXITCODE -ne 0) {
            throw "Build failed for $($target[0]) (requires a C++14-capable compiler)."
        }
    }
} finally {
    Pop-Location
}
