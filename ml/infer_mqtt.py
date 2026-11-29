#!/usr/bin/env python3
"""infer_mqtt.py — inferensi LSTM/RF pada sesi berjalan, publish ke /device.

Alur (docs 07 §5):
  subscribe /telemetry  ->  simpan jendela terakhir  ->  klasifikasi  ->
  publish {"label","conf","ts"} ke /device

Bila jaringan/model tidak siap: tidak publish (OLED akan menampilkan "-").

Contoh:
  python infer_mqtt.py --host localhost --model out/joblib_rf_sintetis.joblib
  python infer_mqtt.py --host localhost --torch-model out/lstm_sintetis.pt
"""
from __future__ import annotations

import argparse
import collections
import json
import time
from pathlib import Path

import numpy as np

BASE = "hems/zidane-doni/plug01"
FEATURES = ["p", "i", "v", "pf", "S", "Q", "dP"]


class WindowBuffer:
    def __init__(self, win: int):
        self.win = win
        self.buf: collections.deque[list[float]] = collections.deque(maxlen=win)

    def push(self, v: float, i: float, p: float, pf: float) -> None:
        s = v * i
        q = float(np.sqrt(max(s * s - p * p, 0.0)))
        dp = 0.0 if not self.buf else p - self.buf[-1][0]
        self.buf.append([p, i, v, pf, s, q, dp])

    def ready(self) -> bool:
        return len(self.buf) == self.win

    def array(self) -> np.ndarray:
        return np.asarray(self.buf, dtype=np.float32)[None, :, :]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="localhost")
    ap.add_argument("--port", type=int, default=1883)
    ap.add_argument("--user", default="nodered")
    ap.add_argument("--password", required=True)
    ap.add_argument("--win", type=int, default=24)
    ap.add_argument("--min-conf", type=float, default=0.6)
    ap.add_argument("--every-s", type=int, default=10)
    ap.add_argument("--model", default=None, help="model joblib (RandomForest)")
    ap.add_argument("--torch-model", dest="torch_model", default=None,
                    help="checkpoint LSTM (.pt)")
    args = ap.parse_args()

    if not args.model and not args.torch_model:
        ap.error("beri --model (joblib) atau --torch-model (.pt)")

    rf = None
    lstm_model = lstm_enc = None
    if args.model:
        import joblib
        rf = joblib.load(args.model)
    if args.torch_model:
        import torch
        import lstm as lstm_mod
        ck = torch.load(args.torch_model, map_location="cpu")
        classes = ck["classes"]
        lstm_model = lstm_mod.SmallLSTM(len(FEATURES), len(classes))
        lstm_model.load_state_dict(ck["state"])
        lstm_model.eval()
        lstm_enc = lstm_mod.LabelEncoder(classes)

    import paho.mqtt.client as mqtt

    buf = WindowBuffer(args.win)
    last_pub = 0.0

    def on_message(_c, _u, msg):
        nonlocal last_pub
        if not msg.topic.endswith("/telemetry"):
            return
        try:
            d = json.loads(msg.payload.decode())
            buf.push(float(d.get("voltage", 0)), float(d.get("current", 0)),
                     float(d.get("power", 0)), float(d.get("pf", 0)))
        except Exception:                       # noqa: BLE001
            return
        if not buf.ready() or (time.time() - last_pub) < args.every_s:
            return

        label, conf = None, 0.0
        if rf is not None:
            from windowing import stats_features
            proba = rf.predict_proba(stats_features(buf.array()))[0]
            k = int(np.argmax(proba))
            label, conf = str(rf.classes_[k]), float(proba[k])
        elif lstm_model is not None:
            import torch
            with torch.no_grad():
                x = torch.tensor(buf.array(), dtype=torch.float32)
                x = (x - lstm_model.feat_mean) / lstm_model.feat_std
                proba = torch.softmax(lstm_model(x), dim=1).numpy()[0]
            k = int(np.argmax(proba))
            label, conf = str(lstm_enc.classes[k]), float(proba[k])

        if label is None or conf < args.min_conf:
            return
        payload = json.dumps({"label": label, "conf": round(conf, 3),
                              "ts": int(time.time())})
        _c.publish(f"{BASE}/device", payload, qos=1, retain=True)
        last_pub = time.time()
        print(f"publish /device -> {payload}")

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="hems-infer")
    client.username_pw_set(args.user, args.password)
    client.on_message = on_message
    client.connect(args.host, args.port, 30)
    client.subscribe(f"{BASE}/telemetry", qos=1)
    print(f"menunggu telemetri di {args.host}:{args.port} (win={args.win}) ... Ctrl+C untuk stop")
    try:
        client.loop_forever()
    except KeyboardInterrupt:
        client.disconnect()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
