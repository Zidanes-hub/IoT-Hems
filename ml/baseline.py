#!/usr/bin/env python3
"""baseline.py — dua baseline jujur (docs 07 §4).

1) `RuleThreshold`  : aturan ambang, tanpa pelatihan (mudah dijelaskan di laporan).
2) `train_rf`       : Random Forest pada fitur statistik jendela.

Keduanya dipakai sebagai pembanding LSTM. Bila LSTM tidak lebih baik, itu temuan sah.
"""
from __future__ import annotations

import numpy as np

from windowing import FEATURES


class RuleThreshold:
    """Aturan ambang pada rata-rata daya & PF satu jendela.

    Nilai ambang di bawah adalah USULAN ([SEMENTARA]) dan harus disesuaikan
    setelah data nyata Tahap Pantau tersedia.
    """

    name = "aturan-ambang"

    def __init__(self, p_none: float = 1.0, p_small: float = 9.0,
                 p_mid: float = 20.0, pf_motor: float = 0.85, pf_small: float = 0.60):
        self.p_none = p_none
        self.p_small = p_small
        self.p_mid = p_mid
        self.pf_motor = pf_motor
        self.pf_small = pf_small

    def fit(self, X: np.ndarray, y: np.ndarray) -> "RuleThreshold":
        return self  # tidak ada pelatihan

    def predict(self, X: np.ndarray) -> np.ndarray:
        ip = FEATURES.index("p")
        ipf = FEATURES.index("pf")
        p = X[:, :, ip].mean(axis=1)
        pf = X[:, :, ipf].mean(axis=1)

        out = np.empty(len(p), dtype=object)
        for k in range(len(p)):
            if p[k] < self.p_none:
                out[k] = "tidak_ada"
            elif p[k] < self.p_small:
                out[k] = "charger_hp" if pf[k] < self.pf_small else "lampu"
            elif p[k] < self.p_mid:
                out[k] = "kipas" if pf[k] > self.pf_motor else "charger_hp"
            else:
                out[k] = "charger_laptop"
        return out


def train_rf(X_stats: np.ndarray, y: np.ndarray, seed: int = 42):
    """Random Forest (scikit-learn) pada fitur statistik jendela."""
    from sklearn.ensemble import RandomForestClassifier

    clf = RandomForestClassifier(
        n_estimators=200, max_depth=None, min_samples_leaf=2,
        random_state=seed, n_jobs=-1, class_weight="balanced",
    )
    clf.fit(X_stats, y)
    return clf


def rf_param_text(clf) -> str:
    return (f"n_estimators={clf.n_estimators}, max_depth={clf.max_depth}, "
            f"min_samples_leaf={clf.min_samples_leaf}, seed={clf.random_state}")
