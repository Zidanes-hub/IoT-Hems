// config_parse.cpp — parser JSON datar minimal (tanpa dependensi)
#include "config_parse.h"
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace hems {
namespace {

struct Cursor {
  const char* p;
  const char* end;
};

void set_err(char* err, unsigned len, const char* fmt, const char* arg = nullptr) {
  if (err && len) {
    if (arg) std::snprintf(err, len, fmt, arg);
    else     std::snprintf(err, len, "%s", fmt);
  }
}

void skip_ws(Cursor& c) {
  while (c.p < c.end && (*c.p == ' ' || *c.p == '\t' || *c.p == '\n' || *c.p == '\r')) ++c.p;
}

bool read_quoted(Cursor& c, char* out, unsigned n) {
  skip_ws(c);
  if (c.p >= c.end || *c.p != '"') return false;
  ++c.p;
  unsigned i = 0;
  while (c.p < c.end && *c.p != '"') {
    if (i + 1 < n) out[i++] = *c.p;
    ++c.p;
  }
  if (c.p >= c.end) return false;      // string tidak ditutup
  ++c.p;
  out[i] = '\0';
  return true;
}

bool read_number(Cursor& c, double& v) {
  skip_ws(c);
  char* endp = nullptr;
  v = std::strtod(c.p, &endp);
  if (endp == c.p) return false;
  c.p = endp;
  return true;
}

bool read_bool(Cursor& c, bool& v) {
  skip_ws(c);
  if ((c.end - c.p) >= 4 && std::strncmp(c.p, "true", 4) == 0)  { c.p += 4; v = true;  return true; }
  if ((c.end - c.p) >= 5 && std::strncmp(c.p, "false", 5) == 0) { c.p += 5; v = false; return true; }
  return false;
}

bool ci_equal(const char* a, const char* b) {
  while (*a && *b) {
    char x = *a, y = *b;
    if (x >= 'A' && x <= 'Z') x = static_cast<char>(x - 'A' + 'a');
    if (y >= 'A' && y <= 'Z') y = static_cast<char>(y - 'A' + 'a');
    if (x != y) return false;
    ++a; ++b;
  }
  return (*a == '\0') && (*b == '\0');
}

}  // namespace

const char* mode_to_string(bool auto_mode) { return auto_mode ? "auto" : "monitor"; }

bool mode_from_string(const char* s, bool& auto_mode) {
  if (!s) return false;
  if (ci_equal(s, "auto"))    { auto_mode = true;  return true; }
  if (ci_equal(s, "monitor")) { auto_mode = false; return true; }
  return false;
}

bool config_parse_json(const char* json, AppConfig& io, char* err, unsigned errlen) {
  if (err && errlen) err[0] = '\0';
  if (!json) { set_err(err, errlen, "json kosong"); return false; }

  Cursor c{json, json + std::strlen(json)};
  AppConfig tmp = io;              // hanya diterapkan bila seluruh field valid

  skip_ws(c);
  if (c.p >= c.end || *c.p != '{') { set_err(err, errlen, "bukan objek JSON"); return false; }
  ++c.p;
  skip_ws(c);
  if (c.p < c.end && *c.p == '}') return true;   // objek kosong: tidak ada perubahan

  while (true) {
    char key[24];
    if (!read_quoted(c, key, sizeof key)) { set_err(err, errlen, "kunci JSON tidak terbaca"); return false; }

    skip_ws(c);
    if (c.p >= c.end || *c.p != ':') { set_err(err, errlen, "tanda ':' hilang"); return false; }
    ++c.p;
    skip_ws(c);
    if (c.p >= c.end) { set_err(err, errlen, "nilai JSON kosong"); return false; }

    if (*c.p == '"') {
      char sval[24];
      if (!read_quoted(c, sval, sizeof sval)) { set_err(err, errlen, "string JSON tidak terbaca"); return false; }
      if (std::strcmp(key, "mode") == 0) {
        if (!mode_from_string(sval, tmp.auto_mode)) {
          set_err(err, errlen, "mode harus \"monitor\" atau \"auto\"");
          return false;
        }
      } else {
        set_err(err, errlen, "field string tidak didukung");
        return false;
      }
    } else if (*c.p == 't' || *c.p == 'f') {
      bool b = false;
      if (!read_bool(c, b)) { set_err(err, errlen, "boolean JSON tidak terbaca"); return false; }
      if (std::strcmp(key, "remote_on") == 0) {
        tmp.remote_on = b;
      } else {
        set_err(err, errlen, "field boolean tidak didukung");
        return false;
      }
    } else {
      double num = 0.0;
      if (!read_number(c, num)) { set_err(err, errlen, "angka JSON tidak terbaca"); return false; }

      if      (std::strcmp(key, "tarif") == 0)      tmp.tarif      = static_cast<float>(num);
      else if (std::strcmp(key, "thr_w") == 0)      tmp.thr_w      = static_cast<float>(num);
      else if (std::strcmp(key, "dur_min") == 0)    tmp.dur_min    = static_cast<float>(num);
      else if (std::strcmp(key, "grace_s") == 0)    tmp.grace_s    = static_cast<uint32_t>(num < 0 ? 0 : num);
      else if (std::strcmp(key, "trip_a") == 0)     tmp.trip_a     = static_cast<float>(num);
      else if (std::strcmp(key, "trip_ms") == 0)    tmp.trip_ms    = static_cast<uint32_t>(num < 0 ? 0 : num);
      else if (std::strcmp(key, "sess_on_w") == 0)  tmp.sess_on_w  = static_cast<float>(num);
      else if (std::strcmp(key, "sess_off_w") == 0) tmp.sess_off_w = static_cast<float>(num);
      else if (std::strcmp(key, "sess_end_s") == 0) tmp.sess_end_s = static_cast<uint32_t>(num < 0 ? 0 : num);
      else if (std::strcmp(key, "telem_s") == 0)    tmp.telem_s    = static_cast<uint32_t>(num < 0 ? 0 : num);
      else if (std::strcmp(key, "rot") == 0)        tmp.rot        = static_cast<uint8_t>(num < 0 ? 0 : num);
      else if (std::strcmp(key, "mode") == 0)       tmp.auto_mode  = (num != 0.0);  // dukung bentuk numerik
      else {
        set_err(err, errlen, "field numerik tidak dikenal");
        return false;
      }
    }

    skip_ws(c);
    if (c.p < c.end && *c.p == ',') { ++c.p; continue; }
    if (c.p < c.end && *c.p == '}') { ++c.p; break; }
    set_err(err, errlen, "pemisah JSON tidak valid");
    return false;
  }

  char verr[80];
  if (!config_valid(tmp, verr, sizeof verr)) {
    set_err(err, errlen, verr);
    return false;
  }
  io = tmp;
  return true;
}

}  // namespace hems
