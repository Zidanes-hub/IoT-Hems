# 03 — HARDWARE, PINOUT, DAN DAFTAR KOMPONEN

## 1. Mikrokontroler
ESP32 DevKit **30-pin, modul WROOM-32, USB-C** (papan kiri di foto). Cek tulisan di perisai logam: harus WROOM-32/32D/32E, **bukan WROVER** (di WROVER, GPIO16/17 dipakai PSRAM).
ESP32-S3 (N16R8) = cadangan; **jangan** dipakai karena GPIO 22–25 tidak ada dan GPIO 35–37 dipakai PSRAM.

## 2. Pinout (jangan diubah tanpa alasan)
| Fungsi | GPIO | Catatan |
|---|---|---|
| PZEM RX2 / TX2 (UART2) | 16 / 17 | TX PZEM → GPIO16 **lewat pembagi tegangan/level shifter** `[VERIFIKASI level]` |
| OLED SDA / SCL (I2C) | 21 / 22 | Mutex I2C. Chip SH1106 atau SSD1306 `[VERIFIKASI]`; gunakan U8g2 atau build flag |
| Relay | 26 | Aktif-high secara makro; **parameter `RELAY_ACTIVE_LOW`** untuk modul aktif-low |
| Buzzer aktif | 25 | Lewat transistor NPN + resistor 1 kΩ |
| LED WIFI (biru) | 18 | Status MQTT |
| LED ALARM (merah) | 19 | Trip |
| Tombol | 4 | Falling edge, `INPUT_PULLUP`, ISR `IRAM_ATTR` |
| Potensiometer (dummy) | 34 | **Hanya mode simulasi** (`USE_REAL_PZEM=0`) |
| LED PWR (hijau) | 3,3 V | Lewat resistor, selalu menyala |

Catatan: relay 2 kanal (fase dan netral) dipicu **bersamaan** dari GPIO26 (lewat driver). Posisi LED di panel depan kiri → kanan: merah, biru, hijau (sesuai mockup).

## 3. Anggaran daya 5 V (perkiraan kasar `[VERIFIKASI]`)
| Beban | ±mA |
|---|---|
| ESP32 saat WiFi aktif (puncak) | 250–350 |
| Relay 2 kanal (koil dua-duanya) | 140–180 |
| OLED 1,3 inci | 25–30 |
| Buzzer aktif | 30 |
| LED ×3 | 30 |
| PZEM sisi TTL | 10 |
| **Total terburuk** | **± 500–630** |

HLK-PM01 (5 V, 0,6 A) **mepet atau kurang**. Disarankan **HLK-5M05 (5 V 1 A)** `[VERIFIKASI ukuran dan spesifikasi]`, atau kurangi beban. Hitung ulang dari datasheet sebelum membeli.

## 4. Daftar komponen (Rencana B, tanpa PCB custom)
Kolom status diisi Zidane: ada / beli / cek.

**Kontrol dan tampilan**
| Komponen | Jml | Catatan | Status |
|---|---|---|---|
| ESP32 DevKit 30-pin | 1 | sudah ada | ada |
| OLED 1,3" I2C | 1 | cek chip | |
| LED 5 mm merah, biru, hijau | 3 | + resistor 330 Ω ×3 | |
| Tombol tekan panel | 1 | aktuator plastik | |
| Buzzer aktif 5 V | 1 | + NPN 2N2222/BC547 + 1 kΩ | |
| Modul relay 2 kanal 5 V 10 A | 1 | cek aktif-high/low; cek jarak isolasi | |
| Level shifter 3,3↔5 V atau pembagi 10k/20k | 1 | jalur PZEM TX | |
| Dioda Schottky 1N5819 | 1 | OR-ing 5 V | |
| Kapasitor 100 µF + 100 nF | beberapa | dekat ESP32/relay | |
| Perfboard besar, header female (ESP32, PZEM), jumper, kabel silikon 22 AWG, heat shrink | | | |

**Pengukuran dan daya**
| Komponen | Jml | Catatan |
|---|---|---|
| PZEM-004T v3.0 **varian 10 A** | 1 | `[VERIFIKASI]` shunt vs CT |
| Modul catu 5 V (HLK-5M05 atau HLK-PM01) | 1 | lihat bagian 3 |
| Fuse holder tertutup 5×20 mm | 3 | |
| Fuse 10 A | 2 (+ cadangan) | |
| Fuse 1 A | 1 | `[VERIFIKASI nilai]` |
| MOV 14D471K | 1 | |
| Wago 221/222 atau terminal block 5,08 mm 3 kutub | 2–3 | |
| Ferrule 1,0 dan 1,5 mm² + crimper | | |

**Kabel dan konektor AC**
| Komponen | Catatan |
|---|---|
| Steker Schuko siku + kabel 3 inti 1,0–1,5 mm² (±1 m) | |
| Kabel serabut cokelat, biru, hijau-kuning (±2 m) | internal |
| Cable gland PG11 (cocokkan diameter kabel), grommet karet, spiral wrap, cable tie + mount | |

**Stopkontak dan casing**
| Komponen | Catatan |
|---|---|
| Stopkontak Schneider hitam 1 gang + doos | ±86×86 mm, tebal ±30–48 mm tergantung doos `[VERIFIKASI dengan mengukur]` |
| Casing ABS/PC tahan api atau cetak | belum diputuskan |
| Standoff M3 + baut | |

**Alat dan keselamatan:** multimeter, jangka sorong, wire stripper, tang potong, solder + timah, obeng kecil, **watt meter plug-in** (pembanding PZEM), lampu 5 W, kabel USB-C, stopkontak berpengaman (MCB/RCD atau power strip bersekring), tespen.

## 5. Yang harus diukur setelah barang datang
1. Stopkontak + doos: lebar, tinggi, kedalaman, posisi knockout, titik skrup pelat, diameter lubang soket.
2. Tiap modul: panjang × lebar × tinggi total (termasuk header).
3. OLED: ukuran papan, area tampil, posisi lubang baut, chip driver.
4. Konsumsi internal alat (target 1,0–1,5 W belum terukur).
