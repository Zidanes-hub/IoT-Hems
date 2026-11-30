# export-stl.ps1 - hasilkan STL dari generator HTML "hems-casing-stl.html"
#
# Kenapa perlu skrip: file HTML itu mengekspor ZIP lewat API Claude
# (`window.claude.use('downloads')`) yang HANYA ada di claude.ai. Di luar itu
# tombol "Unduh" mati. Skrip ini mengekstrak STL langsung dari halaman dengan
# Chrome headless (--dump-dom), tanpa butuh API apa pun.
#
# Pemakaian:
#   powershell -ExecutionPolicy Bypass -File casing\build\export-stl.ps1
#   powershell -ExecutionPolicy Bypass -File casing\build\export-stl.ps1 -Source "C:\path\lain.html"
#
# Hasil: casing\stl\HEMS-BASE.stl, HEMS-LID.stl, HEMS-RAKIT.stl (biner, mm)

param(
    [string]$Source = "$env:USERPROFILE\Downloads\hems-casing-stl.html"
)

$ErrorActionPreference = 'Stop'
$here    = $PSScriptRoot
$stlDir  = Join-Path (Split-Path $here -Parent) 'stl'
$work    = Join-Path $here 'stl-export.html'
$dump    = Join-Path $here 'dump.html'
$errFile = Join-Path $here 'chrome_err.txt'

if (-not (Test-Path $Source)) { Write-Error "sumber tidak ditemukan: $Source"; exit 1 }
New-Item -ItemType Directory -Path $stlDir -Force | Out-Null

# ---------- 1. sisipkan eksportir ke dalam IIFE ----------
$inj = @'
// ==== EKSPOR OTOMATIS (ditambahkan Cline): keluarkan STL ke DOM ====
try{
  build();
  function toB64(buf){var b=new Uint8Array(buf),s="",CH=0x8000;for(var i=0;i<b.length;i+=CH){s+=String.fromCharCode.apply(null,b.subarray(i,i+CH));}return btoa(s);}
  var out="";
  var sets=[["BASE",stlBuffer([gBase],function(){return I;})],
            ["LID",stlBuffer([gLid],function(){return LIDPRINT();})],
            ["RAKIT",stlBuffer([gBase,gLid],function(){return I;})]];
  sets.forEach(function(it){out+="<pre data-name=\""+it[0]+"\" data-bytes=\""+it[1].byteLength+"\">"+toB64(it[1])+"</pre>";});
  document.body.innerHTML=out;
  document.title="STL-READY";
}catch(e){document.body.innerHTML="<pre>ERR:"+e.message+"</pre>";document.title="STL-ERROR";}
'@

$src = [System.IO.File]::ReadAllText($Source, [System.Text.Encoding]::UTF8)
$idx = $src.LastIndexOf('})();')
if ($idx -lt 0) { Write-Error "struktur HTML tidak dikenali (IIFE tidak ditemukan)"; exit 1 }
[System.IO.File]::WriteAllText($work, $src.Insert($idx, $inj), (New-Object System.Text.UTF8Encoding($false)))
Write-Host "siap: $work"

# ---------- 2. jalankan Chrome headless ----------
$chrome = 'C:\Program Files\Google\Chrome\Application\chrome.exe'
if (-not (Test-Path $chrome)) { $chrome = 'C:\Program Files (x86)\Google\Chrome\Application\chrome.exe' }
if (-not (Test-Path $chrome)) { Write-Error 'Chrome tidak ditemukan'; exit 1 }
if (Test-Path $dump) { Remove-Item $dump -Force }

$url = 'file:///' + ($work -replace '\\', '/' -replace ' ', '%20')

# Start-Process dipakai (bukan & $chrome ... 2>file) karena Chrome menulis ke stderr
# dan itu memicu NativeCommandError saat ErrorActionPreference=Stop.
Start-Process -FilePath $chrome -ArgumentList @(
    '--headless=new', '--enable-unsafe-swiftshader', '--use-angle=swiftshader',
    '--virtual-time-budget=20000', '--dump-dom', $url
) -RedirectStandardOutput $dump -RedirectStandardError $errFile -Wait | Out-Null

if (-not (Test-Path $dump)) { Write-Error 'Chrome tidak menghasilkan dump'; exit 1 }

# ---------- 3. ekstrak & tulis STL ----------
$html = [System.IO.File]::ReadAllText($dump, [System.Text.Encoding]::UTF8)
$jumlah = 0
foreach ($n in 'BASE', 'LID', 'RAKIT') {
    $m = [regex]::Match($html, '<pre data-name="' + $n + '"[^>]*>([A-Za-z0-9+/=]+)</pre>')
    if (-not $m.Success) { Write-Warning "$n tidak ditemukan di dump"; continue }
    $bytes = [Convert]::FromBase64String($m.Groups[1].Value)
    $tris  = [BitConverter]::ToUInt32($bytes, 80)
    $path  = Join-Path $stlDir "HEMS-$n.stl"
    [System.IO.File]::WriteAllBytes($path, $bytes)
    Write-Host ("{0,-6} {1,8:N1} KB  segitiga={2}" -f "HEMS-$n.stl", ($bytes.Length / 1KB), $tris)
    $jumlah++
}

if ($jumlah -eq 0) { Write-Error 'tidak ada STL yang berhasil diekstrak'; exit 1 }
Write-Host ""
Write-Host "SELESAI -> $stlDir" -ForegroundColor Green
Write-Host "Impor HEMS-BASE.stl dan HEMS-LID.stl ke Onshape (Insert > Import)."
Write-Host "HEMS-RAKIT.stl = posisi terpasang, untuk melihat hasil akhir."
