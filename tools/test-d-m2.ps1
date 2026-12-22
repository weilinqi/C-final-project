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

$buildPath = Join-Path $projectPath 'build\d-m2-tests'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$includePath = Join-Path $projectPath 'include'
$testExecutable = Join-Path $buildPath 'd-m2-tests.exe'
$flags = @('-std=c++17', '-Wall', '-Wextra', '-Wpedantic', '-g', '-I', $includePath)

& $Compiler @flags `
    (Join-Path $projectPath 'src\list.cpp') `
    (Join-Path $projectPath 'src\service_stat.cpp') `
    (Join-Path $projectPath 'tests\d-m2.cpp') '-o' $testExecutable
if ($LASTEXITCODE -ne 0) { throw "D M2 test compilation failed with exit $LASTEXITCODE using $Compiler" }

& $testExecutable
if ($LASTEXITCODE -ne 0) { throw 'D M2 regression checks failed.' }
