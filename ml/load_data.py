#!/usr/bin/env python3
"""load_data.py — memuat data dari CSV ekspor atau MySQL.

Sumber:
  --csv data/sintetis.csv      (kolom: ts, session_id, device_id, v, i, p, pf, freq, relay, state, label_true, sumber)
  --mysql                      (ambil dari tabel energy_log; butuh env HEMS_DB_*)

Mengembalikan pandas.DataFrame dengan kolom baku + kolom `sumber`.
"""
from __future__ import annotations

import argparse
import os

import pandas as pd

REQUIRED = ["ts", "session_id", "v", "i", "p", "pf", "freq", "label_true"]


def from_csv(path: str) -> pd.DataFrame:
    df = pd.read_csv(path)
    if "sumber" not in df.columns:
        df["sumber"] = "nyata"
    return df


def from_mysql() -> pd.DataFrame:
    import pymysql  # impor lokal agar tidak wajib saat memakai CSV

    conn = pymysql.connect(
        host=os.environ.get("HEMS_DB_HOST", "127.0.0.1"),
        user=os.environ.get("HEMS_DB_USER", "hems_app"),
        password=os.environ.get("HEMS_DB_PASS", ""),
        database=os.environ.get("HEMS_DB_NAME", "hems"),
        charset="utf8mb4",
    )
    try:
        q = ("SELECT UNIX_TIMESTAMP(ts) AS ts, COALESCE(session_id,0) AS session_id, "
             "device_id, v, i, p, pf, freq, relay, state, label_true, label_pred "
             "FROM energy_log WHERE label_true IS NOT NULL ORDER BY ts")
        df = pd.read_sql(q, conn)
    finally:
        conn.close()
    df["sumber"] = "nyata"
    return df


def prepare(df: pd.DataFrame) -> pd.DataFrame:
    """Validasi kolom + isi session_id yang kosong berdasarkan jarak waktu."""
    missing = [c for c in REQUIRED if c not in df.columns]
    if missing:
        raise ValueError(f"kolom wajib tidak ada: {missing}")

    df = df.copy().sort_values("ts").reset_index(drop=True)
    if "session_id" not in df or df["session_id"].isna().all():
        gap = df["ts"].diff().fillna(0) > 300
        df["session_id"] = gap.cumsum() + 1
    else:
        df["session_id"] = df["session_id"].fillna(0).astype(int)
        df.loc[df["session_id"] == 0, "session_id"] = (
            (df["ts"].diff().fillna(0) > 300).cumsum() + 10_000
        )[df["session_id"] == 0]

    df["label_true"] = df["label_true"].fillna("tidak_diketahui")
    return df


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--csv")
    ap.add_argument("--mysql", action="store_true")
    args = ap.parse_args()

    if args.mysql:
        df = prepare(from_mysql())
    elif args.csv:
        df = prepare(from_csv(args.csv))
    else:
        ap.error("pilih --csv <file> atau --mysql")

    print(f"{len(df)} baris | sumber: {df['sumber'].unique().tolist()} "
          f"| sesi: {df['session_id'].nunique()} | kelas: {sorted(df['label_true'].unique())}")
    print(df.head(3).to_string())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
