#!/usr/bin/env python3
"""gen_flows.py — pembangkit nodered/flows.json (JSON dijamin valid).

Tab: ingest, sesi_dan_event, kontrol, label_kebenaran, dashboard, alarm, ekspor, cadangan_supabase
Acuan: docs/claude-rule/06_MQTT_NODERED_DATABASE.md §3
Jalankan:  python gen_flows.py   ->  nodered/flows.json
"""
from __future__ import annotations

import json
import pathlib

BASE = "hems/zidane-doni/plug01"
DEV = "plug01"
OUT = pathlib.Path(__file__).with_name("flows.json")
nodes: list[dict] = []


def add(node_id: str, ntype: str, **kw) -> dict:
    node = {"id": node_id, "type": ntype, **kw}
    nodes.append(node)
    return node


def tab(tab_id: str, label: str) -> None:
    add(tab_id, "tab", label=label, disabled=False, info="")


def group(gid: str, tab_id: str, name: str, width: int = 6, height: int = 6, order: int = 1) -> None:
    add(gid, "ui_group", name=name, tab=tab_id, order=order, disp=True, width=width, collapse=False)


def dev_js(code: str) -> str:
    return code.replace("__DEV__", json.dumps(DEV))


# ------------------------------------------------------------------ config nodes
add("cfg_mqtt", "mqtt-broker", name="HEMS broker", broker="${HEMS_MQTT_HOST}",
    port="${HEMS_MQTT_PORT}", clientid="nodered-hems", autoConnect=True, usetls=False,
    protocolVersion="4", keepalive="60", credentials={})
add("cfg_mysql", "MySQLdatabase", name="HEMS MySQL", host="${HEMS_DB_HOST}", port="3306",
    db="${HEMS_DB_NAME}", user="${HEMS_DB_USER}", password="${HEMS_DB_PASS}", charset="UTF8")
add("cfg_ui", "ui-base", name="HEMS", path="/ui", includeClientData=True)
# ------------------------------------------------------------------ potongan JS (tanpa template literal)
JS_VALIDATE = r"""
if (!msg.payload || msg.payload.power === undefined) { return null; }
const q = "'";
const ts = new Date((msg.payload.ts || Math.floor(Date.now()/1000)) * 1000)
             .toISOString().slice(0, 19).replace('T', ' ');
msg.device_id  = __DEV__;
msg.ts         = msg.payload.ts || Math.floor(Date.now()/1000);
msg.label_true = flow.get('label_true') || null;
msg.label_pred = flow.get('label_pred') || null;
msg.topic = 'INSERT INTO energy_log '
  + '(ts, device_id, v, i, p, pf, freq, kwh, relay, state, label_true, label_pred) VALUES ('
  + q + ts + q + ',' + q + msg.device_id + q + ','
  + Number(msg.payload.voltage || 0) + ',' + Number(msg.payload.current || 0) + ','
  + Number(msg.payload.power || 0) + ',' + Number(msg.payload.pf || 0) + ','
  + Number(msg.payload.freq || 0) + ',' + Number(msg.payload.session_kwh || 0) + ','
  + (msg.payload.relay === 'ON' ? 1 : 0) + ',' + q + (msg.payload.state || 0) + q + ','
  + (msg.label_true ? q + msg.label_true + q : 'NULL') + ','
  + (msg.label_pred ? q + msg.label_pred + q : 'NULL') + ')';
return msg;
"""

JS_SESS_START = r"""
const q = "'";
const ts = new Date((msg.payload.ts || Math.floor(Date.now()/1000)) * 1000)
             .toISOString().slice(0, 19).replace('T', ' ');
msg.topic = 'INSERT INTO sessions (device_id, start_ts, kwh, tarif, label_true) VALUES ('
  + q + __DEV__ + q + ',' + q + ts + q + ',0,'
  + Number(flow.get('tarif') || 1444.70) + ','
  + (flow.get('label_true') ? q + flow.get('label_true') + q : 'NULL') + ')';
return msg;
"""

JS_SESS_END = r"""
const q = "'";
const detail = msg.payload.detail || {};
const ts = new Date((msg.payload.ts || Math.floor(Date.now()/1000)) * 1000)
             .toISOString().slice(0, 19).replace('T', ' ');
msg.topic = 'UPDATE sessions SET end_ts = ' + q + ts + q
  + ', kwh = ' + Number(detail.kwh || 0)
  + ', cost_rp = ' + Number(detail.rp || 0)
  + ' WHERE device_id = ' + q + __DEV__ + q
  + ' AND end_ts IS NULL ORDER BY id DESC LIMIT 1';
return msg;
"""

JS_EVENT = r"""
const q = "'";
const ts = new Date((msg.payload.ts || Math.floor(Date.now()/1000)) * 1000)
             .toISOString().slice(0, 19).replace('T', ' ');
msg.topic = 'INSERT INTO events (ts, device_id, type, detail) VALUES ('
  + q + ts + q + ',' + q + __DEV__ + q + ',' + q + (msg.payload.type || 'unknown') + q + ','
  + q + JSON.stringify(msg.payload.detail || {}) + q + ')';
return msg;
"""

JS_CONFIG = r"""
// kontrol: gabungkan input dashboard menjadi satu objek /config (retained)
const cfg = flow.get('cfg_out') || {};
const p = msg.payload;
if (p && typeof p === 'object') { Object.assign(cfg, p); }
else if (msg.topic) { cfg[msg.topic] = msg.payload; }
flow.set('cfg_out', cfg);
if (cfg.tarif !== undefined) { flow.set('tarif', Number(cfg.tarif)); }
msg.payload = JSON.stringify(cfg);
return msg;
"""

JS_RP_SESI = r"""
const rows = msg.payload || [];
msg.payload = rows.length ? Number(rows[0].rp || 0) : 0;
return msg;
"""

# ================================================================== TAB ingest
tab("tab_ingest", "ingest")
group("grp_ingest", "tab_ingest", "Data masuk", 12, 6, 1)

add("n_mqtt_tele", "mqtt in", z="tab_ingest", name="telemetry", topic=f"{BASE}/telemetry",
    qos="1", datatype="json", broker="cfg_mqtt", nl=True, rap=True, inputs=1,
    x=150, y=80, wires=[["n_validasi"]])
add("n_validasi", "function", z="tab_ingest", name="validasi + label + SQL",
    func=dev_js(JS_VALIDATE), outputs=1, timeout=0, noerr=0,
    initialize="flow.set('tarif', flow.get('tarif') || 1444.70);", finalize="", libs=[],
    x=380, y=80, wires=[["n_sql_tele"]])
add("n_sql_tele", "MySQLdatabase", z="tab_ingest", name="insert energy_log", query="",
    database="cfg_mysql", x=650, y=80, wires=[["n_dbg_ingest"]])
add("n_dbg_ingest", "debug", z="tab_ingest", name="insert (debug)", active=False,
    tosidebar=True, console=False, tostatus=False, complete="payload", targetType="full",
    statusVal="", statusType="auto", x=860, y=80, wires=[])

# ================================================================== TAB sesi & event
tab("tab_event", "sesi_dan_event")
group("grp_event", "tab_event", "Sesi & event", 12, 6, 1)

add("n_mqtt_event", "mqtt in", z="tab_event", name="event", topic=f"{BASE}/event", qos="1",
    datatype="json", broker="cfg_mqtt", nl=True, rap=True, inputs=1,
    x=150, y=90, wires=[["n_sw_event"]])
add("n_sw_event", "switch", z="tab_event", name="jenis event", property="payload.type",
    propertyType="msg",
    rules=[{"t": "eq", "v": "session_start", "vt": "str"},
           {"t": "eq", "v": "session_end", "vt": "str"},
           {"t": "else"}],
    checkall="true", repair=False, outputs=3, x=350, y=90,
    wires=[["n_fn_sess_start"], ["n_fn_sess_end"], ["n_fn_event"]])
add("n_fn_sess_start", "function", z="tab_event", name="SQL session_start",
    func=dev_js(JS_SESS_START), outputs=1, x=580, y=40, wires=[["n_sql_sess"]])
add("n_fn_sess_end", "function", z="tab_event", name="SQL session_end",
    func=dev_js(JS_SESS_END), outputs=1, x=580, y=110, wires=[["n_sql_sess"]])
add("n_fn_event", "function", z="tab_event", name="SQL events",
    func=dev_js(JS_EVENT), outputs=1, x=580, y=180, wires=[["n_sql_ev"]])
add("n_sql_sess", "MySQLdatabase", z="tab_event", name="simpan sesi", query="",
    database="cfg_mysql", x=820, y=70, wires=[[]])
add("n_sql_ev", "MySQLdatabase", z="tab_event", name="simpan event", query="",
    database="cfg_mysql", x=820, y=180, wires=[[]])

# ================================================================== TAB kontrol
tab("tab_kontrol", "kontrol")
group("grp_ctrl_btn", "tab_kontrol", "Relay", 4, 3, 1)
group("grp_ctrl_cfg", "tab_kontrol", "Parameter", 8, 8, 2)

for name, cmd, y in (("ON", "ON", 60), ("OFF", "OFF", 110), ("RESET", "RESET", 160)):
    add(f"n_ui_btn_{cmd.lower()}", "ui_button", z="tab_kontrol", name=name,
        group="grp_ctrl_btn", order=(y // 50), width=0, height=0, passthru=False,
        topic="", payload=cmd, payloadType="str", tooltip="", color={}, bgcolor={},
        className="", icon="", x=180, y=y, wires=[["n_mqtt_cmd"]])
add("n_mqtt_cmd", "mqtt out", z="tab_kontrol", name="publish /cmd", topic=f"{BASE}/cmd",
    qos="1", retain="false", broker="cfg_mqtt", respTopic="", contentType="", x=430, y=110, wires=[])

add("n_cfg_tarif", "ui_numeric", z="tab_kontrol", name="tarif (Rp/kWh)", group="grp_ctrl_cfg",
    order=1, width=4, height=1, label="tarif", format="1444.70", min="1", max="20000",
    step="0.01", passthru=False, topic="tarif", topicType="str", x=180, y=260, wires=[["n_fn_cfg"]])
add("n_cfg_mode", "ui_dropdown", z="tab_kontrol", name="mode", group="grp_ctrl_cfg",
    order=2, width=4, height=1, label="mode", tooltip="",
    place="Pilih mode", options=[{"label": "monitor", "value": "monitor", "type": "str"},
                                {"label": "auto", "value": "auto", "type": "str"}],
    payload="", topic="mode", topicType="str", passthru=False, x=180, y=300, wires=[["n_fn_cfg"]])
add("n_cfg_thr", "ui_numeric", z="tab_kontrol", name="thr_w (W)", group="grp_ctrl_cfg",
    order=3, width=4, height=1, label="thr_w [SEMENTARA]", format="1.0", min="0", max="500",
    step="0.1", passthru=False, topic="thr_w", topicType="str", x=180, y=340, wires=[["n_fn_cfg"]])
add("n_cfg_dur", "ui_numeric", z="tab_kontrol", name="dur_min (menit)", group="grp_ctrl_cfg",
    order=4, width=4, height=1, label="dur_min [SEMENTARA]", format="5", min="0", max="1440",
    step="1", passthru=False, topic="dur_min", topicType="str", x=180, y=380, wires=[["n_fn_cfg"]])
add("n_cfg_trip_a", "ui_numeric", z="tab_kontrol", name="trip_a (A)", group="grp_ctrl_cfg",
    order=5, width=4, height=1, label="trip_a", format="10", min="1", max="16",
    step="0.1", passthru=False, topic="trip_a", topicType="str", x=180, y=420, wires=[["n_fn_cfg"]])
add("n_cfg_trip_ms", "ui_numeric", z="tab_kontrol", name="trip_ms", group="grp_ctrl_cfg",
    order=6, width=4, height=1, label="trip_ms", format="1000", min="100", max="10000",
    step="100", passthru=False, topic="trip_ms", topicType="str", x=180, y=460, wires=[["n_fn_cfg"]])
add("n_cfg_remote", "ui_switch", z="tab_kontrol", name="remote_on", group="grp_ctrl_cfg",
    order=7, width=4, height=1, label="izinkan ON jarak jauh", tooltip="default: TIDAK",
    passthru=False, topic="remote_on", topicType="str", style="", onvalue="true", offvalue="false",
    decode="", x=180, y=500, wires=[["n_fn_cfg"]])

add("n_fn_cfg", "function", z="tab_kontrol", name="gabung /config", func=JS_CONFIG,
    outputs=1, x=430, y=380, wires=[["n_mqtt_cfg"]])
add("n_mqtt_cfg", "mqtt out", z="tab_kontrol", name="publish /config (retained)",
    topic=f"{BASE}/config", qos="1", retain="true", broker="cfg_mqtt",
    respTopic="", contentType="", x=650, y=380, wires=[])

# ================================================================== TAB label_kebenaran
tab("tab_label", "label_kebenaran")
group("grp_label", "tab_label", "Perangkat aktif (ground truth)", 6, 3, 1)

add("n_label_dd", "ui_dropdown", z="tab_label", name="perangkat aktif", group="grp_label",
    order=1, width=6, height=1, label="ground truth", tooltip="dipakai saat logging",
    place="Pilih perangkat",
    options=[{"label": v, "value": v, "type": "str"} for v in
             ("charger_laptop", "charger_hp", "kipas", "lampu", "tidak_ada")],
    payload="", topic="", topicType="str", passthru=False, x=180, y=80, wires=[["n_label_fn"]])
add("n_label_fn", "function", z="tab_label", name="simpan label", func=(
    "flow.set('label_true', msg.payload);\n"
    "msg.payload = 'label_true = ' + msg.payload;\n"
    "return msg;"
), outputs=1, x=430, y=80, wires=[["n_label_txt"]])
add("n_label_txt", "ui_text", z="tab_label", name="label saat ini", group="grp_label",
    order=2, width=6, height=1, label="", format="<b>{{msg.payload}}</b>",
    layout="col-center", className="", x=650, y=80, wires=[])

# ================================================================== TAB dashboard (realtime)
tab("tab_dash", "dashboard")
group("grp_dash_rt", "tab_dash", "Realtime", 6, 9, 1)
group("grp_dash_rp", "tab_dash", "Biaya (Rp)", 6, 6, 2)
group("grp_dash_hist", "tab_dash", "Riwayat (bulan/tahun = PROYEKSI)", 12, 8, 3)

add("n_mqtt_tele_dash", "mqtt in", z="tab_dash", name="telemetry (dashboard)",
    topic=f"{BASE}/telemetry", qos="1", datatype="json", broker="cfg_mqtt",
    nl=True, rap=True, inputs=1, x=120, y=60,
    wires=[["n_dash_v"], ["n_dash_i"], ["n_dash_p"], ["n_dash_relay"], ["n_dash_state"]])

add("n_dash_v", "change", z="tab_dash", name="V", rules=[
    {"t": "set", "p": "payload", "pt": "msg", "to": "payload.voltage", "tot": "msg"}],
    x=330, y=40, wires=[["n_ui_gauge_v"]])
add("n_dash_i", "change", z="tab_dash", name="I", rules=[
    {"t": "set", "p": "payload", "pt": "msg", "to": "payload.current", "tot": "msg"}],
    x=330, y=80, wires=[["n_ui_gauge_i"]])
add("n_dash_p", "change", z="tab_dash", name="P", rules=[
    {"t": "set", "p": "payload", "pt": "msg", "to": "payload.power", "tot": "msg"},
    {"t": "set", "p": "topic", "pt": "msg", "to": "power", "tot": "str"}],
    x=330, y=120, wires=[["n_ui_chart_p"]])
add("n_dash_relay", "change", z="tab_dash", name="relay", rules=[
    {"t": "set", "p": "payload", "pt": "msg", "to": "payload.relay", "tot": "msg"}],
    x=330, y=160, wires=[["n_ui_relay"]])
add("n_dash_state", "change", z="tab_dash", name="state", rules=[
    {"t": "set", "p": "payload", "pt": "msg", "to": "payload.state", "tot": "msg"}],
    x=330, y=200, wires=[["n_ui_state"]])

add("n_ui_gauge_v", "ui_gauge", z="tab_dash", name="Tegangan", group="grp_dash_rt", order=1,
    width=3, height=3, gtype="gage", min="180", max="260",
    colors=["#00b500", "#e6e600", "#ca3838"], seg1="", seg2="", units="V", x=560, y=30, wires=[])
add("n_ui_gauge_i", "ui_gauge", z="tab_dash", name="Arus", group="grp_dash_rt", order=2,
    width=3, height=3, gtype="gage", min="0", max="16",
    colors=["#00b500", "#e6e600", "#ca3838"], seg1="", seg2="", units="A", x=560, y=90, wires=[])
add("n_ui_chart_p", "ui_chart", z="tab_dash", name="Daya (W)", group="grp_dash_rt", order=3,
    width=6, height=4, label="daya", chartType="line", legend="false", xformat="HH:mm:ss",
    yformat="0.1f", interpolate="linear", nodata="menunggu data", dot="false",
    ymin="0", ymax="2000", removeOlder="2", removeOlderPoints="", removeOlderUnit="3600",
    x=560, y=150, wires=[])
add("n_ui_relay", "ui_text", z="tab_dash", name="relay", group="grp_dash_rt", order=4,
    width=3, height=1, label="relay", format="{{msg.payload}}", layout="col-center",
    className="", x=560, y=210, wires=[])
add("n_ui_state", "ui_text", z="tab_dash", name="state", group="grp_dash_rt", order=5,
    width=3, height=1, label="state (0=aktif,1=standby,2=cut)", format="{{msg.payload}}",
    layout="col-center", className="", x=560, y=250, wires=[])

# ---- Rp sesi & Rp hari ini (dari MySQL) ----
add("n_inj_rp", "inject", z="tab_dash", name="tiap 60 s", topic="rp", payload="",
    payloadType="date", repeat="60", crontab="", once=True, onceDelay=5,
    props=[{"p": "payload"}], x=120, y=340,
    wires=[["n_sql_rp_sesi"], ["n_sql_rp_hari"]])
add("n_sql_rp_sesi", "MySQLdatabase", z="tab_dash", name="Rp sesi berjalan", query="",
    database="cfg_mysql", x=340, y=320, wires=[["n_fn_rp"]])
add("n_sql_rp_hari", "MySQLdatabase", z="tab_dash", name="Rp hari ini (WIB)", query="",
    database="cfg_mysql", x=340, y=380, wires=[["n_fn_rp2"]])
add("n_fn_rp", "function", z="tab_dash", name="ambil rp sesi", func=(
    "const rows = msg.payload || [];\n"
    "msg.payload = rows.length ? Number(rows[0].rp || 0) : 0;\n"
    "return msg;"), outputs=1, x=560, y=320, wires=[["n_ui_rp_sesi"]])
add("n_fn_rp2", "function", z="tab_dash", name="ambil rp hari", func=(
    "const rows = msg.payload || [];\n"
    "msg.payload = rows.length ? Number(rows[0].rp || 0) : 0;\n"
    "return msg;"), outputs=1, x=560, y=380, wires=[["n_ui_rp_hari"]])
add("n_ui_rp_sesi", "ui_text", z="tab_dash", name="Rp sesi", group="grp_dash_rp", order=1,
    width=3, height=1, label="Rp sesi berjalan", format="Rp {{msg.payload}}",
    layout="col-center", className="", x=780, y=320, wires=[])
add("n_ui_rp_hari", "ui_text", z="tab_dash", name="Rp hari ini", group="grp_dash_rp", order=2,
    width=3, height=1, label="Rp hari ini", format="Rp {{msg.payload}}",
    layout="col-center", className="", x=780, y=380, wires=[])

# ---- grafik riwayat: harian NYATA, bulanan/tahunan PROYEKSI ----
JS_CHART = (
    "const rows = msg.payload || [];\n"
    "msg.payload = [{ series: [msg.seriesName || 'Rp'], "
    "data: [rows.map(r => Number(r.y || 0))], labels: rows.map(r => String(r.x)) }];\n"
    "return msg;"
)
add("n_inj_hist", "inject", z="tab_dash", name="tiap 5 menit", topic="hist", payload="",
    payloadType="date", repeat="300", crontab="", once=True, onceDelay=10,
    props=[{"p": "payload"}], x=120, y=460,
    wires=[["n_sql_harian"], ["n_sql_bulanan"], ["n_sql_tahunan"]])

for nid, q, y, series in (
    ("n_sql_harian",
     "SELECT tanggal_wib AS x, cost_rp AS y FROM v_biaya_harian ORDER BY tanggal_wib DESC LIMIT 14",
     440, "Rp/hari (NYATA)"),
    ("n_sql_bulanan",
     "SELECT bulan AS x, cost_rp AS y FROM v_biaya_bulanan ORDER BY bulan DESC LIMIT 12",
     500, "Rp/bulan (PROYEKSI)"),
    ("n_sql_tahunan",
     "SELECT tahun AS x, cost_rp AS y FROM v_biaya_tahunan ORDER BY tahun DESC LIMIT 5",
     560, "Rp/tahun (PROYEKSI)"),
):
    add(nid, "MySQLdatabase", z="tab_dash", name=f"query {series}", query=q,
        database="cfg_mysql", x=340, y=y, wires=[[f"{nid}_fn"]])
    add(f"{nid}_fn", "function", z="tab_dash", name=f"chart {series}", func=JS_CHART,
        outputs=1, x=560, y=y, wires=[[f"{nid}_chart"]])
    add(f"{nid}_chart", "ui_chart", z="tab_dash", name=series, group="grp_dash_hist",
        order=(y // 40), width=12, height=4, label=series, chartType="bar", legend="false",
        xformat="", yformat="0", interpolate="linear", nodata="belum ada data",
        dot="false", ymin="0", ymax="", removeOlder="", removeOlderPoints="",
        removeOlderUnit="3600", x=790, y=y, wires=[])

# isi query Rp (ditulis sekali, agar flows.json rapi)
for nid, q in (
    ("n_sql_rp_sesi", "SELECT COALESCE(SUM(cost_rp),0) AS rp FROM sessions "
                      "WHERE end_ts IS NULL AND device_id='plug01'"),
    ("n_sql_rp_hari", "SELECT COALESCE(SUM(cost_rp),0) AS rp FROM sessions "
                      "WHERE DATE(CONVERT_TZ(start_ts,'+00:00','+07:00')) = CURDATE()"),
):
    for node in nodes:
        if node["id"] == nid:
            node["query"] = q

# ================================================================== TAB alarm
tab("tab_alarm", "alarm")
group("grp_alarm", "tab_alarm", "Panel alarm & event", 12, 8, 1)

add("n_mqtt_alarm", "mqtt in", z="tab_alarm", name="alarm", topic=f"{BASE}/alarm", qos="1",
    datatype="json", broker="cfg_mqtt", nl=True, rap=True, inputs=1,
    x=140, y=60, wires=[["n_alarm_fmt"]])
add("n_alarm_fmt", "function", z="tab_alarm", name="format alarm", func=(
    "const p = msg.payload || {};\n"
    "msg.payload = 'ALARM ' + (p.type || '?') + ' - arus ' + (p.current || 0) +\n"
    "               ' A (batas ' + (p.limit || 0) + ' A)';\n"
    "return msg;"), outputs=1, x=360, y=60, wires=[["n_ui_alarm"]])
add("n_ui_alarm", "ui_text", z="tab_alarm", name="alarm terakhir", group="grp_alarm", order=1,
    width=12, height=1, label="alarm terakhir", format="<b>{{msg.payload}}</b>",
    layout="col-left", className="", x=580, y=60, wires=[])

add("n_mqtt_lwt", "mqtt in", z="tab_alarm", name="lwt", topic=f"{BASE}/lwt", qos="1",
    datatype="auto", broker="cfg_mqtt", nl=True, rap=True, inputs=1,
    x=140, y=130, wires=[["n_lwt_map"]])
add("n_lwt_map", "function", z="tab_alarm", name="offline -> peringatan", func=(
    "if (String(msg.payload).indexOf('offline') >= 0) {\n"
    "  msg.payload = 'PERANGKAT OFFLINE (LWT)';\n"
    "} else {\n"
    "  msg.payload = 'perangkat online';\n"
    "}\n"
    "return msg;"), outputs=1, x=360, y=130, wires=[["n_ui_lwt"]])
add("n_ui_lwt", "ui_text", z="tab_alarm", name="status perangkat", group="grp_alarm", order=2,
    width=6, height=1, label="status perangkat", format="{{msg.payload}}",
    layout="col-center", className="", x=580, y=130, wires=[])

add("n_mqtt_dev", "mqtt in", z="tab_alarm", name="device (label LSTM)", topic=f"{BASE}/device",
    qos="1", datatype="json", broker="cfg_mqtt", nl=True, rap=True, inputs=1,
    x=140, y=200, wires=[["n_dev_fn"]])
add("n_dev_fn", "function", z="tab_alarm", name="simpan label_pred", func=(
    "const p = msg.payload || {};\n"
    "if (p.label) { flow.set('label_pred', p.label); }\n"
    "msg.payload = 'terdeteksi: ' + (p.label || '-') + ' (conf ' + (p.conf || 0) + ')';\n"
    "return msg;"), outputs=1, x=360, y=200, wires=[["n_ui_dev"]])
add("n_ui_dev", "ui_text", z="tab_alarm", name="perangkat terdeteksi", group="grp_alarm",
    order=3, width=6, height=1, label="perangkat terdeteksi", format="{{msg.payload}}",
    layout="col-center", className="", x=580, y=200, wires=[])

# ================================================================== TAB ekspor
tab("tab_ekspor", "ekspor")
group("grp_ekspor", "tab_ekspor", "Ekspor data untuk LSTM", 8, 4, 1)

add("n_exp_btn", "ui_button", z="tab_ekspor", name="ekspor CSV", group="grp_ekspor", order=1,
    width=3, height=1, passthru=False, topic="", payload="go", payloadType="str",
    tooltip="menulis /data/export.csv di volume Node-RED", color={}, bgcolor={},
    className="", icon="fa-download", x=140, y=80, wires=[["n_sql_exp"]])
add("n_sql_exp", "MySQLdatabase", z="tab_ekspor", name="query energy_log", query=(
    "SELECT ts, device_id, v, i, p, pf, freq, kwh, relay, state, label_true, label_pred "
    "FROM energy_log ORDER BY ts DESC LIMIT 100000"),
    database="cfg_mysql", x=360, y=80, wires=[["n_fn_csv"]])
add("n_fn_csv", "function", z="tab_ekspor", name="jadikan CSV", func=(
    "const rows = msg.payload || [];\n"
    "const cols = ['ts','device_id','v','i','p','pf','freq','kwh','relay','state',"
    "'label_true','label_pred'];\n"
    "let out = cols.join(',') + '\\n';\n"
    "for (const r of rows) {\n"
    "  out += cols.map(c => (r[c] === null || r[c] === undefined) ? '' : r[c]).join(',') + '\\n';\n"
    "}\n"
    "msg.payload = out;\n"
    "msg.filename = 'export.csv';\n"
    "return msg;"), outputs=1, x=580, y=80, wires=[["n_file_out"]])
add("n_file_out", "file", z="tab_ekspor", name="tulis /data/export.csv",
    filename="/data/export.csv", filenameType="str", appendNewline="false",
    createDir="false", encoding="utf8", x=800, y=80, wires=[[]])

# ================================================================== TAB cadangan Supabase
tab("tab_supa", "cadangan_supabase")
group("grp_supa", "tab_supa", "Cadangan Supabase (opsional)", 8, 4, 1)

add("n_supa_note", "comment", z="tab_supa", name="CATATAN",
    info=("Cadangan Supabase OPSIONAL dan DEFAULT NONAKTIF.\n"
          "Aktifkan hanya bila VPS + akun Supabase siap.\n"
          "Token lewat environment (JANGAN di flows.json)."),
    x=140, y=60, wires=[])
add("n_supa_inj", "inject", z="tab_supa", name="tiap jam", topic="supa",
    payload="", payloadType="date", repeat="3600", crontab="", once=False, onceDelay=0,
    props=[{"p": "payload"}], x=140, y=130, wires=[["n_supa_fn"]])
add("n_supa_fn", "function", z="tab_supa", name="siapkan payload", func=(
    "if (!env.get('HEMS_SUPABASE_ENABLED')) { return null; }\n"
    "const key = env.get('HEMS_SUPABASE_KEY') || '';\n"
    "msg.headers = { 'Content-Type': 'application/json', 'apikey': key,\n"
    "                'Authorization': 'Bearer ' + key };\n"
    "msg.url = env.get('HEMS_SUPABASE_URL') || '';\n"
    "msg.payload = { source: 'hems', ts: Math.floor(Date.now()/1000) };\n"
    "return msg;"), outputs=1, x=360, y=130, wires=[["n_supa_http"]])
add("n_supa_http", "http request", z="tab_supa", name="POST Supabase", method="POST",
    ret="txt", paytoqs="ignore", url="", tls="", persist=False, proxy="", insecureHTTP="",
    authType="", senderr=False, headers=[], x=580, y=130, wires=[[]])

# ================================================================== tulis berkas
OUT.write_text(json.dumps(nodes, indent=2, ensure_ascii=False), encoding="utf-8")
print(f"OK  {len(nodes)} node -> {OUT.name}")
print("tab:", ", ".join(n["label"] for n in nodes if n.get("type") == "tab"))





add("cfg_site", "ui-site", name="HEMS", siteTabIcon="fa-bolt", locked=False, ui="cfg_ui")
