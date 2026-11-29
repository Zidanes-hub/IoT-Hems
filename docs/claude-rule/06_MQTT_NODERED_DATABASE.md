# 06 — MQTT, NODE-RED, DATABASE, INFRASTRUKTUR

Kontrak topik dan field ada di `05_FIRMWARE_V3.md` bagian 5. Jangan mengubah nama.

## 1. Infrastruktur (VPS, satu `docker-compose.yml`)
| Layanan | Image | Port |
|---|---|---|
| Mosquitto | `eclipse-mosquitto:2` | 1883 (dan 8883 TLS bila domain tersedia `[VERIFIKASI]`) |
| Node-RED | `nodered/node-red` | 1880 (diberi login) |
| MySQL | `mysql:8` | **tidak dibuka ke publik** (hanya jaringan internal compose) |
Firewall (UFW): buka hanya port yang dipakai. Jika Docker tidak tersedia di laptop, sediakan panduan instal manual untuk pengembangan lokal. Kredensial lewat `.env` (tidak di git).

### `mosquitto.conf`
```
listener 1883
allow_anonymous false
password_file /mosquitto/config/passwd
acl_file /mosquitto/config/acl
persistence true
persistence_location /mosquitto/data/
```
### `acl` (usulan)
```
user esp32_plug01
topic write hems/zidane-doni/plug01/telemetry
topic write hems/zidane-doni/plug01/status
topic write hems/zidane-doni/plug01/alarm
topic write hems/zidane-doni/plug01/event
topic write hems/zidane-doni/plug01/lwt
topic read  hems/zidane-doni/plug01/cmd
topic read  hems/zidane-doni/plug01/config
topic read  hems/zidane-doni/plug01/device

user nodered
topic readwrite hems/zidane-doni/#

user viewer
topic read hems/zidane-doni/#
```
`viewer` = akses baca untuk Pak Simon (bila diizinkan).

## 2. Skema MySQL (`infra/schema.sql`)
Simpan waktu dalam **UTC** (`DATETIME(3)`); tampilkan Asia/Jakarta (UTC+7) lewat `CONVERT_TZ(ts,'+00:00','+07:00')` (bukan nama zona, tabel zona bisa kosong).
```sql
CREATE TABLE energy_log (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  ts DATETIME(3) NOT NULL,
  device_id VARCHAR(40) NOT NULL,
  v FLOAT, i FLOAT, p FLOAT, pf FLOAT, freq FLOAT,
  kwh FLOAT, relay TINYINT(1), state VARCHAR(20),
  session_id BIGINT NULL,
  label_true VARCHAR(30) NULL,
  label_pred VARCHAR(30) NULL,
  INDEX idx_dev_ts (device_id, ts)
);
CREATE TABLE sessions (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  device_id VARCHAR(40) NOT NULL,
  start_ts DATETIME(3), end_ts DATETIME(3) NULL,
  kwh FLOAT, tarif FLOAT, cost_rp FLOAT,
  label_true VARCHAR(30) NULL, label_pred VARCHAR(30) NULL, conf FLOAT NULL
);
CREATE TABLE events (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  ts DATETIME(3) NOT NULL,
  device_id VARCHAR(40) NOT NULL,
  type VARCHAR(30) NOT NULL,
  detail JSON NULL,
  INDEX idx_ev (device_id, ts)
);
```
Selama logging simpan **data mentah ±5 s**. 7 hari ≈ 120.960 baris. Biaya ditampilkan dengan **tarif aktif**; tarif tiap sesi tetap disimpan.

### Views (`infra/views.sql`)
Biaya dari `sessions`: harian `DATE(CONVERT_TZ(start_ts,'+00:00','+07:00'))`, mingguan `YEARWEEK(...,3)`, bulanan `DATE_FORMAT(...,'%Y-%m')`, tahunan `YEAR(...)`, plus per `label_true`/`label_pred`. View peringkat perangkat paling boros. **Data nyata hanya ±1 minggu**: bulan/tahun adalah **proyeksi** dan view/dashboard harus berlabel "PROYEKSI/SIMULASI".

## 3. Node-RED
Palet (`[VERIFIKASI versi Node-RED]`): `node-red-dashboard` (klasik), `node-red-node-mysql` (atau `node-red-contrib-mysql`), serta node MQTT bawaan. Editor Node-RED diberi `adminAuth`.

| Tab | Isi |
|---|---|
| `ingest` | `mqtt in` `/telemetry` → function (validasi, tambah label aktif) → insert `energy_log` |
| `sesi_dan_event` | `/event`: `session_start` → insert `sessions`; `session_end` → update `sessions` (kWh, Rp); semua event → `events` |
| `dashboard` | Gauge V dan I, chart daya, indikator relay, perangkat terdeteksi, Rp sesi dan Rp hari ini, grafik hari/minggu/bulan/tahun (label proyeksi), biaya per perangkat |
| `kontrol` | Tombol ON/OFF/RESET → `/cmd`; form `tarif`, `mode`, `thr_w`, `dur_min`, `trip_a`, `trip_ms`, `remote_on` → publish **retained** `/config` |
| `label_kebenaran` | Dropdown **perangkat aktif** (`charger_laptop`, `charger_hp`, `kipas`, `lampu`, `tidak_ada`) yang ditempel ke `energy_log` dan `sessions` selama logging |
| `cadangan_supabase` | Cron tiap jam: kirim data jam terakhir lewat HTTP REST (opsional; token di environment) |
| `alarm` | Panel alarm dan riwayat event (trip, cut-off, sesi); LWT offline → peringatan |
| `ekspor` | Ekspor CSV `energy_log`/`sessions` untuk pelatihan LSTM |

Sediakan data uji `nodered/test_payloads/*.json` (telemetri normal, sesi, standby, overcurrent, `sensor_ok=false`).

## 4. Pemeriksaan penerimaan
1. Publish telemetri uji → baris muncul di `energy_log` dan chart.
2. `session_start` dan `session_end` → satu baris `sessions` berisi kWh dan Rp benar.
3. Ubah `tarif` di dashboard → pesan **retained** di `/config`; Rp berubah.
4. Tombol RESET/ON/OFF mengirim teks tepat ke `/cmd`.
5. Pengguna `viewer` tidak bisa publish.
6. Port MySQL tidak terjangkau dari luar compose.

## 5. Keamanan
Mosquitto berautentikasi; MySQL internal; Node-RED login; rahasia di `.env`; Supabase hanya cadangan. Pak Simon: baca saja.
