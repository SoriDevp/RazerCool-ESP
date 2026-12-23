#include "fan_controller.h"

#include "config.h"

namespace {
volatile uint32_t g_tachPulses = 0;

void IRAM_ATTR onTachPulse() {
  g_tachPulses++;
}
}  // namespace

void FanController::begin(const DeviceConfig& initialConfig) {
  config_ = initialConfig;

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PWM_GPIO, PWM_FREQ_HZ, PWM_RESOLUTION_BITS);
#else
  ledcSetup(PWM_LEDC_CHANNEL, PWM_FREQ_HZ, PWM_RESOLUTION_BITS);
  ledcAttachPin(PWM_GPIO, PWM_LEDC_CHANNEL);
#endif

  pinMode(TACH_GPIO, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TACH_GPIO), onTachPulse, FALLING);

  const uint32_t nowMs = millis();
  lastRpmSampleMs_ = nowMs;
  failsafeActive_ = true;
  targetDutyPct_ = config_.failsafeDutyPct;
  writeHardwareDuty(targetDutyPct_);
}

void FanController::applyConfig(const DeviceConfig& cfg) {
  config_ = cfg;
  if (config_.mode == ControlMode::Manual) {
    targetDutyPct_ = clampMinDuty(config_.manualDutyPct);
    writeHardwareDuty(targetDutyPct_);
  } else if (hasGpuTemp_ && !failsafeActive_) {
    targetDutyPct_ = computeAutoDuty(effectiveCurveTempC_);
    writeHardwareDuty(targetDutyPct_);
  }
}

void FanController::setMode(ControlMode mode) {
  config_.mode = mode;
  if (mode == ControlMode::Manual) {
    targetDutyPct_ = clampMinDuty(config_.manualDutyPct);
    writeHardwareDuty(targetDutyPct_);
  } else if (hasGpuTemp_ && !failsafeActive_) {
    targetDutyPct_ = computeAutoDuty(effectiveCurveTempC_);
    writeHardwareDuty(targetDutyPct_);
  }
}

void FanController::setManualDuty(uint8_t dutyPct, uint32_t nowMs) {
  config_.mode = ControlMode::Manual;
  config_.manualDutyPct = dutyPct;
  lastTelemetryMs_ = nowMs;
  failsafeActive_ = false;
  targetDutyPct_ = clampMinDuty(dutyPct);
  writeHardwareDuty(targetDutyPct_);
}

void FanController::setGpuTemp(float tempC, uint32_t nowMs) {
  setTemps(true, tempC, hasCpuTemp_, cpuTempC_, nowMs);
}

void FanController::setTemps(bool hasGpu,
                             float gpuTempC,
                             bool hasCpu,
                             float cpuTempC,
                             uint32_t nowMs) {
  if (hasGpu) {
    hasGpuTemp_ = true;
    gpuTempC_ = gpuTempC;
  }
  if (hasCpu) {
    hasCpuTemp_ = true;
    cpuTempC_ = cpuTempC;
  }
  if (!hasGpu && !hasCpu) {
    return;
  }

  // Control curve follows the hottest available source (GPU or CPU).
  float controlTempC = hasGpuTemp_ ? gpuTempC_ : cpuTempC_;
  if (hasCpuTemp_ && cpuTempC_ > controlTempC) {
    controlTempC = cpuTempC_;
  }

  lastTelemetryMs_ = nowMs;
  failsafeActive_ = false;

  if (!hasEffectiveTemp_) {
    effectiveCurveTempC_ = controlTempC;
    hasEffectiveTemp_ = true;
  } else if (controlTempC > effectiveCurveTempC_) {
    // React immediately on rising temperature for thermal safety.
    effectiveCurveTempC_ = controlTempC;
  } else if ((effectiveCurveTempC_ - controlTempC) >= config_.hysteresisC) {
    effectiveCurveTempC_ = controlTempC;
  }

  if (config_.mode == ControlMode::Auto) {
    targetDutyPct_ = computeAutoDuty(effectiveCurveTempC_);
    writeHardwareDuty(targetDutyPct_);
  }
}

uint32_t FanController::getLastTelemetryAgeMs(uint32_t nowMs) const {
  if (!hasGpuTemp_ && !hasCpuTemp_ && lastTelemetryMs_ == 0) {
    return nowMs;
  }
  return nowMs - lastTelemetryMs_;
}

void FanController::update(uint32_t nowMs) {
  // Sample RPM every RPM_SAMPLE_INTERVAL_MS.
  const uint32_t elapsedRpmMs = nowMs - lastRpmSampleMs_;
  if (elapsedRpmMs >= RPM_SAMPLE_INTERVAL_MS) {
    noInterrupts();
    const uint32_t pulses = g_tachPulses;
    g_tachPulses = 0;
    interrupts();

    const float revs = static_cast<float>(pulses) / static_cast<float>(TACH_PULSES_PER_REV);
    rpm_ = static_cast<uint32_t>((revs * 60000.0f) / static_cast<float>(elapsedRpmMs));
    lastRpmSampleMs_ = nowMs;
  }

  // Watchdog failsafe check in auto mode (or before any telemetry arrives).
  const uint32_t timeoutMs = static_cast<uint32_t>(config_.failsafeTimeoutSec) * 1000UL;
  const bool timedOut = (nowMs - lastTelemetryMs_) >= timeoutMs;
  if (config_.mode == ControlMode::Auto && timedOut) {
    if (!failsafeActive_) {
      failsafeActive_ = true;
    }
    targetDutyPct_ = config_.failsafeDutyPct;
    if (appliedDutyPct_ != targetDutyPct_) {
      writeHardwareDuty(targetDutyPct_);
    }
  }
}

uint8_t FanController::clampMinDuty(uint8_t dutyPct) const {
  if (dutyPct == 0) return 0;
  const uint8_t clamped = dutyPct > 100 ? 100 : dutyPct;
  const uint8_t minPct = config_.minDutyPct > 99 ? 99 : config_.minDutyPct;
  // 0% -> 0% (off), 1..100% -> minPct..100% linearly (1% -> 40%, 100% -> 100%).
  const float scaled = static_cast<float>(minPct) +
                       (static_cast<float>(clamped - 1) * static_cast<float>(100 - minPct)) / 99.0f;
  return static_cast<uint8_t>(constrain(static_cast<int>(lroundf(scaled)), 0, 100));
}

uint8_t FanController::computeAutoDuty(float tempC) const {
  if (config_.curveCount == 0) return config_.failsafeDutyPct;
  if (tempC <= config_.curve[0].tempC) {
    return clampMinDuty(config_.curve[0].dutyPct);
  }
  const uint8_t last = config_.curveCount - 1;
  if (tempC >= config_.curve[last].tempC) {
    return clampMinDuty(config_.curve[last].dutyPct);
  }

  for (uint8_t i = 0; i < last; ++i) {
    const CurvePoint& p0 = config_.curve[i];
    const CurvePoint& p1 = config_.curve[i + 1];
    if (tempC >= p0.tempC && tempC <= p1.tempC) {
      const float span = p1.tempC - p0.tempC;
      if (span <= 0.0f) return clampMinDuty(p1.dutyPct);
      const float ratio = (tempC - p0.tempC) / span;
      const float interp = static_cast<float>(p0.dutyPct) +
                           ratio * static_cast<float>(p1.dutyPct - p0.dutyPct);
      const int rounded = static_cast<int>(lroundf(interp));
      return clampMinDuty(static_cast<uint8_t>(constrain(rounded, 0, 100)));
    }
  }
  return config_.failsafeDutyPct;
}

void FanController::writeHardwareDuty(uint8_t dutyPct) {
  const uint8_t clamped = dutyPct > 100 ? 100 : dutyPct;
  appliedDutyPct_ = clamped;

  const uint32_t maxDuty = (1UL << PWM_RESOLUTION_BITS) - 1UL;
  uint32_t rawDuty = (static_cast<uint32_t>(clamped) * maxDuty) / 100UL;
  if (PWM_INVERTED) {
    rawDuty = maxDuty - rawDuty;
  }

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PWM_GPIO, rawDuty);
#else
  ledcWrite(PWM_LEDC_CHANNEL, rawDuty);
#endif
}
