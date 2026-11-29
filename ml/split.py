#!/usr/bin/env python3
"""split.py — pembagian data PER SESI (mencegah kebocoran antar jendela).

Aturan (docs 07 §4): jendela dari satu sesi TIDAK BOLEH muncul di train dan test.
Fungsi di sini dipakai juga oleh tests/test_no_leak.py.
"""
from __future__ import annotations

from dataclasses import dataclass

import numpy as np


@dataclass
class Split:
    train_idx: np.ndarray
    test_idx: np.ndarray
    train_sessions: list[int]
    test_sessions: list[int]


def split_by_session(sid: np.ndarray, test_frac: float = 0.3,
                     seed: int = 42, stratify_by=None) -> Split:
    """Bagi indeks jendela berdasarkan session_id.

    stratify_by (opsional): array label per jendela; dipakai agar tiap kelas
    sedapat mungkin muncul di kedua sisi.
    """
    sid = np.asarray(sid)
    sessions = np.unique(sid)
    if len(sessions) < 2:
        raise ValueError("butuh minimal 2 sesi untuk split train/test")

    rng = np.random.default_rng(seed)
    n_test = max(1, int(round(len(sessions) * test_frac)))
    n_test = min(n_test, len(sessions) - 1)

    if stratify_by is None:
        shuffled = sessions.copy()
        rng.shuffle(shuffled)
        test_sessions = shuffled[:n_test]
    else:
        labels = np.asarray(stratify_by)
        # pilih satu sesi per kelas dulu, lalu acak sisanya
        picked: list[int] = []
        for cls in np.unique(labels):
            cls_sessions = np.unique(sid[labels == cls])
            if len(cls_sessions) == 0:
                continue
            picked.append(int(rng.choice(cls_sessions)))
        picked = list(dict.fromkeys(picked))[:n_test]
        rest = [int(s) for s in sessions if s not in picked]
        rng.shuffle(rest)
        test_sessions = np.array(picked + rest[:max(0, n_test - len(picked))], dtype=sessions.dtype)

    test_set = set(int(s) for s in test_sessions)
    test_idx = np.where(np.isin(sid, list(test_set)))[0]
    train_idx = np.where(~np.isin(sid, list(test_set)))[0]

    return Split(train_idx, test_idx,
                 sorted(set(int(s) for s in sid[train_idx])),
                 sorted(test_set))


def assert_disjoint(split: Split) -> None:
    """Melempar AssertionError bila ada sesi yang masuk ke dua sisi."""
    overlap = set(split.train_sessions) & set(split.test_sessions)
    if overlap:
        raise AssertionError(f"KEBOCORAN DATA: sesi muncul di train & test: {sorted(overlap)}")
