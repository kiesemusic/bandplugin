# Baut nacheinander mehrere Uebersetzer-Varianten, prueft jede wirklich und behaelt die erste, die besteht
$ErrorActionPreference = "Continue"
$paket = "$PWD\paket\BandArchitect.bapack"; $wv = "$PWD\pakete" -replace '\\','/'; $env:BAPACK = $paket; "Paket da: " + (Test-Path $paket) + ", zweites: " + (Test-Path "$PWD\paket\BandArchitect_2.bapack") + ", drittes: " + (Test-Path "$PWD\paket\BandArchitect_3.bapack") + ", fuenftes: " + (Test-Path "$PWD\paket\BandArchitect_5.bapack")+ ", sechstes: " + (Test-Path "$PWD\paket\BandArchitect_6.bapack") + ", siebtes: " + (Test-Path "$PWD\paket7\BandArchitect_7.bapack")
$cdb = "C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\cdb.exe"; mkdir bild,out -Force | Out-Null
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
function Bild($n) { $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $m = New-Object System.Drawing.Bitmap $b.Width,$b.Height; $g = [System.Drawing.Graphics]::FromImage($m); $g.CopyFromScreen(0,0,0,0,$m.Size); $m.Save("$PWD/bild/$n.png"); $c=@{}; for($x=8;$x -lt $b.Width;$x+=16){for($y=8;$y -lt $b.Height;$y+=16){$c[$m.GetPixel($x,$y).ToArgb()]=1}}; "   Bild ${n}: Farben $($c.Count)" | Out-Host; for($y=20;$y -lt $b.Height;$y+=48){$z="   ";for($x=8;$x -lt $b.Width;$x+=16){$f=$m.GetPixel($x,$y);$z+=" .:-=+*#%@"[[int](($f.R+$f.G+$f.B)/765*9)]};$z | Out-Host} }
. "$PWD\tools\zug.ps1"
$Varianten = @( @('msvc', @()), @('clang', @('-T','ClangCL')), @('msvc_od', @('-DBA_PLAN_OD=ON','-DBA_STATISCH=OFF')) ); $gut = ''
foreach ($va in $Varianten) {
  $n = $va[0]; $B = "b_$n"; "=================== Variante $n"
  $a = @('-B',$B,'-DBA_EXTRA=Standalone','-DBA_TEST=ON',"-DJUCE_WEBVIEW2_PACKAGE_LOCATION=$wv") + $va[1]
  & cmake @a 2>&1 | Select-Object -Last 4; if ($LASTEXITCODE -ne 0) { "!! Konfigurieren fehlgeschlagen"; continue }
  & cmake --build $B --config Release --target batest --parallel 4 *> bau_$n.txt; if ($LASTEXITCODE -ne 0) { "!! Bau batest fehlgeschlagen"; Select-String -Path bau_$n.txt -Pattern 'error|fatal' | Select-Object -First 15 | ForEach-Object { $_.Line }; continue }
  $t = (Get-ChildItem -Recurse $B -Filter batest.exe | Select-Object -First 1).FullName
  $res = (Split-Path $t) + "\Contents\Resources"; $null = New-Item -ItemType Directory -Force $res; Copy-Item "$PWD\paket7\BandArchitect_7.bapack" $res
  $env:BAORDNER = "$PWD\pruefordner"; & $t | Out-Host; $rc = $LASTEXITCODE; $env:BAORDNER = $null; "Host-Test: $rc"
  if ($rc -ne 0) { & $cdb -g -G -lines -c "kn 25;q" $t | Where-Object { $_ -notmatch '^ModLoad|NatVis' } | Select-Object -Last 45 }
  if ($rc -lt 0 -or $rc -gt 3) { continue }
  & cmake --build $B --config Release --target BandArchitect_Standalone BandArchitect_VST3 --parallel 4 *> bau2_$n.txt; if ($LASTEXITCODE -ne 0) { "!! Bau Plugin fehlgeschlagen"; Select-String -Path bau2_$n.txt -Pattern 'error|fatal' | Select-Object -First 15 | ForEach-Object { $_.Line }; continue }
  $exe = (Resolve-Path "$B/BandArchitect_artefacts/Release/Standalone/Session Director.exe").Path; $env:BA_PROTOKOLL = "$PWD\protokoll_$n.txt"
  $p = Start-Process $exe -PassThru; $null = $p.Handle; foreach ($i in 1..4) { Start-Sleep 8; "   nach $($i*8) s beendet: " + $p.HasExited; Bild "${n}_$i" }
  Zugprobe "$PWD\protokoll_$n.txt" $n
  $lebt = -not $p.HasExited; if ($lebt) { $p.Kill() } else { "   Code 0x{0:X8}" -f $p.ExitCode; $q = Start-Process $cdb -ArgumentList '-g','-G','-lines','-logo',"cdb_$n.txt",'-c','"kn 30;q"',"`"$exe`"" -PassThru; Start-Sleep 35; if (-not $q.HasExited) { $q.Kill() }; Get-Content "cdb_$n.txt" | Where-Object { $_ -notmatch '^ModLoad|NatVis' } | Select-Object -Last 45 }
  "Start-Protokoll:"; Get-Content "$env:APPDATA\KieseMusic\SessionDirector_Start.txt" -ErrorAction SilentlyContinue
  Get-Content "protokoll_$n.txt" -ErrorAction SilentlyContinue; $steht = (Test-Path "protokoll_$n.txt") -and (Select-String -Path "protokoll_$n.txt" -Pattern 'Bildrate' -Quiet); "Fenster: lebt=$lebt steht=$steht"
  Get-Process msedgewebview2 -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
  if (-not ($lebt -and $steht)) { continue }
  $vst = (Resolve-Path "$B/BandArchitect_artefacts/Release/VST3/Session Director.vst3").Path
  & ./pluginval.exe --strictness-level 5 --timeout-ms 120000 --validate $vst 2>&1 | Select-Object -Last 6 | Out-Host; "pluginval: $LASTEXITCODE"; if ($LASTEXITCODE -ne 0) { continue }
  $null = New-Item -ItemType Directory -Force "$vst\Contents\Resources"; Copy-Item "$PWD\paket7\BandArchitect_7.bapack" "$vst\Contents\Resources\"; Copy-Item -Recurse $vst out/; Get-ChildItem -Recurse out | Where-Object { -not $_.PSIsContainer } | ForEach-Object { "   " + $_.FullName.Substring("$PWD".Length) + " " + $_.Length } | Out-Host; $gut = $n
  "Zusammenfassen und Aufraeumen:"; $env:BA_KOMPLETT = "1"; $env:BAORDNER = "$PWD\pruefordner2"; & $t | Where-Object { $_ -match 'grosse Datei|Papierkorb|^Fehler|^FEHL' } | Out-Host; "Zusammenfassen Code: $LASTEXITCODE"; $env:BA_KOMPLETT = $null; $env:BAORDNER = $null; Get-ChildItem paket | ForEach-Object { "   " + $_.Name + " " + $_.Length } | Out-Host; break
}
"=================== Ergebnis: '$gut'"; if (-not $gut) { exit 1 }
Copy-Item INSTALLATION.txt,CREDITS.md out/; Get-ChildItem -Recurse out | Select-Object FullName,Length
