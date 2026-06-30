/*
 * Board Memory Report
 * Prints SRAM, Flash, and PSRAM sizes over serial for any ESP32 family
 * board (ESP32 / S2 / S3 / C3 / C6 ...) using the Arduino-ESP32 core.
 *
 * IMPORTANT: ESP.getFlashChipSize() returns the size CONFIGURED at build
 * time (the bootloader magic byte), NOT the true physical chip size.
 * For the real physical flash size, run:  esptool flash_id
 *
 * PSRAM only appears if it is enabled in the build config:
 *   Arduino IDE -> Tools -> PSRAM (OPI/QSPI), or
 *   PlatformIO  -> build flag (e.g. -DBOARD_HAS_PSRAM)
 * even when the chip is physically present.
 */

#include <Arduino.h>

#include "memory_stats.h"

// Onboard "loop is alive" heartbeat LED. The two target boards use different LEDs:
//   ESP32-C3 SuperMini : plain LED on GPIO8
//   ESP32-S3-Zero      : WS2812 RGB on GPIO21
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  #define STATUS_LED_PIN     8
  #define STATUS_LED_IS_RGB  0
#else
  #define STATUS_LED_PIN     21
  #define STATUS_LED_IS_RGB  1
#endif

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) { delay(10); }  // wait for USB-CDC host, cap at 3s

#if !STATUS_LED_IS_RGB
  pinMode(STATUS_LED_PIN, OUTPUT);  // plain LED needs an output pin
#endif

  printMemoryReport();
}

void loop()
{
  // Toggle the onboard LED each second so we can confirm loop() is running
  // even when serial output isn't visible.
  static bool on = false;
  on = !on;
#if STATUS_LED_IS_RGB
  rgbLedWrite(STATUS_LED_PIN, on ? 16 : 0, 0, on ? 16 : 0);  // dim magenta toggle
#else
  digitalWrite(STATUS_LED_PIN, on);
#endif
  delay(1000);

  Serial.println(on ? "PING" : "PONG");
}
