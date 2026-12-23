#pragma once

#include <Arduino.h>

// Firmware metadata
constexpr const char* FW_VERSION = "0.1.0";
constexpr const char* DEVICE_NAME = "RazerCool-ESP";
constexpr const char* MDNS_HOSTNAME = "razercool";

// Hardware pins (ESP32 WROOM)
// Pin 25 -> R1 (1 kOhm) -> PN2222A Base (with optional 10 kOhm pull-down to GND)
// PN2222A Collector -> Fan Pin 4 (PWM), Emitter -> common GND
// Fan Pin 3 (TACH) -> Pin 26 with 10 kOhm pull-up to 3.3 V
constexpr uint8_t PWM_GPIO = 25;
constexpr uint8_t TACH_GPIO = 26;

// PWM electrical settings (4-wire 12 V GPU fans: 3x PLD10015B12H in parallel)
constexpr uint32_t PWM_FREQ_HZ = 25000;
constexpr uint8_t PWM_RESOLUTION_BITS = 8;
constexpr uint8_t PWM_LEDC_CHANNEL = 0; // Used on Arduino-ESP32 2.x

// PN2222A NPN low-side driver inverts the PWM signal:
// GPIO HIGH -> transistor ON -> fan PWM pulled LOW -> min speed
// GPIO LOW  -> transistor OFF -> fan PWM pulled HIGH -> 100% speed (natural failsafe)
constexpr bool PWM_INVERTED = true;

// Tachometer settings (standard PC/GPU fan: 2 pulses per revolution)
constexpr uint8_t TACH_PULSES_PER_REV = 2;
constexpr uint32_t RPM_SAMPLE_INTERVAL_MS = 1000;

// Timing & Wi-Fi
constexpr uint32_t WIFI_STA_TIMEOUT_MS = 15000;
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 30000;
constexpr uint32_t WS_BROADCAST_INTERVAL_MS = 1000;

// AP fallback network (used when STA cannot connect)
constexpr const char* AP_FALLBACK_SSID = "RazerCool-ESP-Setup";

// Limits shared with docs/api-contract.md
constexpr size_t MAX_CURVE_POINTS = 10;
constexpr size_t MIN_CURVE_POINTS = 2;
constexpr uint8_t SCHEMA_VERSION = 1;
constexpr uint8_t DEFAULT_MIN_DUTY_PCT = 40; // PLD10015B12H start ~37%; 0 -> 0, 1..100 -> minDutyPct..100
constexpr uint8_t DEFAULT_FAILSAFE_DUTY_PCT = 60;
constexpr uint8_t DEFAULT_FAILSAFE_TIMEOUT_SEC = 10;
constexpr uint8_t DEFAULT_MANUAL_DUTY_PCT = 50;
constexpr float DEFAULT_HYSTERESIS_C = 2.0f;
