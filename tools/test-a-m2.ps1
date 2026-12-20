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

$buildPath = Join-Path $projectPath 'build\a-m2-tests'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$includePath = Join-Path $projectPath 'include'
$mainObject = Join-Path $buildPath 'main-test.o'
$testExecutable = Join-Path $buildPath 'a-m2-tests.exe'
$flags = @('-std=c++17', '-Wall', '-Wextra', '-Wpedantic', '-g', '-I', $includePath)

# Build the real A entry point with the B/C test doubles.
& $Compiler @flags '-Dmain=scoreMain' '-c' (Join-Path $projectPath 'src\main.cpp') '-o' $mainObject
if ($LASTEXITCODE -ne 0) { throw "Main compilation failed with exit $LASTEXITCODE using $Compiler" }
& $Compiler @flags (Join-Path $projectPath 'src\list.cpp') `
    (Join-Path $projectPath 'src\ui_input.cpp') `
    (Join-Path $projectPath 'tests\a-m2.cpp') $mainObject '-o' $testExecutable
if ($LASTEXITCODE -ne 0) { throw 'Test compilation failed.' }

& $testExecutable
if ($LASTEXITCODE -ne 0) { throw 'A M2 regression checks failed.' }
