#!/usr/bin/env python3
"""run_pipeline.py — jalankan pipeline ujung-ke-ujung pada data SINTETIS.

Urutan: generator -> load -> windowing -> split per sesi -> baseline aturan ->
Random Forest -> LSTM (bila PyTorch ada) -> evaluasi (confusion matrix + CSV).

Contoh:
  python run_pipeline.py --sessions 40 --win 24 --stride 12 --seed 42
"""
from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))

import baseline
import evaluate
import gen_sintetis  # noqa: F401  (dipakai lewat subprocess agar argumen konsisten)
import load_data
import lstm as lstm_mod
import split as split_mod
import windowing


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--csv", default=None, help="pakai CSV yang sudah ada")
    ap.add_argument("--sessions", type=int, default=40)
    ap.add_argument("--win", type=int, default=24, help="panjang jendela (sampel)")
    ap.add_argument("--stride", type=int, default=12)
    ap.add_argument("--test-frac", type=float, default=0.3)
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--out", default="out")
    ap.add_argument("--epochs", type=int, default=30)
    args = ap.parse_args()

    # 1) data
    if args.csv:
        csv_path = args.csv
        sumber = "nyata" if "sintetis" not in csv_path else "sintetis"
    else:
        csv_path = "data/sintetis.csv"
        if not Path(csv_path).exists():
            print(f"[1/6] membuat data sintetis ({args.sessions} sesi)...")
            subprocess.run([sys.executable, "gen_sintetis.py", "--out", csv_path,
                            "--sessions", str(args.sessions), "--seed", str(args.seed)],
                           check=True)
        sumber = "sintetis"

    print(f"[2/6] memuat {csv_path} (sumber={sumber})")
    df = load_data.prepare(load_data.from_csv(csv_path))

    print(f"[3/6] windowing win={args.win} stride={args.stride}")
    ws = windowing.make_windows(df, win=args.win, stride=args.stride)

    print(f"[4/6] split per sesi (test={args.test_frac:.0%}, stratifikasi kelas)")
    sp = split_mod.split_by_session(ws.sid, test_frac=args.test_frac,
                                    seed=args.seed, stratify_by=ws.y)
    split_mod.assert_disjoint(sp)
    print(f"      sesi train: {len(sp.train_sessions)} | test: {len(sp.test_sessions)}"
          f" | jendela train: {len(sp.train_idx)} | test: {len(sp.test_idx)}")
    missing = set(ws.classes) - set(ws.y[sp.test_idx])
    if missing:
        print(f"      [catatan] kelas tidak muncul di test: {sorted(missing)} "
              f"(jumlah sesi terlalu sedikit)")

    Xtr, Xte = ws.X[sp.train_idx], ws.X[sp.test_idx]
    ytr, yte = ws.y[sp.train_idx], ws.y[sp.test_idx]

    results: list[dict] = []

    print("[5/6] baseline: aturan ambang")
    rule = baseline.RuleThreshold().fit(Xtr, ytr)
    results.append(evaluate.evaluate("aturan-ambang", yte, rule.predict(Xte),
                                     ws.classes, args.out, sumber))

    print("      baseline: Random Forest")
    Str, Ste = windowing.stats_features(Xtr), windowing.stats_features(Xte)
    rf = baseline.train_rf(Str, ytr, seed=args.seed)
    results.append(evaluate.evaluate("random-forest", yte, rf.predict(Ste),
                                     ws.classes, args.out, sumber,
                                     extra={"params": baseline.rf_param_text(rf)}))

    if lstm_mod.TORCH_AVAILABLE:
        print(f"[6/6] LSTM kecil ({args.epochs} epoch)")
        model, enc, hist = lstm_mod.train_lstm(Xtr, ytr, ws.classes,
                                               epochs=args.epochs, seed=args.seed,
                                               verbose=True)
        pred = lstm_mod.predict_lstm(model, enc, Xte)
        results.append(evaluate.evaluate("lstm", yte, pred, ws.classes, args.out, sumber,
                                         extra={"epochs": args.epochs,
                                                "final_loss": round(hist[-1], 4)}))
        import torch
        torch.save({"state": model.state_dict(), "classes": ws.classes},
                   Path(args.out) / f"lstm_{sumber}.pt")
    else:
        print("[6/6] LSTM DILEWATI: PyTorch belum terpasang "
              "(pip install torch --index-url https://download.pytorch.org/whl/cpu)")

    evaluate.print_summary(results)
    print(f"\nHasil tersimpan di: {Path(args.out).resolve()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
