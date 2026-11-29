-- views.sql — ringkasan biaya (docs 06 §2)
-- PENTING: data nyata hanya ±1 minggu. Semua view bulanan/tahunan adalah PROYEKSI/SIMULASI.
-- Kolom `is_proyeksi` = 1 menandai baris proyeksi agar dashboard memberi label.

-- ---------- harian (nyata) ----------
CREATE OR REPLACE VIEW v_biaya_harian AS
SELECT
  device_id,
  DATE(CONVERT_TZ(start_ts, '+00:00', '+07:00')) AS tanggal_wib,
  COUNT(*)              AS jumlah_sesi,
  SUM(kwh)              AS kwh,
  SUM(cost_rp)          AS cost_rp,
  CAST(0 AS TINYINT)    AS is_proyeksi
FROM sessions
WHERE start_ts IS NOT NULL
GROUP BY device_id, tanggal_wib;

-- ---------- mingguan (nyata) ----------
CREATE OR REPLACE VIEW v_biaya_mingguan AS
SELECT
  device_id,
  YEARWEEK(CONVERT_TZ(start_ts, '+00:00', '+07:00'), 3) AS tahun_minggu,
  COUNT(*)           AS jumlah_sesi,
  SUM(kwh)           AS kwh,
  SUM(cost_rp)       AS cost_rp,
  CAST(0 AS TINYINT) AS is_proyeksi
FROM sessions
WHERE start_ts IS NOT NULL
GROUP BY device_id, tahun_minggu;

-- ---------- bulanan (PROYEKSI) ----------
CREATE OR REPLACE VIEW v_biaya_bulanan AS
SELECT
  device_id,
  DATE_FORMAT(CONVERT_TZ(start_ts, '+00:00', '+07:00'), '%Y-%m') AS bulan,
  COUNT(*)           AS jumlah_sesi,
  SUM(kwh)           AS kwh,
  SUM(cost_rp)       AS cost_rp,
  CAST(1 AS TINYINT) AS is_proyeksi,
  'PROYEKSI dari data <= 1 minggu (bukan hasil pengukuran sebulan)' AS catatan
FROM sessions
WHERE start_ts IS NOT NULL
GROUP BY device_id, bulan;

-- ---------- tahunan (PROYEKSI) ----------
CREATE OR REPLACE VIEW v_biaya_tahunan AS
SELECT
  device_id,
  YEAR(CONVERT_TZ(start_ts, '+00:00', '+07:00')) AS tahun,
  COUNT(*)           AS jumlah_sesi,
  SUM(kwh)           AS kwh,
  SUM(cost_rp)       AS cost_rp,
  CAST(1 AS TINYINT) AS is_proyeksi,
  'PROYEKSI dari data <= 1 minggu (bukan hasil pengukuran setahun)' AS catatan
FROM sessions
WHERE start_ts IS NOT NULL
GROUP BY device_id, tahun;

-- ---------- biaya per perangkat (label kebenaran) ----------
CREATE OR REPLACE VIEW v_biaya_per_perangkat AS
SELECT
  device_id,
  COALESCE(label_true, 'tidak_diketahui') AS perangkat,
  COUNT(*)      AS jumlah_sesi,
  SUM(kwh)      AS kwh,
  SUM(cost_rp)  AS cost_rp,
  AVG(cost_rp)  AS rata_rata_rp_per_sesi
FROM sessions
WHERE start_ts IS NOT NULL
GROUP BY device_id, perangkat;

-- ---------- peringkat paling boros ----------
CREATE OR REPLACE VIEW v_peringkat_boros AS
SELECT
  perangkat, device_id, jumlah_sesi, kwh, cost_rp
FROM v_biaya_per_perangkat
ORDER BY cost_rp DESC;

-- ---------- sesi berjalan (untuk dashboard realtime) ----------
CREATE OR REPLACE VIEW v_sesi_berjalan AS
SELECT id, device_id, start_ts, kwh, tarif, cost_rp, label_true, label_pred, conf
FROM sessions
WHERE end_ts IS NULL
ORDER BY start_ts DESC;
