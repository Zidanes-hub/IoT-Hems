// store.h — NVS (konfigurasi + kWh) dan buffer offline LittleFS
#pragma once

#include <Arduino.h>

#include "app_config.h"

namespace store {

// NVS: namespace "hems"
void begin();
bool load_config(hems::AppConfig& out);
bool save_config(const hems::AppConfig& cfg);

// buffer offline: satu baris CSV per rekaman
bool buffer_begin();
bool buffer_append(const char* line);
size_t buffer_size_bytes();
// Pindahkan isi buffer ke callback (dipanggil per baris). Bila cb mengembalikan false,
// proses berhenti dan sisa baris dipertahankan. Mengembalikan jumlah baris yang terkirim.
size_t buffer_drain(bool (*cb)(const char* line, void* ctx), void* ctx);

}  // namespace store
