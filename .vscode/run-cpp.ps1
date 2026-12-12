param(
    [Parameter(Mandatory = $true)]
    [string]$Source,
    [switch]$Run
)

$compiler = 'C:\msys64-codex\ucrt64\bin\g++.exe'
if (-not (Test-Path -LiteralPath $compiler)) {
    Write-Error "GCC not found at $compiler"
    exit 1
}

# Keep the compiler's include search aligned with VS Code IntelliSense.
$projectRoot = Split-Path -Parent $PSScriptRoot
$includeDir = Join-Path $projectRoot 'include'

# GCC emits UTF-8. Match the Windows console code page and PowerShell's
# native-command output encoding to the compiler's execution charset.
& "$env:WINDIR\System32\chcp.com" 65001 > $null
$utf8 = New-Object System.Text.UTF8Encoding($false)
[Console]::OutputEncoding = $utf8
$OutputEncoding = $utf8

$env:Path = 'C:\msys64-codex\ucrt64\bin;' + $env:Path
$exe = [IO.Path]::ChangeExtension($Source, '.exe')
$compilerArgs = @(
    '-std=c++17',
    '-g',
    '-O0',
    '-finput-charset=UTF-8',
    '-fexec-charset=UTF-8'
)
if (Test-Path -LiteralPath $includeDir) {
    $compilerArgs += @('-I', $includeDir)
}
$compilerArgs += @($Source, '-o', $exe)

& $compiler @compilerArgs
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

if ($Run) {
    & $exe
    $programExit = $LASTEXITCODE
    Write-Host ''
    exit $programExit
}

exit 0