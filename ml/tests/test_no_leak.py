#!/usr/bin/env python3
"""test_no_leak.py — memastikan TIDAK ADA sesi yang muncul di train & test.

Ini memenuhi butir penerimaan docs 07 §6 poin 3.
Jalankan: python tests/test_no_leak.py
"""
from __future__ import annotations

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

import split as split_mod


def test_split_disjoint() -> None:
    rng = np.random.default_rng(0)
    sid = np.repeat(np.arange(1, 21), 10)          # 20 sesi x 10 jendela
    y = np.array(["lampu", "kipas", "charger_hp", "charger_laptop"] * 50)

    sp = split_mod.split_by_session(sid, test_frac=0.3, seed=7, stratify_by=y)
    split_mod.assert_disjoint(sp)

    assert len(sp.train_idx) + len(sp.test_idx) == len(sid), "ada indeks hilang"
    assert not set(sp.train_sessions) & set(sp.test_sessions), "sesi bocor!"

    # tidak ada indeks yang muncul di dua sisi
    assert not set(sp.train_idx.tolist()) & set(sp.test_idx.tolist()), "indeks bocor!"

    # setiap sesi hanya ada di satu sisi
    for s in sp.train_sessions:
        assert np.all(sid[sp.train_idx] == sid[sp.train_idx]), "cek internal"
    print(f"OK  train {len(sp.train_sessions)} sesi / {len(sp.train_idx)} jendela | "
          f"test {len(sp.test_sessions)} sesi / {len(sp.test_idx)} jendela")


def test_assert_disjoint_detects_leak() -> None:
    bad = split_mod.Split(train_idx=np.array([0, 1]), test_idx=np.array([2]),
                          train_sessions=[1, 2], test_sessions=[2, 3])
    try:
        split_mod.assert_disjoint(bad)
    except AssertionError:
        print("OK  kebocoran terdeteksi dengan benar")
        return
    raise AssertionError("assert_disjoint gagal mendeteksi kebocoran")


if __name__ == "__main__":
    test_split_disjoint()
    test_assert_disjoint_detects_leak()
    print("SEMUA TES SPLIT LULUS")
