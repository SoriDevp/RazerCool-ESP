#pragma once

#include <Arduino.h>
#include "config.h"

enum class ControlMode : uint8_t {
  Auto = 0,
  Manual = 1,
};

struct CurvePoint {
  float tempC;
  uint8_t dutyPct;
};

struct DeviceConfig {
  uint8_t schemaVersion = SCHEMA_VERSION;
  ControlMode mode = ControlMode::Auto;
  uint8_t minDutyPct = DEFAULT_MIN_DUTY_PCT;
  float hysteresisC = DEFAULT_HYSTERESIS_C;
  uint8_t failsafeDutyPct = DEFAULT_FAILSAFE_DUTY_PCT;
  uint8_t failsafeTimeoutSec = DEFAULT_FAILSAFE_TIMEOUT_SEC;
  uint8_t manualDutyPct = DEFAULT_MANUAL_DUTY_PCT;
  uint8_t curveCount = 5;
  CurvePoint curve[MAX_CURVE_POINTS] = {
    {35.0f, 0},
    {50.0f, 25},
    {65.0f, 55},
    {78.0f, 85},
    {85.0f, 100},
  };
};

struct WifiConfig {
  uint8_t schemaVersion = SCHEMA_VERSION;
  char ssid[33] = "";
  char password[65] = "";
  bool useStaticIp = false;
  char ip[16] = "";
  char gateway[16] = "";
  char subnet[16] = "255.255.255.0";
  char dns[16] = "";
};

struct DeviceStatus {
  uint32_t uptimeSec = 0;
  int32_t rssiDbm = 0;
  bool wifiStaConnected = false;
  String ip;
  ControlMode mode = ControlMode::Auto;
  bool failsafeActive = false;
  bool hasGpuTemp = false;
  float gpuTempC = 0.0f;
  uint8_t targetDutyPct = DEFAULT_FAILSAFE_DUTY_PCT;
  uint8_t appliedDutyPct = DEFAULT_FAILSAFE_DUTY_PCT;
  uint32_t rpm = 0;
  uint32_t lastTelemetryAgeMs = 0;
};

inline const char* controlModeToStr(ControlMode mode) {
  return mode == ControlMode::Manual ? "manual" : "auto";
}

inline bool parseControlMode(const char* raw, ControlMode& out) {
  if (!raw) return false;
  if (strcmp(raw, "auto") == 0) {
    out = ControlMode::Auto;
    return true;
  }
  if (strcmp(raw, "manual") == 0) {
    out = ControlMode::Manual;
    return true;
  }
  return false;
}
