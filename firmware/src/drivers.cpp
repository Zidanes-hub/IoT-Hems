// drivers.cpp — implementasi driver perangkat
#include "drivers.h"

#include <Adafruit_GFX.h>
#include <Wire.h>
#include <cstdarg>
#include <cstdio>

#include "config_defaults.h"
#include "pins.h"

#if OLED_SH1106
  #include <Adafruit_SH110X.h>
  static Adafruit_SH1106G s_oled(128, 64, &Wire, -1);
  #define OLED_WHITE SH110X_WHITE
#else
  #include <Adafruit_SSD1306.h>
  static Adafruit_SSD1306 s_oled(128, 64, &Wire, -1);
  #define OLED_WHITE SSD1306_WHITE
#endif

namespace drv {
namespace {

// ---------- CRC16 Modbus ----------
uint16_t crc16_modbus(const uint8_t* buf, uint16_t len) {
  uint16_t crc = 0xFFFF;
  for (uint16_t i = 0; i < len; ++i) {
    crc ^= buf[i];
    for (uint8_t b = 0; b < 8; ++b) {
      if (crc & 0x0001) crc = static_cast<uint16_t>((crc >> 1) ^ 0xA001);
      else              crc >>= 1;
    }
  }
  return crc;
}

bool relay_state = false;

}  // namespace

// ============================================================ PZEM
void pzem_begin() {
#if USE_REAL_PZEM
  Serial2.begin(9600, SERIAL_8N1, PIN_PZEM_RX2, PIN_PZEM_TX2);
#endif
}

bool pzem_read(PzemReading& out) {
  out.ok = false;
#if !USE_REAL_PZEM
  // Mode simulasi: potensiometer GPIO34 (0..4095) -> 0..2000 W
  const int raw = analogRead(PIN_POT_DUMMY);
  const float p = (static_cast<float>(raw) / 4095.0f) * 2000.0f;
  out.voltage = 220.0f;
  out.current = (out.voltage > 1.0f) ? (p / out.voltage) : 0.0f;
  out.power   = p;
  out.pf      = 1.0f;
  out.freq    = 50.0f;
  out.ok      = true;
  return true;
#else
  // Modbus RTU: baca 10 input register (0x0000..0x0009), fungsi 0x04
  uint8_t req[8] = {0xF8, 0x04, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x00};
  const uint16_t crc = crc16_modbus(req, 6);
  req[6] = static_cast<uint8_t>(crc & 0xFF);
  req[7] = static_cast<uint8_t>(crc >> 8);

  while (Serial2.available()) Serial2.read();
  Serial2.write(req, sizeof(req));
  Serial2.flush();

  uint8_t resp[25];
  uint8_t n = 0;
  const uint32_t t0 = millis();
  while ((millis() - t0) < 200 && n < sizeof(resp)) {
    if (Serial2.available()) resp[n++] = static_cast<uint8_t>(Serial2.read());
  }
  if (n < sizeof(resp)) return false;

  const uint16_t got = static_cast<uint16_t>(resp[23] | (static_cast<uint16_t>(resp[24]) << 8));
  if (got != crc16_modbus(resp, 23)) return false;

  const uint16_t regV  = static_cast<uint16_t>(resp[3]  | (static_cast<uint16_t>(resp[4])  << 8));
  const uint16_t regIL = static_cast<uint16_t>(resp[5]  | (static_cast<uint16_t>(resp[6])  << 8));
  const uint16_t regIH = static_cast<uint16_t>(resp[7]  | (static_cast<uint16_t>(resp[8])  << 8));
  const uint16_t regPL = static_cast<uint16_t>(resp[9]  | (static_cast<uint16_t>(resp[10]) << 8));
  const uint16_t regPH = static_cast<uint16_t>(resp[11] | (static_cast<uint16_t>(resp[12]) << 8));
  const uint16_t regEL = static_cast<uint16_t>(resp[13] | (static_cast<uint16_t>(resp[14]) << 8));
  const uint16_t regEH = static_cast<uint16_t>(resp[15] | (static_cast<uint16_t>(resp[16]) << 8));
  const uint16_t regHz = static_cast<uint16_t>(resp[17] | (static_cast<uint16_t>(resp[18]) << 8));
  const uint16_t regPF = static_cast<uint16_t>(resp[19] | (static_cast<uint16_t>(resp[20]) << 8));

  const uint32_t cur_mA = (static_cast<uint32_t>(regIH) << 16) | regIL;   // 0,001 A
  const uint32_t pow_dW = (static_cast<uint32_t>(regPH) << 16) | regPL;   // 0,1 W
  const uint32_t en_Wh  = (static_cast<uint32_t>(regEH) << 16) | regEL;   // 1 Wh

  out.voltage    = regV / 10.0f;
  out.current    = cur_mA / 1000.0f;
  out.power      = pow_dW / 10.0f;
  out.energy_kwh = en_Wh / 1000.0f;
  out.freq       = regHz / 10.0f;
  out.pf         = regPF / 100.0f;
  out.ok         = true;
  return true;
#endif
}

// ============================================================ OLED
bool oled_begin(uint8_t addr, uint8_t rotation) {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
#if OLED_SH1106
  const bool ok = s_oled.begin(addr, true);
#else
  const bool ok = s_oled.begin(SSD1306_SWITCHCAPVCC, addr);
#endif
  if (!ok) return false;
  s_oled.setRotation(rotation & 0x03);
  s_oled.clearDisplay();
  s_oled.setTextColor(OLED_WHITE);
  s_oled.setTextSize(1);
  s_oled.setCursor(0, 0);
  s_oled.println("HEMS booting...");
  s_oled.display();
  return true;
}

void oled_clear() { s_oled.clearDisplay(); }

void oled_print(int x, int y, uint8_t size, const char* text) {
  s_oled.setTextSize(size);
  s_oled.setTextColor(OLED_WHITE);
  s_oled.setCursor(x, y);
  s_oled.print(text);
}

void oled_printf(int x, int y, uint8_t size, const char* fmt, ...) {
  char buf[64];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  oled_print(x, y, size, buf);
}

void oled_flush() { s_oled.display(); }

// ============================================================ relay & indikator
void relay_begin() {
  pinMode(PIN_RELAY, OUTPUT);
#if RELAY_ACTIVE_LOW
  digitalWrite(PIN_RELAY, HIGH);   // OFF
#else
  digitalWrite(PIN_RELAY, LOW);    // OFF
#endif
  relay_state = false;
}

void relay_set(bool on) {
#if RELAY_ACTIVE_LOW
  digitalWrite(PIN_RELAY, on ? LOW : HIGH);
#else
  digitalWrite(PIN_RELAY, on ? HIGH : LOW);
#endif
  relay_state = on;
}

bool relay_get() { return relay_state; }

void led_wifi(bool on)  { digitalWrite(PIN_LED_WIFI, on ? HIGH : LOW); }
void led_alarm(bool on) { digitalWrite(PIN_LED_ALARM, on ? HIGH : LOW); }
void buzzer(bool on)    { digitalWrite(PIN_BUZZER, on ? HIGH : LOW); }

}  // namespace drv
