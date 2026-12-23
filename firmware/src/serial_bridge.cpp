#include "serial_bridge.h"

#include <ArduinoJson.h>
#include <WiFi.h>
#include <cmath>
#include "config.h"

namespace {
constexpr size_t MAX_LINE_BYTES = 1024;

bool isFiniteInRange(float value, float minVal, float maxVal) {
  return std::isfinite(value) && value >= minVal && value <= maxVal;
}

bool parseConfigObject(JsonObjectConst doc,
                       const DeviceConfig& current,
                       DeviceConfig& outCfg,
                       String& outError) {
  DeviceConfig next = current;
  next.schemaVersion = SCHEMA_VERSION;

  ControlMode parsedMode;
  if (!parseControlMode(doc["mode"].as<const char*>(), parsedMode)) {
    outError = "mode must be 'auto' or 'manual'";
    return false;
  }
  next.mode = parsedMode;

  if (!doc["minDutyPct"].is<int>()) {
    outError = "minDutyPct must be an integer between 0 and 80";
    return false;
  }
  const int minDuty = doc["minDutyPct"].as<int>();
  if (minDuty < 0 || minDuty > 80) {
    outError = "minDutyPct must be an integer between 0 and 80";
    return false;
  }
  next.minDutyPct = static_cast<uint8_t>(minDuty);

  if (!doc["hysteresisC"].is<float>() && !doc["hysteresisC"].is<int>()) {
    outError = "hysteresisC must be a number between 0 and 10";
    return false;
  }
  const float hyst = doc["hysteresisC"].as<float>();
  if (!isFiniteInRange(hyst, 0.0f, 10.0f)) {
    outError = "hysteresisC must be a number between 0 and 10";
    return false;
  }
  next.hysteresisC = hyst;

  if (!doc["failsafeDutyPct"].is<int>()) {
    outError = "failsafeDutyPct must be an integer between 30 and 100";
    return false;
  }
  const int fsDuty = doc["failsafeDutyPct"].as<int>();
  if (fsDuty < 30 || fsDuty > 100) {
    outError = "failsafeDutyPct must be an integer between 30 and 100";
    return false;
  }
  next.failsafeDutyPct = static_cast<uint8_t>(fsDuty);

  if (!doc["failsafeTimeoutSec"].is<int>()) {
    outError = "failsafeTimeoutSec must be an integer between 5 and 60";
    return false;
  }
  const int fsTimeout = doc["failsafeTimeoutSec"].as<int>();
  if (fsTimeout < 5 || fsTimeout > 60) {
    outError = "failsafeTimeoutSec must be an integer between 5 and 60";
    return false;
  }
  next.failsafeTimeoutSec = static_cast<uint8_t>(fsTimeout);

  if (!doc["manualDutyPct"].is<int>()) {
    outError = "manualDutyPct must be an integer between 0 and 100";
    return false;
  }
  const int manualDuty = doc["manualDutyPct"].as<int>();
  if (manualDuty < 0 || manualDuty > 100) {
    outError = "manualDutyPct must be an integer between 0 and 100";
    return false;
  }
  next.manualDutyPct = static_cast<uint8_t>(manualDuty);

  JsonArrayConst curve = doc["curve"].as<JsonArrayConst>();
  if (curve.isNull() || curve.size() < MIN_CURVE_POINTS || curve.size() > MAX_CURVE_POINTS) {
    outError = "curve must contain between 2 and 10 points";
    return false;
  }

  float prevTemp = -1.0f;
  uint8_t idx = 0;
  for (JsonObjectConst pt : curve) {
    if ((!pt["tempC"].is<float>() && !pt["tempC"].is<int>()) || !pt["dutyPct"].is<int>()) {
      outError = "each curve point must have numeric tempC and integer dutyPct";
      return false;
    }
    const float t = pt["tempC"].as<float>();
    const int d = pt["dutyPct"].as<int>();
    if (!isFiniteInRange(t, 0.0f, 110.0f) || d < 0 || d > 100) {
      outError = "curve point out of range (tempC 0..110, dutyPct 0..100)";
      return false;
    }
    if (idx > 0 && t <= prevTemp) {
      outError = "curve tempC values must be strictly increasing";
      return false;
    }
    next.curve[idx] = {t, static_cast<uint8_t>(d)};
    prevTemp = t;
    idx++;
  }
  next.curveCount = idx;
  outCfg = next;
  return true;
}
}  // namespace

SerialBridge::SerialBridge(FanController& fan,
                           StorageNvs& storage,
                           WifiManager& wifi,
                           DeviceConfig& config)
    : fan_(fan), storage_(storage), wifi_(wifi), config_(config) {
  rxBuffer_.reserve(256);
}

void SerialBridge::update(uint32_t nowMs) {
  while (Serial.available() > 0) {
    const char ch = static_cast<char>(Serial.read());
    if (ch == '\r') {
      continue;
    }
    if (ch == '\n') {
      if (!rxBuffer_.isEmpty()) {
        handleLine(rxBuffer_, nowMs);
        rxBuffer_ = "";
      }
      continue;
    }
    if (rxBuffer_.length() < MAX_LINE_BYTES) {
      rxBuffer_ += ch;
    } else {
      rxBuffer_ = "";
      sendError("Line exceeds maximum length");
    }
  }
}

void SerialBridge::handleLine(const String& line, uint32_t nowMs) {
  if (!line.startsWith("{")) {
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, line) != DeserializationError::Ok) {
    sendError("Invalid JSON payload");
    return;
  }

  const char* msgType = doc["type"].as<const char*>();
  if (!msgType) {
    sendError("Missing type field");
    return;
  }

  if (strcmp(msgType, "ping") == 0) {
    Serial.println("{\"type\":\"pong\"}");
    return;
  }

  if (strcmp(msgType, "get_status") == 0) {
    sendStatus(nowMs);
    return;
  }

  if (strcmp(msgType, "get_config") == 0) {
    sendConfig();
    return;
  }

  if (strcmp(msgType, "save_config") == 0) {
    JsonObjectConst data = doc["data"].as<JsonObjectConst>();
    if (data.isNull()) {
      sendError("Missing data object");
      return;
    }
    DeviceConfig parsed;
    String error;
    if (!parseConfigObject(data, config_, parsed, error)) {
      sendError(error.c_str());
      return;
    }
    if (!storage_.save(parsed)) {
      sendError("Failed to persist configuration in NVS");
      return;
    }
    config_ = parsed;
    fan_.applyConfig(config_);
    sendConfig();
    return;
  }

  if (strcmp(msgType, "set_duty") == 0) {
    if (!doc["dutyPct"].is<int>()) {
      sendError("dutyPct must be an integer between 0 and 100");
      return;
    }
    const int dutyPct = doc["dutyPct"].as<int>();
    if (dutyPct < 0 || dutyPct > 100) {
      sendError("dutyPct must be an integer between 0 and 100");
      return;
    }
    config_.mode = ControlMode::Manual;
    config_.manualDutyPct = static_cast<uint8_t>(dutyPct);
    fan_.setManualDuty(static_cast<uint8_t>(dutyPct), nowMs);
    sendStatus(nowMs);
    return;
  }

  if (strcmp(msgType, "set_temp") == 0) {
    bool hasGpu = false;
    float gpuTempC = 0.0f;
    if (doc["gpuTempC"].is<float>() || doc["gpuTempC"].is<int>()) {
      const float val = doc["gpuTempC"].as<float>();
      if (!isFiniteInRange(val, 0.0f, 120.0f)) {
        sendError("gpuTempC must be a number between 0 and 120");
        return;
      }
      hasGpu = true;
      gpuTempC = val;
    }
    bool hasCpu = false;
    float cpuTempC = 0.0f;
    if (doc["cpuTempC"].is<float>() || doc["cpuTempC"].is<int>()) {
      const float val = doc["cpuTempC"].as<float>();
      if (!isFiniteInRange(val, 0.0f, 120.0f)) {
        sendError("cpuTempC must be a number between 0 and 120");
        return;
      }
      hasCpu = true;
      cpuTempC = val;
    }
    if (!hasGpu && !hasCpu) {
      sendError("At least one of gpuTempC or cpuTempC is required");
      return;
    }
    fan_.setTemps(hasGpu, gpuTempC, hasCpu, cpuTempC, nowMs);
    sendStatus(nowMs);
    return;
  }

  if (strcmp(msgType, "set_mode") == 0) {
    ControlMode mode;
    if (!parseControlMode(doc["mode"].as<const char*>(), mode)) {
      sendError("mode must be 'auto' or 'manual'");
      return;
    }
    config_.mode = mode;
    fan_.setMode(mode);
    sendStatus(nowMs);
    return;
  }

  if (strcmp(msgType, "wifi_scan") == 0) {
    sendWifiScan();
    return;
  }

  if (strcmp(msgType, "wifi_status") == 0) {
    sendWifiStatus();
    return;
  }

  if (strcmp(msgType, "wifi_save") == 0) {
    handleWifiSave(line);
    return;
  }

  sendError("Unknown message type");
}

void SerialBridge::sendStatus(uint32_t nowMs) {
  JsonDocument doc;
  doc["type"] = "status";
  JsonObject obj = doc["data"].to<JsonObject>();
  obj["device"] = DEVICE_NAME;
  obj["fwVersion"] = FW_VERSION;
  obj["uptimeSec"] = nowMs / 1000UL;
  obj["rssiDbm"] = wifi_.getRssiDbm();
  obj["wifiMode"] = wifi_.isStaConnected() ? "sta" : "ap";
  obj["ip"] = wifi_.getIp();
  obj["mode"] = controlModeToStr(fan_.getMode());
  obj["failsafeActive"] = fan_.isFailsafeActive();
  if (fan_.hasGpuTemp()) {
    obj["gpuTempC"] = roundf(fan_.getGpuTempC() * 10.0f) / 10.0f;
  } else {
    obj["gpuTempC"] = nullptr;
  }
  if (fan_.hasCpuTemp()) {
    obj["cpuTempC"] = roundf(fan_.getCpuTempC() * 10.0f) / 10.0f;
  } else {
    obj["cpuTempC"] = nullptr;
  }
  obj["targetDutyPct"] = fan_.getTargetDutyPct();
  obj["appliedDutyPct"] = fan_.getAppliedDutyPct();
  obj["rpm"] = fan_.getRpm();
  obj["lastTelemetryAgeMs"] = fan_.getLastTelemetryAgeMs(nowMs);

  serializeJson(doc, Serial);
  Serial.println();
}

void SerialBridge::sendConfig() {
  JsonDocument doc;
  doc["type"] = "config";
  JsonObject obj = doc["data"].to<JsonObject>();
  obj["schemaVersion"] = config_.schemaVersion;
  obj["mode"] = controlModeToStr(config_.mode);
  obj["minDutyPct"] = config_.minDutyPct;
  obj["hysteresisC"] = roundf(config_.hysteresisC * 10.0f) / 10.0f;
  obj["failsafeDutyPct"] = config_.failsafeDutyPct;
  obj["failsafeTimeoutSec"] = config_.failsafeTimeoutSec;
  obj["manualDutyPct"] = config_.manualDutyPct;

  JsonArray curve = obj["curve"].to<JsonArray>();
  for (uint8_t i = 0; i < config_.curveCount; ++i) {
    JsonObject pt = curve.add<JsonObject>();
    pt["tempC"] = config_.curve[i].tempC;
    pt["dutyPct"] = config_.curve[i].dutyPct;
  }

  serializeJson(doc, Serial);
  Serial.println();
}

void SerialBridge::sendWifiScan() {
  const int count = WiFi.scanNetworks(false, false);

  JsonDocument doc;
  doc["type"] = "wifi_scan";
  JsonArray arr = doc["data"].to<JsonArray>();

  if (count > 0) {
    const int limit = count > 20 ? 20 : count;
    for (int i = 0; i < limit; ++i) {
      JsonObject net = arr.add<JsonObject>();
      net["ssid"] = WiFi.SSID(i);
      net["rssi"] = WiFi.RSSI(i);
      net["secured"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    }
  }
  WiFi.scanDelete();

  serializeJson(doc, Serial);
  Serial.println();
}

void SerialBridge::sendWifiStatus() {
  const WifiConfig& wc = wifi_.getConfig();
  JsonDocument doc;
  doc["type"] = "wifi_status";
  JsonObject obj = doc["data"].to<JsonObject>();
  obj["ssid"] = wc.ssid;
  obj["hasPassword"] = strlen(wc.password) > 0;
  obj["useStaticIp"] = wc.useStaticIp;
  obj["ip"] = wifi_.isStaConnected() ? wifi_.getIp() : String(wc.ip);
  obj["gateway"] = wc.gateway;
  obj["subnet"] = wc.subnet;
  obj["dns"] = wc.dns;
  obj["connected"] = wifi_.isStaConnected();
  obj["rssiDbm"] = wifi_.getRssiDbm();

  serializeJson(doc, Serial);
  Serial.println();
}

void SerialBridge::handleWifiSave(const String& line) {
  JsonDocument doc;
  if (deserializeJson(doc, line) != DeserializationError::Ok) {
    sendError("Invalid JSON payload");
    return;
  }
  JsonObjectConst data = doc["data"].as<JsonObjectConst>();
  if (data.isNull()) {
    sendError("Missing data object");
    return;
  }

  const char* ssid = data["ssid"].as<const char*>();
  if (!ssid || strlen(ssid) == 0 || strlen(ssid) > 32) {
    sendError("ssid must be between 1 and 32 characters");
    return;
  }

  WifiConfig next = wifi_.getConfig();
  next.schemaVersion = SCHEMA_VERSION;
  strlcpy(next.ssid, ssid, sizeof(next.ssid));

  if (data["password"].is<const char*>()) {
    const char* pwd = data["password"].as<const char*>();
    if (strlen(pwd) > 64) {
      sendError("password exceeds 64 characters");
      return;
    }
    strlcpy(next.password, pwd, sizeof(next.password));
  }

  next.useStaticIp = data["useStaticIp"].as<bool>();
  if (next.useStaticIp) {
    const char* ipStr = data["ip"].as<const char*>();
    const char* gwStr = data["gateway"].as<const char*>();
    const char* snStr = data["subnet"].as<const char*>();
    const char* dnsStr = data["dns"].as<const char*>();

    IPAddress testIp;
    if (!ipStr || !testIp.fromString(ipStr)) {
      sendError("Invalid static IPv4 address");
      return;
    }
    if (!gwStr || !testIp.fromString(gwStr)) {
      sendError("Invalid gateway IPv4 address");
      return;
    }
    const char* maskVal = (snStr && strlen(snStr) > 0) ? snStr : "255.255.255.0";
    if (!testIp.fromString(maskVal)) {
      sendError("Invalid subnet mask");
      return;
    }
    strlcpy(next.ip, ipStr, sizeof(next.ip));
    strlcpy(next.gateway, gwStr, sizeof(next.gateway));
    strlcpy(next.subnet, maskVal, sizeof(next.subnet));
    if (dnsStr && strlen(dnsStr) > 0) {
      if (!testIp.fromString(dnsStr)) {
        sendError("Invalid DNS IPv4 address");
        return;
      }
      strlcpy(next.dns, dnsStr, sizeof(next.dns));
    } else {
      next.dns[0] = '\0';
    }
  } else {
    next.ip[0] = '\0';
    next.gateway[0] = '\0';
    strlcpy(next.subnet, "255.255.255.0", sizeof(next.subnet));
    next.dns[0] = '\0';
  }

  if (!storage_.saveWifi(next)) {
    sendError("Failed to persist WiFi config in NVS");
    return;
  }

  wifi_.applyConfig(next);
  sendWifiStatus();
}

void SerialBridge::sendError(const char* detail) {
  JsonDocument doc;
  doc["type"] = "error";
  doc["detail"] = detail;
  serializeJson(doc, Serial);
  Serial.println();
}

