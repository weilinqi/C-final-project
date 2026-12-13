param([string]$Root = (Split-Path $PSScriptRoot -Parent))
$ErrorActionPreference = 'Stop'
$subjects = @('语文','数学','英语','物理','化学','政治','历史','地理','生物')
$culture = [Globalization.CultureInfo]::InvariantCulture
function Is-Number([string]$s) { return $s -cmatch '^[0-9]+(\.[0-9]{1,2})?$' }
function Check-Set([string]$folder, [hashtable]$expected) {
    $students = @{}; $exams = @{}; $scores = @{}; $totals = @{}
    foreach ($kind in @('exams','students','scores')) {
        $lines = [IO.File]::ReadAllLines((Join-Path $folder "$kind.txt"), [Text.Encoding]::UTF8)
        $header = switch ($kind) { exams {'考试编号|考试名称|日期|九科满分'} students {'学号|姓名|班级'} scores {'学号|考试编号|语文|数学|英语|物理|化学|政治|历史|地理|生物'} }
        if ($lines.Count -eq 0 -or $lines[0] -cne $header) { throw "$kind header mismatch" }
        if ($lines.Count - 1 -ne $expected[$kind].Count) { throw "$kind fixture line count mismatch" }
        $loaded = 0; $skipped = 0
        for ($n = 1; $n -lt $lines.Count; $n++) {
            $f = @($lines[$n].Split('|') | ForEach-Object { $_.Trim([char[]]" `t") })
            $code = 'OK'; $full = @(); $values = @(); $key = ''
            $count = switch ($kind) { exams {4} students {3} scores {11} }
            if ($f.Count -ne $count) { $code = 'FIELD_COUNT' }
            elseif ($kind -eq 'students') {
                if ($f[0] -cnotmatch '^[0-9]{1,20}$') { $code = 'STUDENT_ID' }
                elseif (!$f[1] -or !$f[2]) { $code = 'EMPTY_TEXT' }
                elseif ($students.ContainsKey($f[0])) { $code = 'DUP_STUDENT' }
                else { $students[$f[0]] = $true }
            }
            elseif ($kind -eq 'exams') {
                $date = [datetime]::MinValue
                if ($f[0] -cnotmatch '^[A-Za-z0-9_]{1,20}$') { $code = 'EXAM_ID' }
                elseif (!$f[1]) { $code = 'EMPTY_TEXT' }
                elseif (![datetime]::TryParseExact($f[2], 'yyyy-MM-dd', $culture, [Globalization.DateTimeStyles]::None, [ref]$date)) { $code = 'DATE' }
                else {
                    $parts = $f[3].Split(';')
                    if ($parts.Count -ne 9) { $code = 'SUBJECT_SCHEMA' }
                    else {
                        for ($i=0; $i -lt 9; $i++) {
                            $p = @($parts[$i].Split(':') | ForEach-Object { $_.Trim([char[]]" `t") })
                            if ($p.Count -ne 2 -or $p[0] -cne $subjects[$i]) { $code = 'SUBJECT_SCHEMA'; break }
                            if ($p[1] -eq '-') { $full += 0.0; continue }
                            if (!(Is-Number $p[1])) { $code = 'FULL_SCORE'; break }
                            $v = [double]::Parse($p[1], $culture)
                            if ($v -le 0 -or $v -gt 1000) { $code = 'FULL_SCORE'; break }
                            $full += $v
                        }
                        if ($code -eq 'OK' -and ($full | Measure-Object -Sum).Sum -eq 0) { $code = 'NO_SUBJECT' }
                    }
                    if ($code -eq 'OK') {
                        if ($exams.ContainsKey($f[0])) { $code = 'DUP_EXAM' }
                        else { $exams[$f[0]] = $full }
                    }
                }
            }
            else {
                if ($f[0] -cnotmatch '^[0-9]{1,20}$') { $code = 'STUDENT_ID' }
                elseif ($f[1] -cnotmatch '^[A-Za-z0-9_]{1,20}$') { $code = 'EXAM_ID' }
                elseif (!$students.ContainsKey($f[0])) { $code = 'UNKNOWN_STUDENT' }
                elseif (!$exams.ContainsKey($f[1])) { $code = 'UNKNOWN_EXAM' }
                else {
                    $full = $exams[$f[1]]; $sum = 0.0
                    for ($i=0; $i -lt 9; $i++) {
                        $s = $f[$i+2]
                        if ($full[$i] -eq 0) {
                            if ($s -ne '-') { $code = 'NOT_INCLUDED'; break }
                        }
                        elseif ($s -ne '-') {
                            if (!(Is-Number $s)) { $code = 'SCORE_NUMBER'; break }
                            $v = [double]::Parse($s, $culture)
                            if ($v -gt $full[$i]) { $code = 'SCORE_RANGE'; break }
                            $sum += $v
                        }
                    }
                    $key = $f[0] + '/' + $f[1]
                    if ($code -eq 'OK') {
                        if ($scores.ContainsKey($key)) { $code = 'DUP_SCORE' }
                        else { $scores[$key] = $true; $totals[$key] = $sum }
                    }
                }
            }
            if ($code -cne $expected[$kind][$n-1]) { throw "$folder/$kind.txt line $($n+1): expected $($expected[$kind][$n-1]), got $code" }
            if ($code -eq 'OK') { $loaded++ } else { $skipped++ }
            Write-Output "$kind.txt:$($n+1) $code"
        }
        Write-Output "$kind summary: loaded=$loaded skipped=$skipped"
    }
    if ((Split-Path $folder -Leaf) -eq 'data') {
        $want = @{'20230101/E01'=899; '20230102/E01'=0; '20230103/E01'=1050; '20230104/E01'=670; '20230105/E01'=0; '00000006/E01'=899; '20230101/E02'=752; '20230102/E02'=510; '20230103/E02'=850; '20230104/E02'=490; '20230101/E03'=750.75; '20230102/E03'=540; '20230103/E03'=900}
        foreach ($k in $want.Keys) { if ($totals[$k] -ne $want[$k]) { throw "Total mismatch: $k actual=$($totals[$k]) expected=$($want[$k])" } }
        Write-Output '13 score totals PASS'
    }
}
Write-Output 'Normal fixtures'
Check-Set (Join-Path $Root 'data') @{exams=@('OK')*3; students=@('OK')*6; scores=@('OK')*13}
Write-Output 'Invalid fixtures'
Check-Set (Join-Path $Root 'tests/invalid') @{
    exams=@('OK','DUP_EXAM','EXAM_ID','DATE','FULL_SCORE','SUBJECT_SCHEMA','NO_SUBJECT','OK','FULL_SCORE','FIELD_COUNT')
    students=@('OK','DUP_STUDENT','STUDENT_ID','EMPTY_TEXT','FIELD_COUNT','FIELD_COUNT','OK','EMPTY_TEXT')
    scores=@('OK','DUP_SCORE','UNKNOWN_STUDENT','UNKNOWN_EXAM','SCORE_NUMBER','SCORE_RANGE','SCORE_NUMBER','NOT_INCLUDED','FIELD_COUNT','FIELD_COUNT','OK','SCORE_NUMBER','SCORE_NUMBER','SCORE_NUMBER','SCORE_NUMBER','SCORE_NUMBER','OK','OK')
}
Write-Output 'PASS: 58 record decisions and 13 normal totals verified. This is a fixture check, not a C++ implementation test.'
