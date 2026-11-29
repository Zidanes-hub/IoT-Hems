#!/usr/bin/env python3
"""gen_sintetis.py — pembangkit data SINTETIS untuk menguji pipeline.

⚠️ SEMUA data yang dihasilkan berkas ini adalah SINTETIS (bukan hasil pengukuran).
   Setiap berkas keluaran memuat kolom `sumber = sintetis`.

Kolom CSV mengikuti ekspor `energy_log` (+ session_id + label_true + sumber):
  ts, session_id, device_id, v, i, p, pf, freq, relay, state, label_true, sumber

Pemakaian:
  python gen_sintetis.py --out data/sintetis.csv --sessions 40 --seed 42
"""
from __future__ import annotations

import argparse
import csv
import math
import random
from pathlib import Path

CLASSES = ("charger_laptop", "charger_hp", "kipas", "lampu", "tidak_ada")

# profil tiap kelas: (daya awal W, daya tunak W, tau detik, pf)  -> nilai SEMENTARA
PROFILE = {
    "charger_laptop": (28.0, 42.0, 90.0, 0.55),
    "charger_hp":     (4.0, 6.5, 70.0, 0.48),
    "kipas":          (12.0, 15.0, 6.0, 0.92),
    "lampu":          (5.0, 5.0, 0.5, 0.97),
    "tidak_ada":      (0.4, 0.3, 1.0, 0.20),   # standby/kosong
}


def session_samples(rng: random.Random, label: str, dur_s: int, dt: int = 5):
    p0, p1, tau, pf0 = PROFILE[label]
    out = []
    for k in range(int(dur_s / dt)):
        t = k * dt
        p = p1 + (p0 - p1) * math.exp(-t / tau) if tau > 0 else p1
        p *= rng.uniform(0.94, 1.06)                       # derau ±6 %
        if label == "charger_hp":                          # mendekati penuh → daya turun
            p *= max(0.25, 1.0 - 0.55 * (t / max(dur_s, 1)))
        v = 220.0 + rng.uniform(-3.0, 3.0)
        pf = max(0.05, min(1.0, pf0 + rng.uniform(-0.05, 0.05)))
        i = p / (v * max(pf, 0.05)) if v > 0 else 0.0
        out.append(dict(v=round(v, 2), i=round(i, 4), p=round(p, 2),
                        pf=round(pf, 3), freq=round(50.0 + rng.uniform(-0.1, 0.1), 2),
                        ts=t))
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="data/sintetis.csv")
    ap.add_argument("--sessions", type=int, default=40)
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--dt", type=int, default=5, help="jarak sampel (detik)")
    args = ap.parse_args()

    rng = random.Random(args.seed)
    path = Path(args.out)
    path.parent.mkdir(parents=True, exist_ok=True)

    t0 = 1_764_547_200             # epoch tetap agar hasil bisa direproduksi
    rows = []
    for sid in range(1, args.sessions + 1):
        label = CLASSES[(sid - 1) % len(CLASSES)]
        dur = rng.choice([120, 180, 240, 300])
        day_offset = (sid - 1) * 3600
        for s in session_samples(rng, label, dur, args.dt):
            rows.append({
                "ts": t0 + day_offset + s["ts"],
                "session_id": sid,
                "device_id": "plug01",
                "v": s["v"], "i": s["i"], "p": s["p"],
                "pf": s["pf"], "freq": s["freq"],
                "relay": 1,
                "state": 0,
                "label_true": label,
                "sumber": "sintetis",
            })

    cols = ["ts", "session_id", "device_id", "v", "i", "p", "pf", "freq",
            "relay", "state", "label_true", "sumber"]
    with path.open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=cols)
        w.writeheader()
        w.writerows(rows)

    per = {}
    for r in rows:
        per[r["label_true"]] = per.get(r["label_true"], 0) + 1
    print(f"OK {len(rows)} baris, {args.sessions} sesi -> {path}")
    for k, v in per.items():
        print(f"   {k}: {v} sampel")
    print("PERINGATAN: data SINTETIS - BUKAN HASIL NYATA")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
