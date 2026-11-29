// app_config.cpp
#include "app_config.h"
#include <cstdio>
#include <cmath>

namespace hems {
namespace {
bool fail(char* err, unsigned len, const char* fmt, const char* field) {
  if (err && len) std::snprintf(err, len, fmt, field);
  return false;
}
}  // namespace

bool config_valid(const AppConfig& c, char* err, unsigned errlen) {
  if (!std::isfinite(c.tarif) || c.tarif <= 0.0f)          return fail(err, errlen, "tarif tidak valid: %s", "tarif");
  if (!std::isfinite(c.thr_w) || c.thr_w < 0.0f || c.thr_w > 500.0f)
                                                           return fail(err, errlen, "di luar 0..500 W: %s", "thr_w");
  if (!std::isfinite(c.dur_min) || c.dur_min < 0.0f || c.dur_min > 1440.0f)
                                                           return fail(err, errlen, "di luar 0..1440 menit: %s", "dur_min");
  if (c.grace_s > 600)                                     return fail(err, errlen, "di luar 0..600 s: %s", "grace_s");
  if (!std::isfinite(c.trip_a) || c.trip_a < 1.0f || c.trip_a > 16.0f)
                                                           return fail(err, errlen, "di luar 1..16 A: %s", "trip_a");
  if (c.trip_ms < 100 || c.trip_ms > 10000)                return fail(err, errlen, "di luar 100..10000 ms: %s", "trip_ms");
  if (!std::isfinite(c.sess_on_w) || c.sess_on_w < 0.0f || c.sess_on_w > 200.0f)
                                                           return fail(err, errlen, "di luar 0..200 W: %s", "sess_on_w");
  if (!std::isfinite(c.sess_off_w) || c.sess_off_w < 0.0f || c.sess_off_w > 200.0f)
                                                           return fail(err, errlen, "di luar 0..200 W: %s", "sess_off_w");
  if (c.sess_off_w > c.sess_on_w)                          return fail(err, errlen, "harus <= sess_on_w: %s", "sess_off_w");
  if (c.sess_end_s > 3600)                                 return fail(err, errlen, "di luar 0..3600 s: %s", "sess_end_s");
  if (c.telem_s < 1 || c.telem_s > 300)                    return fail(err, errlen, "di luar 1..300 s: %s", "telem_s");
  if (c.rot > 3)                                           return fail(err, errlen, "di luar 0..3: %s", "rot");
  if (err && errlen) err[0] = '\0';
  return true;
}

}  // namespace hems
