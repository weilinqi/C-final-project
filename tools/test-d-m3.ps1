param([string]$Compiler = 'g++')

$ErrorActionPreference = 'Stop'
$projectPath = Split-Path -Parent $PSScriptRoot
$compilerCommand = Get-Command $Compiler -ErrorAction SilentlyContinue
if ($null -eq $compilerCommand) {
    $Compiler = 'C:\msys64-codex\ucrt64\bin\g++.exe'
    if (-not (Test-Path -LiteralPath $Compiler)) {
        throw 'GCC is unavailable. Pass -Compiler with a C++17 compiler path.'
    }
} else {
    $Compiler = $compilerCommand.Source
}
$env:Path = (Split-Path -Parent $Compiler) + ';' + $env:Path

$buildPath = Join-Path $projectPath 'build\d-m3-tests'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$includePath = Join-Path $projectPath 'include'
$testExecutable = Join-Path $buildPath 'd-m3-tests.exe'
$flags = @('-std=c++17', '-Wall', '-Wextra', '-Wpedantic', '-g', '-I', $includePath)

& $Compiler @flags `
    (Join-Path $projectPath 'src\list.cpp') `
    (Join-Path $projectPath 'src\service_stat.cpp') `
    (Join-Path $projectPath 'src\chart.cpp') `
    (Join-Path $projectPath 'tests\d-m3.cpp') '-o' $testExecutable
if ($LASTEXITCODE -ne 0) { throw "D M3 test compilation failed with exit $LASTEXITCODE using $Compiler" }

& $testExecutable (Join-Path $buildPath 'out')
if ($LASTEXITCODE -ne 0) { throw 'D M3 regression checks failed.' }
