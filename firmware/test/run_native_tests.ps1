# run_native_tests.ps1 — jalankan tes logika murni TANPA compiler host (pakai Docker GCC)
# Pemakaian:  powershell -ExecutionPolicy Bypass -File firmware\test\run_native_tests.ps1
# Alasan: mesin ini tidak punya gcc/g++/clang; tes tetap harus benar-benar dijalankan.

$ErrorActionPreference = 'Stop'

# akar repo = dua tingkat di atas folder skrip ini
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
Write-Host "Repo : $repo"

# pastikan Docker hidup
try { docker version --format '{{.Server.Version}}' | Out-Null }
catch { Write-Error "Docker tidak berjalan. Nyalakan Docker Desktop lalu ulangi."; exit 1 }

$script = @'
set -e
cd /w/firmware
echo "== kompilasi unity (C) =="
gcc -std=c99 -I test/unity -c test/unity/unity.c -o /tmp/unity.o
echo "== kompilasi logika + tes (C++17) =="
g++ -std=c++17 -Wall -Wextra -I include -I lib/logic -I test/unity \
    lib/logic/app_config.cpp lib/logic/session.cpp lib/logic/standby.cpp \
    lib/logic/overcurrent.cpp lib/logic/config_parse.cpp \
    test/test_logic.cpp /tmp/unity.o -o /tmp/hems_tests
echo "== jalankan tes =="
/tmp/hems_tests
'@

$script = $script -replace "`r`n", "`n"

# build image sekali (di-cache setelah itu)
$img = 'hems-native-tests:1'
$exists = & docker images -q $img
if (-not $exists) {
  Write-Host "Membangun image $img (sekali saja)..."
  docker build -t $img (Join-Path $PSScriptRoot '.') | Out-Host
  if ($LASTEXITCODE -ne 0) { Write-Error "gagal build image tes"; exit 1 }
}

docker run --rm -v "${repo}:/w" -w /w $img bash -lc $script
if ($LASTEXITCODE -ne 0) { Write-Error "TES GAGAL (exit $LASTEXITCODE)"; exit $LASTEXITCODE }
Write-Host "TES LULUS"

