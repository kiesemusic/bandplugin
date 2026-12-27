# Pruefung im Bauablauf: links ein Feld, das Dateien annimmt, rechts eines, aus dem sich eine Datei ziehen laesst
param($aus, $datei)
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
$f = New-Object System.Windows.Forms.Form; $f.Text = 'Ziel'; $f.FormBorderStyle = 'None'; $f.StartPosition = 'Manual'; $f.Left = 0; $f.Top = 560; $f.Width = 400; $f.Height = 200; $f.TopMost = $true; $f.AllowDrop = $true
$f.Add_DragEnter({ param($s,$e) $e.Effect = 'Copy' })
$f.Add_DragDrop({ param($s,$e) foreach ($x in $e.Data.GetData('FileDrop')) { "$x " + (Get-Item -LiteralPath $x).Length | Add-Content $aus } })
$q = New-Object System.Windows.Forms.Panel; $q.Left = 200; $q.Width = 200; $q.Height = 200; $q.BackColor = 'Orange'; $f.Controls.Add($q)
$q.Add_MouseDown({ $l = New-Object System.Collections.Specialized.StringCollection; [void]$l.Add($datei); $d = New-Object System.Windows.Forms.DataObject; $d.SetFileDropList($l); $r = $q.DoDragDrop($d, 'Copy'); "gezogen $r" | Add-Content $aus })
[System.Windows.Forms.Application]::Run($f)
