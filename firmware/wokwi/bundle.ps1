# bundle.ps1 — siapkan & verifikasi paket Wokwi
#
# Kenapa perlu: Wokwi (online) mengompilasi SKETCH (.ino) beserta berkas lain di folder
# proyek. Logika kita hidup di `firmware/lib/logic/` (dipakai PlatformIO), jadi berkasnya
# perlu DISALIN ke folder sketch Wokwi. Skrip ini menyalin + mengompilasi untuk memastikan
# tidak ada error sebelum kamu unggah ke Wokwi.
#
# Pemakaian: powershell -ExecutionPolicy Bypass -File firmware\wokwi\bundle.ps1

$ErrorActionPreference = 'Stop'
$fw     = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path      # ...\firmware
$sketch = Join-Path $PSScriptRoot 'hems_logic'

Write-Host "menyalin lib/logic/*.{h,cpp} -> hems_logic/ ..."
Copy-Item (Join-Path $fw 'lib\logic\*.h')   $sketch -Force
Copy-Item (Join-Path $fw 'lib\logic\*.cpp') $sketch -Force

$cli = Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
if (-not (Test-Path $cli)) {
  $cli = 'C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
}
if (-not (Test-Path $cli)) { Write-Error 'arduino-cli tidak ditemukan'; exit 1 }

Write-Host "mengompilasi sketch Wokwi ..."
& $cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 $sketch
if ($LASTEXITCODE -ne 0) { Write-Error "KOMPILASI GAGAL (exit $LASTEXITCODE)"; exit $LASTEXITCODE }

Write-Host ''
Write-Host 'BERHASIL. Langkah unggah ke Wokwi:' -ForegroundColor Green
Write-Host '  1. buka https://wokwi.com/projects/new/esp32'
Write-Host '  2. ganti isi sketch.ino dengan hems_logic.ino'
Write-Host '  3. tambahkan berkas: app_config.h app_config.cpp session.h session.cpp standby.h standby.cpp overcurrent.h overcurrent.cpp'
Write-Host '  4. buka Serial Monitor (115200) lalu klik Play'
Write-Host '  5. urutan yang benar: ACTIVE -> STANDBY_PENDING -> CUT, lalu TRIP overcurrent'
