# NODE-RED — flows & data uji

Acuan: `docs/claude-rule/06_MQTT_NODERED_DATABASE.md` §3

## Isi folder

| Berkas | Keterangan |
|---|---|
| `flows.json` | hasil `python gen_flows.py` (94 node, 8 tab) |
| `gen_flows.py` | **sumber** flows. Edit di sini lalu jalankan ulang (JSON dijamin valid) |
| `settings.js` | contoh `adminAuth` (wajib login editor) |
| `test_payloads/*.json` | data uji untuk menyuntik tanpa perangkat |

## Tab yang tersedia

`ingest` · `sesi_dan_event` · `kontrol` · `label_kebenaran` · `dashboard` · `alarm` · `ekspor` · `cadangan_supabase`

## Palet yang harus dipasang (Manage Palette → Install)

| Palet | Dipakai untuk |
|---|---|
| `node-red-dashboard` (dashboard klasik) | semua node `ui_*` |
| `node-red-node-mysql` | node `MySQLdatabase` |

Node bawaan yang dipakai: `mqtt in/out`, `function`, `change`, `switch`, `inject`, `comment`, `file`, `http request`.

## Variabel lingkungan (dibaca dari `infra/.env`)

| Variabel | Dipakai |
|---|---|
| `HEMS_MQTT_HOST` / `HEMS_MQTT_PORT` / `HEMS_MQTT_USER` / `HEMS_MQTT_PASS` | broker |
| `HEMS_DB_HOST` / `HEMS_DB_NAME` / `HEMS_DB_USER` / `HEMS_DB_PASS` | MySQL |
| `HEMS_ADMIN_HASH` | hash password editor |
| `HEMS_SUPABASE_*` | cadangan opsional (default nonaktif) |

> Di Node-RED, `${VAR}` pada node config dibaca dari environment container.
> Kalau dijalankan **tanpa** Docker (Node-RED lokal), ganti `${...}` dengan nilai asli
> lewat editor (jangan pernah commit nilai asli).

## Cara import

1. Buka Node-RED → menu **≡** → **Import** → pilih `flows.json` → **Import**.
2. Periksa node `mqtt-broker` & `MySQLdatabase` → pastikan host/user benar.
3. **Deploy**.
4. Buka dashboard: `http://<host>:1880/ui`

## Uji tanpa perangkat

Kirim payload contoh (mis. dari PowerShell + `mosquitto_pub`, atau node `inject`
sementara). Contoh dengan Python:

```python
import json, pathlib, paho.mqtt.publish as pub
payload = json.loads(pathlib.Path("test_payloads/01_telemetry_normal.json").read_text())
pub.single("hems/zidane-doni/plug01/telemetry", json.dumps(payload),
           hostname="localhost", auth={"username": "nodered", "password": "***"})
```

## Daftar periksa penerimaan (docs 06 §4)

- [ ] telemetri uji → baris baru di `energy_log`, gauge & chart bergerak
- [ ] `session_start` lalu `session_end` → **satu** baris `sessions` dengan kWh & Rp
- [ ] ubah `tarif` di dashboard → pesan **retained** di `/config`, Rp ikut berubah
- [ ] tombol ON/OFF/RESET → teks tepat di `/cmd`
- [ ] user `viewer` **tidak** bisa publish
- [ ] port 3306 tidak terjangkau dari luar compose

## Catatan penting

- **Label proyeksi:** grafik bulan/tahun diberi nama "PROYEKSI" karena data nyata hanya ±1 minggu.
- `label_true` diambil dari tab **label_kebenaran** (dropdown) dan ditempel ke setiap baris.
- `label_pred` diisi dari topik `/device` oleh skrip LSTM (`ml/infer_mqtt.py`).
- Jangan mengubah nama topik/field: itu kontrak firmware (`docs/claude-rule/05` §5).
