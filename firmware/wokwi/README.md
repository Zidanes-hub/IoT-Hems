# WOKWI — uji logika firmware TANPA hardware (online)

Folder ini membuat firmware bisa dicoba di **wokwi.com** (gratis, di browser, juga di HP).
Yang diuji di sini **hanya logika**: mesin status standby, sesi, dan trip overcurrent.
WiFi/MQTT/PZEM **tidak** disimulasikan — itu tetap diuji di perangkat asli.

## Isi

| Berkas | Keterangan |
|---|---|
| `hems_logic/hems_logic.ino` | sketch demo: mensimulasikan urutan daya & arus |
| `hems_logic/diagram.json` | board ESP32 DevKit V1, tanpa komponen lain |
| `hems_logic/*.h`, `*.cpp` | **salinan** dari `firmware/lib/logic/` (dibuat oleh `bundle.ps1`) |
| `bundle.ps1` | menyalin logika + mengompilasi (memastikan tidak error) |

## Skenario demo (otomatis, tanpa interaksi)

| Waktu | Kondisi | Yang harus muncul di Serial |
|---|---|---|
| 0–5 s | beban 10 W | `[SESI] session_start` · state `ACTIVE` |
| 5–9 s | daya 0,2 W | `ACTIVE -> STANDBY_PENDING -> CUT` (jendela 3 s) |
| 9–13 s | arus 12 A | `[TRIP] overcurrent latch` → relay OFF |
| 13 s+ | normal 8 W | `[RESET] alarm direset` · state kembali `ACTIVE` |

## Cara pakai (5 menit)

```powershell
powershell -ExecutionPolicy Bypass -File firmware\wokwi\bundle.ps1
```

Lalu di browser:
1. <https://wokwi.com/projects/new/esp32>
2. Tab `sketch.ino` → **ganti seluruh isi** dengan `hems_logic/hems_logic.ino`
3. Tambahkan berkas (ikon **+** di panel berkas), isinya ambil dari folder `hems_logic/`:
   `app_config.h` · `app_config.cpp` · `session.h` · `session.cpp` · `standby.h` · `standby.cpp` · `overcurrent.h` · `overcurrent.cpp`
4. Tab `diagram.json` → ganti dengan isi `hems_logic/diagram.json`
5. **Play** → buka **Serial Monitor** (115200)

## Yang perlu dicatat di laporan

- Hasil Wokwi = **simulasi logika**, **bukan** uji perangkat.
- Parameter dipercepat (jendela standby 3 s) supaya demo cepat; di firmware asli `dur_min` = 5 menit.
- Wokwi tidak membuktikan: pembacaan PZEM, relay nyata, keselamatan 220 V, akurasi kWh.

## Catatan

Skrip `bundle.ps1` **menyalin ulang** berkas logika setiap dijalankan. Jangan edit salinan di
folder ini — edit sumbernya di `firmware/lib/logic/`, lalu jalankan `bundle.ps1` lagi.
