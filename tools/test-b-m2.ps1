param([string]$Compiler = 'g++')

$ErrorActionPreference = 'Stop'
$projectPath = Split-Path -Parent $PSScriptRoot
$compilerCommand = Get-Command $Compiler -ErrorAction SilentlyContinue
if ($null -ne $compilerCommand) {
    $Compiler = $compilerCommand.Source
} else {
    $Compiler = 'C:\msys64-codex\ucrt64\bin\g++.exe'
    if (-not (Test-Path -LiteralPath $Compiler)) { throw 'Pass -Compiler with a GCC path.' }
}
$originalPath = $env:Path
$env:Path = (Split-Path -Parent $Compiler) + ';' + $env:Path
$buildPath = Join-Path $projectPath 'build\b-m2-tests'
$runPath = Join-Path $buildPath ([Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runPath -Force | Out-Null
$utf8 = New-Object Text.UTF8Encoding($false)
$flags = @('-std=c++17', '-Wall', '-Wextra', '-Wpedantic', '-g', '-I', (Join-Path $projectPath 'include'))
$fileNames = @('exams.txt', 'students.txt', 'scores.txt')
$sourceHashes = @{}
foreach ($folder in @('data', 'tests\invalid')) {
    foreach ($name in $fileNames) {
        $path = Join-Path (Join-Path $projectPath $folder) $name
        $sourceHashes[$path] = (Get-FileHash -LiteralPath $path).Hash
    }
}

$script:applicationChecks = 0
function Assert-Application([bool]$Condition, [string]$Description) {
    $script:applicationChecks++
    if (-not $Condition) { throw "Application check failed: $Description" }
    Write-Output "PASS $Description"
}

function Copy-Fixture([string]$Folder, [string]$Name) {
    $destination = Join-Path $runPath $Name
    New-Item -ItemType Directory -Path $destination | Out-Null
    foreach ($fileName in $fileNames) {
        Copy-Item -LiteralPath (Join-Path (Join-Path $projectPath $Folder) $fileName) -Destination $destination
    }
    return $destination
}

function Invoke-Application([string]$Name, [string]$InputText) {
    $info = New-Object Diagnostics.ProcessStartInfo
    $info.FileName = $applicationExecutable
    $info.WorkingDirectory = $projectPath
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.RedirectStandardInput = $true
    $info.RedirectStandardOutput = $true
    $info.RedirectStandardError = $true
    $info.StandardOutputEncoding = $utf8
    $info.StandardErrorEncoding = $utf8
    $process = New-Object Diagnostics.Process
    $process.StartInfo = $info
    try {
        if (-not $process.Start()) { throw 'Cannot start application.' }
        $stdout = $process.StandardOutput.ReadToEndAsync()
        $stderr = $process.StandardError.ReadToEndAsync()
        $bytes = $utf8.GetBytes($InputText)
        $process.StandardInput.BaseStream.Write($bytes, 0, $bytes.Length)
        $process.StandardInput.Close()
        if (-not $process.WaitForExit(10000)) {
            $process.Kill()
            throw "Application timeout: $Name"
        }
        $outputText = $stdout.GetAwaiter().GetResult()
        $errorText = $stderr.GetAwaiter().GetResult()
        [IO.File]::WriteAllText((Join-Path $runPath ($Name + '.stdout.txt')), $outputText, $utf8)
        [IO.File]::WriteAllText((Join-Path $runPath ($Name + '.stderr.txt')), $errorText, $utf8)
        return [pscustomobject]@{ Code = $process.ExitCode; Output = $outputText; Error = $errorText }
    } finally {
        $process.Dispose()
    }
}

try {
    $moduleExecutable = Join-Path $buildPath 'b-m2-tests.exe'
    & $Compiler @flags (Join-Path $projectPath 'src\list.cpp') `
        (Join-Path $projectPath 'src\fileio.cpp') `
        (Join-Path $projectPath 'tests\b-m2.cpp') '-o' $moduleExecutable
    if ($LASTEXITCODE -ne 0) { throw 'B module test compilation failed.' }
    $moduleOutput = @(& $moduleExecutable $projectPath (Join-Path $runPath 'module-data'))
    $moduleExit = $LASTEXITCODE
    [IO.File]::WriteAllLines((Join-Path $runPath 'module-results.txt'), [string[]]$moduleOutput, $utf8)
    $moduleOutput | Write-Output
    if ($moduleExit -ne 0) { throw 'B module test failed.' }

    $applicationExecutable = Join-Path $buildPath 'score-test.exe'
    $sources = @('list', 'fileio', 'service_query', 'service_stat', 'ui_input', 'ui_menu', 'main') |
        ForEach-Object { Join-Path $projectPath ('src\' + $_ + '.cpp') }
    & $Compiler @flags @sources '-o' $applicationExecutable
    if ($LASTEXITCODE -ne 0) { throw 'Full application compilation failed.' }

    $normal = Copy-Fixture 'data' 'normal data with spaces'
    $result = Invoke-Application 'normal-save' ($normal + "`n9`n0`n")
    Assert-Application ($result.Code -eq 0) 'normal application exit'
    Assert-Application ([regex]::IsMatch($result.Output, '3 \D+6 \D+13 \D+0 ')) 'normal report 3/6/13/0'
    Assert-Application ((Get-ChildItem -LiteralPath $normal -Directory -Filter '.fileio-backup-*').Count -eq 2) 'manual and exit backups'
    Assert-Application (-not (Test-Path -LiteralPath (Join-Path $normal '.fileio-pending'))) 'normal pending cleared'
    $result = Invoke-Application 'normal-reload' ($normal + "`n0`n")
    Assert-Application ($result.Code -eq 0) 'normal saved data reload'

    $invalid = Copy-Fixture 'tests\invalid' 'invalid declined'
    $before = @{}
    foreach ($name in $fileNames) { $before[$name] = (Get-FileHash -LiteralPath (Join-Path $invalid $name)).Hash }
    $result = Invoke-Application 'invalid-decline' ($invalid + "`n9`nNO`n0`nNO`n")
    Assert-Application ($result.Code -eq 0) 'declined invalid data exit'
    Assert-Application ([regex]::IsMatch($result.Output, '2 \D+2 \D+4 \D+28 ')) 'invalid report 2/2/4/28'
    foreach ($name in $fileNames) {
        Assert-Application ((Get-FileHash -LiteralPath (Join-Path $invalid $name)).Hash -eq $before[$name]) "declined original $name retained"
    }
    Assert-Application (@(Get-ChildItem -LiteralPath $invalid -Directory -Filter '.fileio-backup-*').Count -eq 0) 'declined saves create no backups'

    $confirmed = Copy-Fixture 'tests\invalid' 'invalid confirmed'
    $result = Invoke-Application 'invalid-confirm' ($confirmed + "`n9`nYES`n0`n")
    Assert-Application ($result.Code -eq 0) 'confirmed invalid data save exit'
    Assert-Application (@(Get-ChildItem -LiteralPath $confirmed -Directory -Filter '.fileio-backup-*').Count -eq 2) 'confirmed manual and exit saves'
    $result = Invoke-Application 'invalid-clean-reload' ($confirmed + "`n0`n")
    Assert-Application ($result.Code -eq 0 -and -not $result.Output.Contains('YES')) 'cleaned data reload needs no confirmation'
    Assert-Application ([regex]::IsMatch($result.Output, '2 \D+2 \D+4 \D+0 ')) 'cleaned report 2/2/4/0'

    $missing = Copy-Fixture 'data' 'missing file'
    Remove-Item -LiteralPath (Join-Path $missing 'scores.txt')
    $beforeExam = (Get-FileHash -LiteralPath (Join-Path $missing 'exams.txt')).Hash
    $result = Invoke-Application 'missing-file' ($missing + "`n9`n0`n")
    Assert-Application ($result.Code -eq 1) 'file load failure exit'
    Assert-Application (-not (Test-Path -LiteralPath (Join-Path $missing 'scores.txt'))) 'load failure does not recreate missing file'
    Assert-Application ((Get-FileHash -LiteralPath (Join-Path $missing 'exams.txt')).Hash -eq $beforeExam) 'load failure keeps loaded original'

    $eofData = Copy-Fixture 'tests\invalid' 'confirmation eof'
    $beforeScore = (Get-FileHash -LiteralPath (Join-Path $eofData 'scores.txt')).Hash
    $result = Invoke-Application 'confirmation-eof' ($eofData + "`n0`n")
    Assert-Application ($result.Code -eq 0) 'confirmation EOF exits'
    Assert-Application ((Get-FileHash -LiteralPath (Join-Path $eofData 'scores.txt')).Hash -eq $beforeScore) 'confirmation EOF preserves original'

    $changed = Copy-Fixture 'data' 'menu modification'
    $result = Invoke-Application 'menu-add-student' ($changed + "`n1`n1`n123456`nRoundTripStudent`nRoundTripClass`n`n0`n9`n0`n")
    Assert-Application ($result.Code -eq 0) 'menu change save exit'
    Assert-Application ([IO.File]::ReadAllText((Join-Path $changed 'students.txt')).Contains('123456|RoundTripStudent|RoundTripClass')) 'menu change persisted to chosen directory'
    $result = Invoke-Application 'menu-query-reload' ($changed + "`n4`n1`n123456`n`n0`n0`n")
    Assert-Application ($result.Code -eq 0 -and $result.Output.Contains('RoundTripStudent')) 'menu query finds saved student after restart'

    foreach ($path in $sourceHashes.Keys) {
        Assert-Application ((Get-FileHash -LiteralPath $path).Hash -eq $sourceHashes[$path]) ('repository fixture unchanged ' + (Split-Path -Leaf $path))
    }
    $summary = "B application checks $script:applicationChecks, failures 0"
    Write-Output $summary
    [IO.File]::WriteAllText((Join-Path $runPath 'application-results.txt'), $summary + "`n", $utf8)
    Write-Output "Evidence directory: $runPath"
} finally {
    $env:Path = $originalPath
}
