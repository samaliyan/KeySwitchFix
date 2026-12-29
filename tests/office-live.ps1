# Run only against the synthetic local file produced by live_windows.
$ErrorActionPreference='Stop'
$path=(Resolve-Path "$PSScriptRoot\..\dist\converted.html").Path
$expected=[string]([char]0x633)+[char]0x644+[char]0x627+[char]0x645
$html=[IO.File]::ReadAllText($path)
if ($html -ne "<html><head><meta charset=""utf-8""></head><body><!--StartFragment--><table><tr><td><b>$expected</b></td></tr></table><!--EndFragment--></body></html>") {throw 'Use only the exact synthetic test page'}
$w=$null
$d=$null
try {
 $w=New-Object -ComObject Word.Application
 $w.Visible=$false
 $w.DisplayAlerts=0
 $d=$w.Documents.Open($path,$false,$true,$false)
 $cell=$d.Tables.Item(1).Cell(1,1).Range
 if(!$cell.Text.StartsWith($expected) -or $cell.Characters.Item(1).Font.Bold -ne -1) {throw 'Word text or bold mismatch'}
 "PASS Word $($w.Version) rendered converted Persian and preserved bold"
} finally {
 if ($null -ne $d) {$d.Close(0)}
 if ($null -ne $w) {$w.Quit(0)}
}
$x=$null
$b=$null
try {
 $x=New-Object -ComObject Excel.Application
 $x.Visible=$false
 $x.DisplayAlerts=$false
 $b=$x.Workbooks.Open($path,0,$true)
 $cell=$b.Worksheets.Item(1).Range("A1")
 if ($cell.Value2 -ne $expected -or !$cell.Font.Bold) {throw 'Excel text or bold mismatch'}
 "PASS Excel $($x.Version) rendered converted Persian and preserved bold"
} finally {
 if ($null -ne $b) {$b.Close($false)}
 if ($null -ne $x) {$x.Quit()}
}
