#!/usr/bin/env python3
"""windowing.py — fitur turunan + pembentukan jendela.

Fitur (docs 07 §3): P, I, V, PF, S = V*I, Q = sqrt(S^2 - P^2), dP (perubahan daya).
Ukuran jendela adalah PARAMETER (tidak terkode), sesuai dokumen 07.
"""
from __future__ import annotations

from dataclasses import dataclass

import numpy as np
import pandas as pd

FEATURES = ["p", "i", "v", "pf", "S", "Q", "dP"]


def add_features(df: pd.DataFrame) -> pd.DataFrame:
    """Tambahkan S, Q (aman terhadap negatif kecil), dan dP per sesi."""
    out = df.copy()
    out["S"] = out["v"].astype(float) * out["i"].astype(float)
    q2 = out["S"] ** 2 - out["p"].astype(float) ** 2
    out["Q"] = np.sqrt(np.clip(q2, 0.0, None))
    out["dP"] = out.groupby("session_id")["p"].diff().fillna(0.0)
    return out


@dataclass
class WindowSet:
    X: np.ndarray        # (n_windows, win, n_features)
    y: np.ndarray        # (n_windows,) label string
    sid: np.ndarray      # (n_windows,) session_id
    classes: list[str]

    def __len__(self) -> int:
        return len(self.y)


def make_windows(df: pd.DataFrame, win: int = 24, stride: int = 12,
                 max_per_session: int | None = 20) -> WindowSet:
    """Potong data menjadi jendela; SEMUA jendela tetap membawa session_id asal."""
    if win < 2:
        raise ValueError("win minimal 2")
    df = add_features(df)

    xs, ys, sids = [], [], []
    for sid, g in df.groupby("session_id"):
        label = g["label_true"].mode().iat[0]
        arr = g[FEATURES].to_numpy(dtype=np.float32)
        if len(arr) < win:
            continue
        starts = list(range(0, len(arr) - win + 1, stride))
        if max_per_session is not None and len(starts) > max_per_session:
            idx = np.linspace(0, len(starts) - 1, max_per_session).astype(int)
            starts = [starts[i] for i in idx]
        for s in starts:
            xs.append(arr[s:s + win])
            ys.append(label)
            sids.append(sid)

    if not xs:
        raise ValueError(f"tidak ada jendela terbentuk (win={win} terlalu besar?)")

    return WindowSet(np.stack(xs), np.array(ys), np.array(sids), sorted(set(ys)))


def stats_features(X: np.ndarray) -> np.ndarray:
    """Ringkas tiap jendela menjadi fitur statistik untuk baseline Random Forest."""
    p = X[:, :, FEATURES.index("p")]
    pf = X[:, :, FEATURES.index("pf")]
    q = X[:, :, FEATURES.index("Q")]
    dp = X[:, :, FEATURES.index("dP")]
    t = np.arange(X.shape[1], dtype=np.float32)

    def slope(a: np.ndarray) -> np.ndarray:
        tm = t - t.mean()
        return (a * tm).sum(axis=1) / max((tm ** 2).sum(), 1e-6)

    return np.column_stack([
        p.mean(axis=1), p.std(axis=1), slope(p), p.max(axis=1), p.min(axis=1),
        pf.mean(axis=1), pf.std(axis=1), q.mean(axis=1),
        np.abs(dp).mean(axis=1),
    ])
