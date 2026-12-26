param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
    [string]$Compiler = 'g++',
    [switch]$StaticRuntime,
    [switch]$Run
)

$ErrorActionPreference = 'Stop'
$projectPath = Split-Path -Parent $PSScriptRoot
$command = Get-Command $Compiler -ErrorAction SilentlyContinue
if ($null -ne $command) {
    $Compiler = $command.Source
} else {
    $Compiler = 'C:\msys64-codex\ucrt64\bin\g++.exe'
    if (-not (Test-Path -LiteralPath $Compiler)) { throw 'Pass -Compiler with a GCC executable path.' }
}
$originalPath = $env:Path
$env:Path = (Split-Path -Parent $Compiler) + ';' + $env:Path
$buildPath = Join-Path $projectPath ('build\' + $Configuration.ToLowerInvariant())
$executable = Join-Path $buildPath 'score.exe'
$temporaryExecutable = Join-Path $buildPath ('score-' + [Guid]::NewGuid().ToString('N') + '.exe')

try {
    New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
    $sources = @('list', 'fileio', 'service_query', 'service_stat', 'ui_input', 'ui_menu', 'main') |
        ForEach-Object { Join-Path $projectPath ('src\' + $_ + '.cpp') }
    foreach ($source in $sources) {
        if (-not (Test-Path -LiteralPath $source)) { throw "Required source missing: $source" }
    }
    $chartSource = Join-Path $projectPath 'src\chart.cpp'
    if (Test-Path -LiteralPath $chartSource) {
        $sources += $chartSource
    } else {
        Write-Output 'Chart source pending; building the current stage sources.'
    }

    $compilerArguments = @('-std=c++17', '-Wall', '-Wextra', '-Wpedantic',
        '-finput-charset=UTF-8', '-fexec-charset=UTF-8', '-I', (Join-Path $projectPath 'include'))
    if ($Configuration -eq 'Debug') {
        $compilerArguments += @('-g', '-O0')
    } else {
        $compilerArguments += @('-O2', '-DNDEBUG')
    }
    if ($StaticRuntime) { $compilerArguments += @('-static', '-static-libgcc', '-static-libstdc++') }
    & $Compiler @compilerArguments @sources '-o' $temporaryExecutable
    if ($LASTEXITCODE -ne 0) { throw "Project build failed with exit $LASTEXITCODE" }
    Move-Item -LiteralPath $temporaryExecutable -Destination $executable -Force -ErrorAction Stop
    Write-Output "Built $executable"
    if ($Run) {
        Push-Location -LiteralPath $projectPath
        try {
            & $executable
            $programExit = $LASTEXITCODE
            if ($programExit -ne 0) { throw "Application exited with code $programExit" }
        } finally { Pop-Location }
    }
} finally {
    if (Test-Path -LiteralPath $temporaryExecutable) { Remove-Item -LiteralPath $temporaryExecutable }
    $env:Path = $originalPath
}
