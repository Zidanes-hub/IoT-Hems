#!/usr/bin/env python3
"""evaluate.py — metrik & confusion matrix (akurasi, macro-F1).

Semua berkas hasil memuat penanda sumber data (`sumber`) dan peringatan
"BUKAN HASIL NYATA" bila data sintetis (docs 07 §6 poin 4).
"""
from __future__ import annotations

import csv
import json
from datetime import datetime, timezone
from pathlib import Path

import numpy as np


def _metrics(y_true, y_pred, classes) -> dict:
    from sklearn.metrics import accuracy_score, confusion_matrix, f1_score, precision_recall_fscore_support

    labels = list(classes)
    cm = confusion_matrix(y_true, y_pred, labels=labels)
    p, r, f, s = precision_recall_fscore_support(
        y_true, y_pred, labels=labels, zero_division=0)
    return {
        "accuracy": float(accuracy_score(y_true, y_pred)),
        "macro_f1": float(f1_score(y_true, y_pred, labels=labels,
                                   average="macro", zero_division=0)),
        "per_class": [
            {"kelas": c, "precision": float(p[i]), "recall": float(r[i]),
             "f1": float(f[i]), "support": int(s[i])}
            for i, c in enumerate(labels)
        ],
        "confusion": cm.tolist(),
        "labels": labels,
    }


def _save_confusion_png(cm: np.ndarray, labels: list[str], path: Path, title: str) -> None:
    import matplotlib
    matplotlib.use("Agg")           # tanpa display (aman di server/CI)
    import matplotlib.pyplot as plt

    fig, ax = plt.subplots(figsize=(6.4, 5.4))
    im = ax.imshow(cm, cmap="Blues")
    ax.set_xticks(range(len(labels)), labels, rotation=45, ha="right")
    ax.set_yticks(range(len(labels)), labels)
    ax.set_xlabel("prediksi")
    ax.set_ylabel("sebenarnya")
    ax.set_title(title)
    for i in range(len(labels)):
        for j in range(len(labels)):
            ax.text(j, i, cm[i, j], ha="center", va="center",
                    color="white" if cm[i, j] > cm.max() / 2 else "black", fontsize=9)
    fig.colorbar(im, ax=ax, fraction=0.046)
    fig.tight_layout()
    fig.savefig(path, dpi=120)
    plt.close(fig)


def evaluate(name: str, y_true, y_pred, classes, out_dir: str = "out",
             sumber: str = "sintetis", extra: dict | None = None) -> dict:
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)

    m = _metrics(y_true, y_pred, classes)
    m.update({
        "model": name,
        "sumber": sumber,
        "waktu_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "catatan": ("BUKAN HASIL NYATA (data sintetis)" if sumber == "sintetis"
                    else "data nyata"),
    })
    if extra:
        m.update(extra)

    _save_confusion_png(np.array(m["confusion"]), m["labels"],
                        out / f"confusion_{name}_{sumber}.png",
                        f"{name} — {sumber} — macroF1={m['macro_f1']:.3f}")

    (out / f"metrics_{name}_{sumber}.json").write_text(
        json.dumps(m, indent=2, ensure_ascii=False), encoding="utf-8")

    csv_path = out / "metrics_ringkas.csv"
    new = not csv_path.exists()
    with csv_path.open("a", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        if new:
            w.writerow(["waktu_utc", "model", "sumber", "accuracy", "macro_f1", "catatan"])
        w.writerow([m["waktu_utc"], name, sumber,
                    f"{m['accuracy']:.4f}", f"{m['macro_f1']:.4f}", m["catatan"]])
    return m


def print_summary(results: list[dict]) -> None:
    print("\n=== RINGKASAN ===")
    print(f"{'model':<18}{'sumber':<10}{'akurasi':>9}{'macro-F1':>11}")
    for r in results:
        print(f"{r['model']:<18}{r['sumber']:<10}{r['accuracy']:>9.3f}{r['macro_f1']:>11.3f}")
    if any(r["sumber"] == "sintetis" for r in results):
        print("\n[!] Data SINTETIS -- angka di atas BUKAN HASIL NYATA.")
        print("    Data sintetis mudah dipisahkan; akurasi tinggi di sini TIDAK")
        print("    membuktikan performa pada data pengukuran sebenarnya.")
