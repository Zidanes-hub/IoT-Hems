// config_parse.h — parsing JSON datar untuk topik /config (murni C++)
// Acuan: docs/claude-rule/05 §4
#pragma once
#include "app_config.h"

namespace hems {

// Mengurai objek JSON datar seperti:
// {"tarif":1444.7,"mode":"auto","thr_w":1.0,"trip_a":10,"remote_on":false,...}
// Nilai yang tidak ada di JSON dibiarkan seperti pada `io`.
// Bila ada field tidak valid / di luar rentang -> false + pesan di err, dan `io` TIDAK diubah.
bool config_parse_json(const char* json, AppConfig& io, char* err, unsigned errlen);

// Nama mode <-> bool
const char* mode_to_string(bool auto_mode);
bool mode_from_string(const char* s, bool& auto_mode);

}  // namespace hems
