#!/usr/bin/env python3
"""lstm.py — LSTM kecil (PyTorch) untuk KLASIFIKASI perangkat.

Catatan kejujuran:
  - Ini klasifikasi, BUKAN peramalan daya (docs 07 §1).
  - Model sengaja kecil agar bisa dilatih di laptop.
  - Bila data masih sintetis, hasilnya BUKAN HASIL NYATA.
"""
from __future__ import annotations

import numpy as np

TORCH_AVAILABLE = True
try:
    import torch
    from torch import nn
except Exception:                        # noqa: BLE001
    TORCH_AVAILABLE = False


if TORCH_AVAILABLE:

    class SmallLSTM(nn.Module):
        def __init__(self, n_features: int, n_classes: int, hidden: int = 32):
            super().__init__()
            self.lstm = nn.LSTM(input_size=n_features, hidden_size=hidden,
                                num_layers=1, batch_first=True)
            self.head = nn.Sequential(nn.Dropout(0.2), nn.Linear(hidden, n_classes))

        def forward(self, x):
            out, _ = self.lstm(x)
            return self.head(out[:, -1, :])


class LabelEncoder:
    def __init__(self, classes: list[str]):
        self.classes = list(classes)
        self.index = {c: i for i, c in enumerate(self.classes)}

    def encode(self, y) -> np.ndarray:
        return np.array([self.index[v] for v in y], dtype=np.int64)

    def decode(self, idx) -> np.ndarray:
        return np.array([self.classes[int(i)] for i in idx], dtype=object)


def train_lstm(X_train: np.ndarray, y_train: np.ndarray,
               classes: list[str], epochs: int = 30, lr: float = 3e-3,
               batch: int = 32, seed: int = 42, verbose: bool = False):
    """Latih LSTM kecil. Mengembalikan (model, encoder, riwayat_loss)."""
    if not TORCH_AVAILABLE:
        raise RuntimeError("PyTorch belum terpasang -> pip install torch (CPU)")

    torch.manual_seed(seed)
    np.random.seed(seed)

    enc = LabelEncoder(classes)
    X = torch.tensor(X_train, dtype=torch.float32)
    y = torch.tensor(enc.encode(y_train), dtype=torch.long)

    # normalisasi per-fitur (mean/std dari data latih saja -> tidak bocor)
    mean = X.reshape(-1, X.shape[-1]).mean(dim=0)
    std = X.reshape(-1, X.shape[-1]).std(dim=0).clamp(min=1e-6)
    X = (X - mean) / std

    model = SmallLSTM(X.shape[-1], len(classes))
    opt = torch.optim.Adam(model.parameters(), lr=lr)
    lossf = nn.CrossEntropyLoss()

    n = len(X)
    idx = np.arange(n)
    history: list[float] = []
    for ep in range(epochs):
        np.random.shuffle(idx)
        total = 0.0
        for s in range(0, n, batch):
            sel = idx[s:s + batch]
            xb, yb = X[sel], y[sel]
            opt.zero_grad()
            loss = lossf(model(xb), yb)
            loss.backward()
            opt.step()
            total += float(loss.item()) * len(sel)
        history.append(total / n)
        if verbose and (ep % 5 == 0 or ep == epochs - 1):
            print(f"  epoch {ep + 1:02d}/{epochs}  loss={history[-1]:.4f}")

    model.eval()
    model.register_buffer("feat_mean", mean)
    model.register_buffer("feat_std", std)
    return model, enc, history


def predict_lstm(model, enc: LabelEncoder, X: np.ndarray) -> np.ndarray:
    if not TORCH_AVAILABLE:
        raise RuntimeError("PyTorch belum terpasang")
    import torch

    Xt = torch.tensor(X, dtype=torch.float32)
    Xt = (Xt - model.feat_mean) / model.feat_std
    with torch.no_grad():
        logits = model(Xt)
        idx = logits.argmax(dim=1).cpu().numpy()
    return enc.decode(idx)
