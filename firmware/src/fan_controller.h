#pragma once

#include <Arduino.h>
#include "protocol.h"

class FanController {
 public:
  void begin(const DeviceConfig& initialConfig);
  void update(uint32_t nowMs);

  void applyConfig(const DeviceConfig& cfg);
  void setMode(ControlMode mode);
  void setManualDuty(uint8_t dutyPct, uint32_t nowMs);
  void setGpuTemp(float tempC, uint32_t nowMs);
  void setTemps(bool hasGpu, float gpuTempC, bool hasCpu, float cpuTempC, uint32_t nowMs);

  uint8_t getTargetDutyPct() const { return targetDutyPct_; }
  uint8_t getAppliedDutyPct() const { return appliedDutyPct_; }
  uint32_t getRpm() const { return rpm_; }
  bool isFailsafeActive() const { return failsafeActive_; }
  bool hasGpuTemp() const { return hasGpuTemp_; }
  float getGpuTempC() const { return gpuTempC_; }
  bool hasCpuTemp() const { return hasCpuTemp_; }
  float getCpuTempC() const { return cpuTempC_; }
  ControlMode getMode() const { return config_.mode; }
  uint32_t getLastTelemetryAgeMs(uint32_t nowMs) const;

 private:
  void writeHardwareDuty(uint8_t dutyPct);
  uint8_t computeAutoDuty(float tempC) const;
  uint8_t clampMinDuty(uint8_t dutyPct) const;

  DeviceConfig config_;
  bool hasGpuTemp_ = false;
  float gpuTempC_ = 0.0f;
  bool hasCpuTemp_ = false;
  float cpuTempC_ = 0.0f;
  float effectiveCurveTempC_ = 0.0f;
  bool hasEffectiveTemp_ = false;
  uint32_t lastTelemetryMs_ = 0;
  uint32_t lastRpmSampleMs_ = 0;
  bool failsafeActive_ = true;
  uint8_t targetDutyPct_ = DEFAULT_FAILSAFE_DUTY_PCT;
  uint8_t appliedDutyPct_ = DEFAULT_FAILSAFE_DUTY_PCT;
  uint32_t rpm_ = 0;
};
