# INFRA — Mosquitto (auth) + Node-RED (login) + MySQL (internal)

Acuan: `docs/claude-rule/06_MQTT_NODERED_DATABASE.md`

## Yang WAJIB dilakukan sebelum `docker compose up`

```powershell
cd infra
Copy-Item .env.example .env          # lalu edit: semua password & HEMS_ADMIN_HASH
powershell -ExecutionPolicy Bypass -File scripts\make_mosquitto_passwd.ps1
```

`.env` dan `mosquitto/passwd` **tidak boleh** di-commit (sudah ada di `.gitignore`).

### Membuat hash password editor Node-RED
```powershell
docker run --rm -it nodered/node-red npx node-red-admin hash-pw
# salin hasil (mulai dengan $2b$...) ke HEMS_ADMIN_HASH di .env
```

## Menjalankan

```powershell
cd infra
docker compose up -d
docker compose ps
docker compose logs -f mosquitto
```

| Layanan | Akses | Catatan |
|---|---|---|
| Mosquitto | `mqtt://<host>:1883` | **wajib** user/password (allow_anonymous false) |
| Node-RED | `http://<host>:1880` | editor diberi login (adminAuth dari `.env`) |
| MySQL | **hanya di jaringan `hemsnet`** | sengaja tanpa `ports:` — jangan dibuka ke publik |

## Uji penerimaan (docs 06 §4)

| # | Uji | Cara | Harapan |
|---|---|---|---|
| 1 | Publish telemetri | `python scripts\test_mqtt.py --user nodered --password ...` | pesan diterima kembali, `HASIL: LULUS` |
| 2 | `/cmd` | sama seperti #1 | Node-RED menerima `OFF` |
| 3 | ACL viewer | `--user viewer --expect-deny` | pesan tidak sampai ke pelanggan lain |
| 4 | MySQL tidak publik | `Test-NetConnection <host> -Port 3306` dari luar | gagal tersambung |

Instal dependensi uji: `pip install paho-mqtt`.

## Akses MySQL dari dalam compose

```powershell
docker compose exec mysql mysql -u hems_app -p hems -e "SHOW TABLES; SELECT COUNT(*) FROM energy_log;"
```

Zona waktu: data disimpan **UTC**. Untuk tampilan WIB selalu pakai
`CONVERT_TZ(ts,'+00:00','+07:00')` (jangan pakai nama zona — tabel zona bisa kosong).

## View yang tersedia (lihat `mysql/views.sql`)

`v_biaya_harian`, `v_biaya_mingguan`, `v_biaya_bulanan`, `v_biaya_tahunan`,
`v_biaya_per_perangkat`, `v_peringkat_boros`, `v_sesi_berjalan`.

> ⚠️ **Label proyeksi:** view bulanan/tahunan punya kolom `is_proyeksi = 1` dan `catatan`.
> Dashboard **wajib** menampilkan label "PROYEKSI/SIMULASI" pada grafik bulan/tahun,
> karena data nyata hanya ±1 minggu.

## TLS / port 8883

Belum aktif. Aktifkan hanya bila sudah punya domain + sertifikat (Let's Encrypt):
buka blok `listener 8883` di `mosquitto/mosquitto.conf`, taruh `ca.crt/server.crt/server.key`
di `mosquitto/certs/`, lalu tambahkan volume mount. `[VERIFIKASI]` bila VPS belum ada.

## Tanpa Docker (pengembangan lokal)

| Layanan | Alternatif |
|---|---|
| Mosquitto | install Mosquitto for Windows, pakai `mosquitto.conf` yang sama (path disesuaikan) |
| MySQL | MySQL Community Server 8 lokal; jalankan `schema.sql` lalu `views.sql` |
| Node-RED | `npm i -g node-red` (butuh izin) atau pakai akun Node-RED kampus |

Hati-hati: bila memakai layanan kampus, **jangan** mengubah nama topik/field (kontrak ada di docs 05 §5).
