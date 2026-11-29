# 07 — LSTM PENGENALAN PERANGKAT (KLASIFIKASI, BUKAN PERAMALAN)

## 1. Tujuan
Dari pola daya **setelah perangkat dicolok**, tentukan kelas: `charger_laptop`, `charger_hp`, `kipas`, `lampu`, `tidak_ada`. Hasil dipakai untuk label otomatis di dashboard dan OLED, biaya per perangkat, dan (opsional) ambang standby per profil. Pelatihan dan inferensi berjalan di **PC/laptop/server**, **bukan di ESP32**.

## 2. Aturan kejujuran (wajib)
- Jangan menjanjikan akurasi sebelum melihat data nyata.
- Bila LSTM tidak lebih baik dari baseline, itu **temuan sah**, laporkan apa adanya.
- Data **sintetis** hanya untuk menguji pipeline. Semua keluaran dari data sintetis diberi catatan **"BUKAN HASIL NYATA"**.
- Peramalan daya tidak dikerjakan (pengembangan lanjut).
- Konteks berbeda dari Lin et al. (2022): kita tidak punya harmonisa arus (PZEM), data hanya ±1 minggu.

## 3. Data dan fitur
- Sumber: `energy_log` (mentah ±5 s) dan `sessions`, dengan `label_true` dari dropdown.
- Fitur: `P, I, V, PF`, turunan `S = V·I`, `Q ≈ √(S² − P²)` (aman terhadap nilai negatif kecil), dan perubahan daya (`ΔP`).
- Jendela: beberapa menit pertama sesi pada resolusi ±5 s. **Ukuran jendela diputuskan dari data** (parameter, jangan terkode).
- Risiko tertukar: charger HP mendekati penuh vs lampu 5 W (daya mirip); pembeda utama PF dan pola waktu. Kipas dengan beberapa kecepatan: satu kelas atau dipecah (belum diputuskan; buat sebagai opsi).

## 4. Model dan evaluasi
- **Baseline:** aturan ambang dan Random Forest dengan fitur statistik (rata-rata, simpangan baku, tren, PF, Q).
- **LSTM kecil** (satu atau dua lapis; ringan agar bisa jalan di laptop).
- **Metrik:** akurasi, **macro-F1**, **confusion matrix**.
- **Pembagian data per sesi/blok waktu.** **Dilarang** mengacak jendela dari sesi yang sama ke train dan test (kebocoran). Data Tahap Auto Cut-Off dapat dipakai sebagai uji tambahan bila kualitasnya baik.
- Seed tetap; simpan konfigurasi dan hasil agar bisa diulang.

## 5. Struktur `ml/`
```
ml/
├─ gen_sintetis.py    (profil daya sintetis berlabel "sintetis")
├─ load_data.py       (MySQL atau CSV)
├─ windowing.py
├─ split.py           (per sesi)
├─ baseline.py        (ambang + Random Forest)
├─ lstm.py
├─ evaluate.py        (akurasi, macro-F1, confusion matrix, simpan PNG/CSV)
├─ infer_mqtt.py      (subscribe telemetri → klasifikasi sesi berjalan → publish /device)
├─ requirements.txt
└─ README.md
```
`infer_mqtt.py`: berlangganan `/telemetry` dan `/event`, mengklasifikasi sesi berjalan, menerbitkan `{"label","conf","ts"}` ke `/device`. Bila jaringan putus, OLED menampilkan "-". Bila server kampus tidak bisa menjalankan Python: **fallback** evaluasi offline + demo dari laptop.

## 6. Penerimaan
1. `gen_sintetis.py` menghasilkan CSV dengan kolom sama dengan ekspor `energy_log`.
2. Pipeline berjalan ujung ke ujung pada data sintetis; confusion matrix tersimpan.
3. Tes memastikan **tidak ada** jendela dari satu sesi yang sama di train dan test.
4. Setiap berkas hasil memuat penanda sumber data (`sintetis`/`nyata`).
