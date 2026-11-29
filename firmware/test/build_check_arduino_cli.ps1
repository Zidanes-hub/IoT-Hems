# build_check_arduino_cli.ps1 — kompilasi CADANGAN untuk env esp32 memakai Arduino CLI.
#
# Kenapa ada skrip ini?
#   PlatformIO env `esp32` butuh mengunduh framework Arduino-ESP32 (~246 MB). Di jaringan
#   yang tidak stabil unduhan bisa terputus. Mesin ini SUDAH punya core `esp32:esp32 3.3.12`
#   (dari Arduino IDE) beserta toolchain xtensa, sehingga kode bisa diverifikasi lebih cepat
#   lewat skrip ini — TANPA mengubah struktur proyek PlatformIO.
#
# Pemakaian:  powershell -ExecutionPolicy Bypass -File firmware\test\build_check_arduino_cli.ps1
# Hasil  :  ukuran flash/RAM + kode keluar (0 = sukses)

$ErrorActionPreference = 'Stop'

$fw  = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path           # ...\firmware
$tmp = Join-Path $fw '_build_check\HEMS_build'

$cli = Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
if (-not (Test-Path $cli)) {
  $cli = 'C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
}
if (-not (Test-Path $cli)) {
  Write-Error "arduino-cli tidak ditemukan (pasang Arduino IDE 2.x atau sesuaikan path)."
  exit 1
}

# siapkan salinan datar (Arduino mengharuskan semua sumber di satu folder sketch)
if (Test-Path (Join-Path $fw '_build_check')) { Remove-Item -Recurse -Force (Join-Path $fw '_build_check') }
New-Item -ItemType Directory -Path $tmp -Force | Out-Null

Copy-Item (Join-Path $fw 'src\*.cpp')     $tmp -Force
Copy-Item (Join-Path $fw 'src\*.h')       $tmp -Force
Copy-Item (Join-Path $fw 'include\*.h')   $tmp -Force
Copy-Item (Join-Path $fw 'lib\logic\*.cpp') $tmp -Force
Copy-Item (Join-Path $fw 'lib\logic\*.h')   $tmp -Force
Set-Content -LiteralPath (Join-Path $tmp 'HEMS_build.ino') `
  -Value '// kosong: setup()/loop() ada di main.cpp' -Encoding UTF8

Write-Host "mengompilasi dengan core esp32 (Arduino CLI)..."
& $cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 $tmp
$code = $LASTEXITCODE

Remove-Item -Recurse -Force (Join-Path $fw '_build_check') -ErrorAction SilentlyContinue

if ($code -ne 0) { Write-Error "KOMPILASI GAGAL (exit $code)"; exit $code }
Write-Host "KOMPILASI BERHASIL"
