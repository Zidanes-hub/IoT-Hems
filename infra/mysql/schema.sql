-- schema.sql — skema MySQL HEMS (docs 06 §2)
-- Waktu disimpan dalam UTC (DATETIME(3)); tampilkan WIB dengan CONVERT_TZ(...,'+00:00','+07:00')
-- dibuat otomatis oleh container MySQL saat pertama kali start.

CREATE TABLE IF NOT EXISTS energy_log (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  ts DATETIME(3) NOT NULL,
  device_id VARCHAR(40) NOT NULL,
  v FLOAT, i FLOAT, p FLOAT, pf FLOAT, freq FLOAT,
  kwh FLOAT, relay TINYINT(1), state VARCHAR(20),
  session_id BIGINT NULL,
  label_true VARCHAR(30) NULL,
  label_pred VARCHAR(30) NULL,
  INDEX idx_dev_ts (device_id, ts)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS sessions (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  device_id VARCHAR(40) NOT NULL,
  start_ts DATETIME(3),
  end_ts DATETIME(3) NULL,
  kwh FLOAT, tarif FLOAT, cost_rp FLOAT,
  label_true VARCHAR(30) NULL,
  label_pred VARCHAR(30) NULL,
  conf FLOAT NULL,
  INDEX idx_sess_start (device_id, start_ts)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS events (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  ts DATETIME(3) NOT NULL,
  device_id VARCHAR(40) NOT NULL,
  type VARCHAR(30) NOT NULL,
  detail JSON NULL,
  INDEX idx_ev (device_id, ts)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
