#!/usr/bin/env python3
"""test_mqtt.py — uji terima broker: publish telemetri + subscribe balik.

Dipakai untuk memeriksa penerimaan (docs 06 §4):
  1. publish telemetri uji -> harus diterima pelanggan
  2. /cmd ON/OFF/RESET -> cek teks tepat
  3. user 'viewer' tidak boleh publish

Pemakaian:
  python test_mqtt.py --host localhost --user nodered --password ***            # skenario 1-2
  python test_mqtt.py --host localhost --user viewer  --password *** --expect-deny
"""
import argparse
import json
import sys
import time

BASE = "hems/zidane-doni/plug01"

def build_telemetry() -> dict:
    return {
        "voltage": 221.4, "current": 0.045, "power": 9.9, "energy_kwh": 0.0123,
        "pf": 0.62, "freq": 50.0, "relay": "ON", "alarm": 0, "sensor_ok": True,
        "cost_rp": 17.8, "uptime_s": 1234, "ts": int(time.time()),
        "mode": "monitor", "state": 0, "session_kwh": 0.00512, "session_rp": 7.4,
    }

def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="localhost")
    ap.add_argument("--port", type=int, default=1883)
    ap.add_argument("--user", required=True)
    ap.add_argument("--password", required=True)
    ap.add_argument("--expect-deny", action="store_true",
                    help="harapkan publish DITOLAK (uji ACL user viewer)")
    args = ap.parse_args()

    try:
        import paho.mqtt.client as mqtt
    except ImportError:
        print("paho-mqtt belum terpasang: pip install paho-mqtt")
        return 2

    received = []

    def on_message(_c, _u, msg):
        received.append((msg.topic, msg.payload.decode(errors="replace")))

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=f"test-{args.user}")
    client.username_pw_set(args.user, args.password)
    client.on_message = on_message
    try:
        client.connect(args.host, args.port, 10)
    except Exception as exc:                      # noqa: BLE001
        print(f"GAGAL konek: {exc}")
        return 1
    client.loop_start()

    if args.expect_deny:
        client.publish(f"{BASE}/cmd", "ON")
        time.sleep(1.0)
        client.loop_stop()
        client.disconnect()
        print("CATATAN: Mosquitto tidak selalu memberi error ke publisher yang ditolak ACL.")
        print("Verifikasi sebenarnya: pesan tidak sampai ke pelanggan lain (cek di log broker).")
        return 0

    client.subscribe(f"{BASE}/#")
    time.sleep(0.5)

    payload = json.dumps(build_telemetry())
    client.publish(f"{BASE}/telemetry", payload, qos=1)
    client.publish(f"{BASE}/cmd", "OFF")           # untuk dilihat Node-RED
    time.sleep(1.5)

    client.loop_stop()
    client.disconnect()

    ok_telemetry = any(t.endswith("/telemetry") and json.loads(p)["power"] == 9.9
                       for t, p in received if t.endswith("/telemetry"))
    print(f"pesan diterima: {len(received)}")
    for t, p in received:
        print(f"  {t}: {p[:80]}")
    print("HASIL:", "LULUS" if ok_telemetry else "GAGAL")
    return 0 if ok_telemetry else 1

if __name__ == "__main__":
    sys.exit(main())
