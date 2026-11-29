# make_mosquitto_passwd.ps1 — buat file passwd Mosquitto (WAJIB sebelum `docker compose up`)
# Pemakaian: powershell -ExecutionPolicy Bypass -File infra\scripts\make_mosquitto_passwd.ps1
# Password dibaca interaktif (tidak ditulis ke berkas mana pun selain passwd ter-hash).
$ErrorActionPreference = 'Stop'

$here    = Split-Path -Parent $PSScriptRoot
$passwdF = Join-Path $here 'mosquitto\passwd'
$user1   = 'esp32_plug01'
$user2   = 'nodered'
$user3   = 'viewer'

Write-Host "Membuat $passwdF"
Write-Host "Masukkan password untuk tiap user (minimal 12 karakter)."

if (Test-Path $passwdF) {
  $ans = Read-Host "File passwd sudah ada. Timpa? (y/N)"
  if ($ans -ne 'y') { Write-Host 'Dibatalkan.'; exit 0 }
}

# buat file kosong dulu agar mount tidak menjadi direktori
Set-Content -LiteralPath $passwdF -Value '' -NoNewline

$img = 'eclipse-mosquitto:2'
foreach ($u in @($user1, $user2, $user3)) {
  Write-Host "`n--- user: $u ---"
  # -b: batch (user pass), hash dibuat oleh mosquitto_passwd
  $pwd1 = Read-Host "password untuk $u" -AsSecureString
  $plain = [Runtime.InteropServices.Marshal]::PtrToStringAuto(
             [Runtime.InteropServices.Marshal]::SecureStringToBSTR($pwd1))
  docker run --rm -v "${here}\mosquitto:/m" $img `
    mosquitto_passwd -b /m/passwd $u $plain
  if ($LASTEXITCODE -ne 0) { Write-Error "gagal membuat entri untuk $u"; exit 1 }
}

Write-Host "`nSelesai. Isi file (hash, aman dibaca tapi jangan dibagikan):"
Get-Content -LiteralPath $passwdF

Write-Host "`nJangan lupa: user $user1/$user2/$user3 juga harus ada di klien (firmware/Node-RED)."
