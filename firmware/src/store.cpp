// store.cpp — implementasi NVS + buffer offline
#include "store.h"

#include <LittleFS.h>
#include <Preferences.h>
#include <cstring>

#include "config_parse.h"   // mode_to_string / mode_from_string

namespace store {
namespace {
Preferences prefs;
const char* kBufPath = "/offline.csv";
const char* kTmpPath = "/offline.tmp";
const char* kNs      = "hems";
}  // namespace

void begin() {
  // LittleFS: format bila mount gagal (dokumentasi: buffer hanya untuk data sementara)
  if (!LittleFS.begin(true)) {
    Serial.println("[FS] mount gagal");
  }
}

bool load_config(hems::AppConfig& out) {
  hems::AppConfig def;   // default dari struct
  if (!prefs.begin(kNs, true)) return false;   // read-only

  out.tarif      = prefs.getFloat("tarif", def.tarif);
  char mode[12]  = "monitor";
  prefs.getString("mode", mode, sizeof(mode));
  bool auto_mode = false;
  if (hems::mode_from_string(mode, auto_mode)) out.auto_mode = auto_mode;

  out.thr_w      = prefs.getFloat("thr_w", def.thr_w);
  out.dur_min    = prefs.getFloat("dur_min", def.dur_min);
  out.grace_s    = prefs.getULong("grace_s", def.grace_s);
  out.trip_a     = prefs.getFloat("trip_a", def.trip_a);
  out.trip_ms    = prefs.getULong("trip_ms", def.trip_ms);
  out.sess_on_w  = prefs.getFloat("sess_on_w", def.sess_on_w);
  out.sess_off_w = prefs.getFloat("sess_off_w", def.sess_off_w);
  out.sess_end_s = prefs.getULong("sess_end_s", def.sess_end_s);
  out.remote_on  = prefs.getBool("remote_on", def.remote_on);
  out.telem_s    = prefs.getULong("telem_s", def.telem_s);
  out.rot        = (uint8_t)prefs.getUChar("rot", def.rot);
  prefs.end();
  return true;
}

bool save_config(const hems::AppConfig& cfg) {
  if (!prefs.begin(kNs, false)) return false;

  prefs.putFloat("tarif", cfg.tarif);
  prefs.putString("mode", hems::mode_to_string(cfg.auto_mode));
  prefs.putFloat("thr_w", cfg.thr_w);
  prefs.putFloat("dur_min", cfg.dur_min);
  prefs.putULong("grace_s", cfg.grace_s);
  prefs.putFloat("trip_a", cfg.trip_a);
  prefs.putULong("trip_ms", cfg.trip_ms);
  prefs.putFloat("sess_on_w", cfg.sess_on_w);
  prefs.putFloat("sess_off_w", cfg.sess_off_w);
  prefs.putULong("sess_end_s", cfg.sess_end_s);
  prefs.putBool("remote_on", cfg.remote_on);
  prefs.putULong("telem_s", cfg.telem_s);
  prefs.putUChar("rot", cfg.rot);
  prefs.end();
  return true;
}

bool buffer_begin() { return LittleFS.begin(true); }

bool buffer_append(const char* line) {
  File f = LittleFS.open(kBufPath, FILE_APPEND);
  if (!f) return false;
  const size_t n = f.print(line);
  f.close();
  return n > 0;
}

size_t buffer_size_bytes() {
  File f = LittleFS.open(kBufPath, FILE_READ);
  if (!f) return 0;
  const size_t n = f.size();
  f.close();
  return n;
}

size_t buffer_drain(bool (*cb)(const char* line, void* ctx), void* ctx) {
  File in = LittleFS.open(kBufPath, FILE_READ);
  if (!in) return 0;

  File rest = LittleFS.open(kTmpPath, FILE_WRITE);   // sisa yang belum terkirim
  char   line[256];
  size_t sent  = 0;
  bool   stop  = false;

  while (in.available()) {
    const size_t len = in.readBytesUntil('\n', line, sizeof(line) - 1);
    line[len] = '\0';
    if (len == 0) continue;
    if (!stop) {
      if (cb && cb(line, ctx)) {
        ++sent;
      } else {
        stop = true;                  // gagal kirim: simpan baris ini + sisanya
        if (rest) rest.print(line), rest.print('\n');
      }
    } else {
      if (rest) rest.print(line), rest.print('\n');
    }
  }
  in.close();
  if (rest) rest.close();

  // ganti file: buffer lama dihapus, sisa dipindahkan
  LittleFS.remove(kBufPath);
  if (stop) LittleFS.rename(kTmpPath, kBufPath);
  else      LittleFS.remove(kTmpPath);

  return sent;
}

}  // namespace store
