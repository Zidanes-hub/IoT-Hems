# verify_all.ps1 - jalankan SEMUA pemeriksaan lokal sekaligus (tanpa hardware, tanpa akun)
#
# Pemakaian: powershell -ExecutionPolicy Bypass -File verify_all.ps1
# Hasil    : tabel OK/!! + exit code (0 = semua lulus)
#
# Yang diperiksa:
#   1. Tes logika firmware (Unity, via Docker GCC)
#   2. Kompilasi firmware untuk ESP32 (Arduino CLI)
#   3. Tes anti-kebocoran split ML (Python venv)
#   4. Validitas nodered/flows.json
#   5. Kelengkapan artefak wajib
#
# CATATAN: berkas ini sengaja ASCII murni (tanpa emoji/em-dash) agar aman dibaca
#          PowerShell 5.1 yang memakai encoding ANSI.

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$script:hasil = @()

function Catat([string]$nama, [bool]$lulus, [string]$detail) {
    $tag = if ($lulus) { 'OK' } else { '!!' }
    $warna = if ($lulus) { 'Green' } else { 'Red' }
    $script:hasil += [pscustomobject]@{
        Pemeriksaan = $nama
        Hasil       = $(if ($lulus) { 'LULUS' } else { 'GAGAL' })
        Detail      = $detail
    }
    Write-Host ("[{0}] {1} - {2}" -f $tag, $nama, $detail) -ForegroundColor $warna
}

Write-Host ""
Write-Host ("=== VERIFIKASI HEMS - {0} ===" -f (Get-Date -Format 'yyyy-MM-dd HH:mm')) -ForegroundColor Cyan
Write-Host ""

# ---------------------------------------------------------------- 1) tes logika
# Catatan: docker menulis ke stderr; dengan ErrorActionPreference=Stop itu bisa
# melempar NativeCommandError. Karena itu di blok ini EAP diturunkan sementara.
$cmd = 'cd /w/firmware && gcc -std=c99 -I test/unity -c test/unity/unity.c -o /tmp/unity.o && ' +
       'g++ -std=c++17 -Wall -Wextra -I include -I lib/logic -I test/unity ' +
       'lib/logic/app_config.cpp lib/logic/session.cpp lib/logic/standby.cpp ' +
       'lib/logic/overcurrent.cpp lib/logic/config_parse.cpp ' +
       'test/test_logic.cpp /tmp/unity.o -o /tmp/hems_tests && /tmp/hems_tests'
$eap = $ErrorActionPreference
try {
    $ErrorActionPreference = 'Continue'
    $out = (& docker run --rm -v "${root}:/w" -w /w hems-native-tests:1 bash -lc $cmd 2>&1 | Out-String)
} catch {
    $out = "EXCEPTION: $($_.Exception.Message)"
} finally {
    $ErrorActionPreference = $eap
}
$m = [regex]::Match($out, '(\d+)\s+Tests\s+(\d+)\s+Failures')
$lulus = $m.Success -and ($m.Groups[2].Value -eq '0')
$rinci = if ($m.Success) { "$($m.Groups[1].Value) tes, $($m.Groups[2].Value) gagal" }
         elseif ($out -match 'No such image|Unable to find image') { 'image tes belum ada, jalankan firmware\test\run_native_tests.ps1 sekali' }
         else { 'lihat keluaran (docker/compiler)' }
Catat 'Tes logika firmware' $lulus $rinci

# ------------------------------------------------------------ 2) kompilasi ESP32
try {
    $out = & powershell -ExecutionPolicy Bypass -File (Join-Path $root 'firmware\test\build_check_arduino_cli.ps1') 2>&1 | Out-String
    $lulus = $out -match 'KOMPILASI BERHASIL'
    $m = [regex]::Match($out, 'Sketch uses (\d+) bytes \((\d+)%\).*?(\d+) bytes \((\d+)%\)', 'Singleline')
    $rinci = if ($m.Success) {
        "flash $($m.Groups[1].Value) B ($($m.Groups[2].Value)%), RAM $($m.Groups[3].Value) B ($($m.Groups[4].Value)%)"
    } else { 'lihat keluaran' }
    Catat 'Kompilasi firmware ESP32' $lulus $rinci
} catch {
    Catat 'Kompilasi firmware ESP32' $false "gagal jalan: $($_.Exception.Message)"
}

# --------------------------------------------------------------- 3) tes ML split
$py = Join-Path $root 'ml\.venv\Scripts\python.exe'
if (Test-Path $py) {
    try {
        $out = & $py (Join-Path $root 'ml\tests\test_no_leak.py') 2>&1 | Out-String
        $lulus = $out -match 'SEMUA TES SPLIT LULUS'
        Catat 'Split ML bebas kebocoran' $lulus $(if ($lulus) { 'train/test disjoint' } else { 'ada kebocoran / error' })
    } catch {
        Catat 'Split ML bebas kebocoran' $false $_.Exception.Message
    }
} else {
    Catat 'Split ML bebas kebocoran' $false 'venv belum ada (lihat ml/README.md)'
}

# ------------------------------------------------------- 4) validitas flows.json
try {
    $j = Get-Content (Join-Path $root 'nodered\flows.json') -Raw | ConvertFrom-Json
    $ids = $j | ForEach-Object { $_.id }
    $dup = ($ids | Group-Object | Where-Object { $_.Count -gt 1 }).Count
    $lulus = ($j.Count -gt 0) -and ($dup -eq 0)
    Catat 'nodered/flows.json valid' $lulus ("{0} node, {1} id duplikat" -f $j.Count, $dup)
} catch {
    Catat 'nodered/flows.json valid' $false $_.Exception.Message
}

# ------------------------------------------------------- 5) kelengkapan artefak
$wajib = @(
    'firmware\lib\logic\standby.cpp', 'firmware\lib\logic\session.cpp',
    'firmware\test\test_logic.cpp', 'firmware\README.md',
    'firmware\wokwi\hems_logic\hems_logic.ino',
    'infra\docker-compose.yml', 'infra\mysql\schema.sql', 'infra\mysql\views.sql',
    'nodered\flows.json', 'ml\run_pipeline.py', 'ml\lstm.py',
    'proteus\netlist.csv', 'proteus\rencana_uji.csv',
    'report\laporan_2026-12-02.md', 'onshape\HEMS-Casing.fs',
    'PROGRESS.md', 'MORNING_REPORT.md'
)
$hilang = @()
foreach ($f in $wajib) { if (-not (Test-Path (Join-Path $root $f))) { $hilang += $f } }
$lulus = ($hilang.Count -eq 0)
Catat 'Kelengkapan artefak wajib' $lulus $(if ($lulus) { "$($wajib.Count) berkas ada" } else { "hilang: $($hilang -join ', ')" })

# ------------------------------------------------------------------- ringkasan
Write-Host ""
Write-Host "=== RINGKASAN ===" -ForegroundColor Cyan
$script:hasil | Format-Table -AutoSize | Out-String | Write-Host

$gagal = @($script:hasil | Where-Object { $_.Hasil -eq 'GAGAL' }).Count
$total = $script:hasil.Count
if ($gagal -eq 0) {
    Write-Host ("SEMUA PEMERIKSAAN LULUS ({0}/{0})" -f $total) -ForegroundColor Green
    exit 0
}
Write-Host ("{0} dari {1} pemeriksaan GAGAL" -f $gagal, $total) -ForegroundColor Red
exit 1
