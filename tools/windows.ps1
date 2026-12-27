# Baut nacheinander mehrere Uebersetzer-Varianten, prueft jede wirklich und behaelt die erste, die besteht
$ErrorActionPreference = "Continue"
$paket = "$PWD\paket\BandArchitect.bapack"; $wv = "$PWD\pakete" -replace '\\','/'; $env:BAPACK = $paket; "Paket da: " + (Test-Path $paket) + ", zweites: " + (Test-Path "$PWD\paket\BandArchitect_2.bapack") + ", drittes: " + (Test-Path "$PWD\paket\BandArchitect_3.bapack") + ", fuenftes: " + (Test-Path "$PWD\paket\BandArchitect_5.bapack")
$cdb = "C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\cdb.exe"; mkdir bild,out -Force | Out-Null
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
function Bild($n) { $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $m = New-Object System.Drawing.Bitmap $b.Width,$b.Height; $g = [System.Drawing.Graphics]::FromImage($m); $g.CopyFromScreen(0,0,0,0,$m.Size); $m.Save("$PWD/bild/$n.png"); $c=@{}; for($x=8;$x -lt $b.Width;$x+=16){for($y=8;$y -lt $b.Height;$y+=16){$c[$m.GetPixel($x,$y).ToArgb()]=1}}; "   Bild ${n}: Farben $($c.Count)" | Out-Host; for($y=20;$y -lt $b.Height;$y+=48){$z="   ";for($x=8;$x -lt $b.Width;$x+=16){$f=$m.GetPixel($x,$y);$z+=" .:-=+*#%@"[[int](($f.R+$f.G+$f.B)/765*9)]};$z | Out-Host} }
Add-Type -Namespace U -Name M -MemberDefinition '[DllImport("user32.dll")] public static extern bool SetCursorPos(int x,int y); [DllImport("user32.dll")] public static extern void mouse_event(uint f,int x,int y,uint d,UIntPtr e);'
function Taste($f) { [U.M]::mouse_event($f,0,0,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 250 }
function Weg($x0,$y0,$x1,$y1) { foreach ($i in 1..24) { [void][U.M]::SetCursorPos([int]($x0+($x1-$x0)*$i/24),[int]($y0+($y1-$y0)*$i/24)); [U.M]::mouse_event(1,0,0,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 45 } }
# zieht das MIDI mit der echten Maus aus dem Fenster in ein fremdes Programm und eine Datei zurueck in den Noten-Editor
function Zugprobe($prot, $n) {
  foreach ($i in 1..50) { if (Select-String -Path $prot -Pattern 'ZIEHEN ' -Quiet) { break }; Start-Sleep 1 }
  $z = Select-String -Path $prot -Pattern 'ZIEHEN (\d+) (\d+)' | Select-Object -First 1; if (-not $z) { "Zugprobe: Noten-Editor kam nicht"; return }
  $aus = "$PWD\ziel_$n.txt"; Remove-Item $aus -ErrorAction SilentlyContinue; Remove-Item "$env:TEMP\Band Architect\*.mid" -ErrorAction SilentlyContinue; $rein = "$PWD\rein.mid"
  [IO.File]::WriteAllBytes($rein, [byte[]](77,84,104,100,0,0,0,6,0,0,0,1,1,224,77,84,114,107,0,0,0,22,0,0x90,45,100,0x83,0x60,0x80,45,0,0,0x90,46,90,0x83,0x60,0x80,46,0,0,255,47,0))
  $h = Start-Process powershell -ArgumentList '-NoProfile','-STA','-ExecutionPolicy','Bypass','-File',"$PWD\tools\ziel.ps1",$aus,$rein -PassThru; Start-Sleep 6
  Weg 420 300 470 320; Start-Sleep 1; $k = Select-String -Path $prot -Pattern 'ZEIGER (\d+) (\d+)' | Select-Object -Last 1; if (-not $k) { "Zugprobe: Maus kommt nicht an"; $h.Kill(); return }
  $dx = 470 - [int]$k.Matches[0].Groups[1].Value; $dy = 320 - [int]$k.Matches[0].Groups[2].Value; $x = [int]$z.Matches[0].Groups[1].Value + $dx; $y = [int]$z.Matches[0].Groups[2].Value + $dy; "Zugprobe: Knopf bei $x $y"
  Weg 470 320 $x $y; Taste 2; Weg $x $y 100 640; Bild "${n}_zug"; Start-Sleep -Milliseconds 400; Taste 4; Start-Sleep 2; "Hinaus: " + (Get-Content $aus -ErrorAction SilentlyContinue)
  Weg 100 640 300 640; Taste 2; Weg 300 640 470 320; Start-Sleep -Milliseconds 400; Taste 4; Start-Sleep 3; Bild "${n}_rein"; "Herein: " + ((Get-Content $aus -ErrorAction SilentlyContinue) -join ' | '); $h.Kill()
}
$Varianten = @( @('msvc', @()), @('clang', @('-T','ClangCL')), @('msvc_od', @('-DBA_PLAN_OD=ON','-DBA_STATISCH=OFF')) ); $gut = ''
foreach ($va in $Varianten) {
  $n = $va[0]; $B = "b_$n"; "=================== Variante $n"
  $a = @('-B',$B,'-DBA_EXTRA=Standalone','-DBA_TEST=ON',"-DJUCE_WEBVIEW2_PACKAGE_LOCATION=$wv") + $va[1]
  & cmake @a 2>&1 | Select-Object -Last 4; if ($LASTEXITCODE -ne 0) { "!! Konfigurieren fehlgeschlagen"; continue }
  & cmake --build $B --config Release --target batest --parallel 4 *> bau_$n.txt; if ($LASTEXITCODE -ne 0) { "!! Bau batest fehlgeschlagen"; Select-String -Path bau_$n.txt -Pattern 'error|fatal' | Select-Object -First 15 | ForEach-Object { $_.Line }; continue }
  $t = (Get-ChildItem -Recurse $B -Filter batest.exe | Select-Object -First 1).FullName
  $env:BAORDNER = "$PWD\pruefordner"; & $t | Out-Host; $rc = $LASTEXITCODE; $env:BAORDNER = $null; "Host-Test: $rc"
  if ($rc -ne 0) { & $cdb -g -G -lines -c "kn 25;q" $t | Where-Object { $_ -notmatch '^ModLoad|NatVis' } | Select-Object -Last 45 }
  if ($rc -lt 0 -or $rc -gt 3) { continue }
  & cmake --build $B --config Release --target BandArchitect_Standalone BandArchitect_VST3 --parallel 4 *> bau2_$n.txt; if ($LASTEXITCODE -ne 0) { "!! Bau Plugin fehlgeschlagen"; Select-String -Path bau2_$n.txt -Pattern 'error|fatal' | Select-Object -First 15 | ForEach-Object { $_.Line }; continue }
  $exe = (Resolve-Path "$B/BandArchitect_artefacts/Release/Standalone/Band Architect.exe").Path; $env:BA_PROTOKOLL = "$PWD\protokoll_$n.txt"
  $p = Start-Process $exe -PassThru; $null = $p.Handle; foreach ($i in 1..4) { Start-Sleep 8; "   nach $($i*8) s beendet: " + $p.HasExited; Bild "${n}_$i" }
  Zugprobe "$PWD\protokoll_$n.txt" $n
  $lebt = -not $p.HasExited; if ($lebt) { $p.Kill() } else { "   Code 0x{0:X8}" -f $p.ExitCode; $q = Start-Process $cdb -ArgumentList '-g','-G','-lines','-logo',"cdb_$n.txt",'-c','"kn 30;q"',"`"$exe`"" -PassThru; Start-Sleep 35; if (-not $q.HasExited) { $q.Kill() }; Get-Content "cdb_$n.txt" | Where-Object { $_ -notmatch '^ModLoad|NatVis' } | Select-Object -Last 45 }
  "Start-Protokoll:"; Get-Content "$env:APPDATA\KieseMusic\BandArchitect_Start.txt" -ErrorAction SilentlyContinue
  Get-Content "protokoll_$n.txt" -ErrorAction SilentlyContinue; $steht = (Test-Path "protokoll_$n.txt") -and (Select-String -Path "protokoll_$n.txt" -Pattern 'Bildrate' -Quiet); "Fenster: lebt=$lebt steht=$steht"
  Get-Process msedgewebview2 -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
  if (-not ($lebt -and $steht)) { continue }
  $vst = (Resolve-Path "$B/BandArchitect_artefacts/Release/VST3/Band Architect.vst3").Path
  & ./pluginval.exe --strictness-level 5 --timeout-ms 120000 --validate $vst 2>&1 | Select-Object -Last 6 | Out-Host; "pluginval: $LASTEXITCODE"; if ($LASTEXITCODE -ne 0) { continue }
  Copy-Item -Recurse $vst out/; $gut = $n; break
}
"=================== Ergebnis: '$gut'"; if (-not $gut) { exit 1 }
Copy-Item INSTALLATION.txt,CREDITS.md out/; Get-ChildItem -Recurse out | Select-Object FullName,Length
