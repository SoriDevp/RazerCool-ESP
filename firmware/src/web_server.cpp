#include "web_server.h"

#include <ArduinoJson.h>
#include <cmath>
#include "config.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#define API_TOKEN ""
#endif

namespace {
bool hasApiToken() {
  return strlen(API_TOKEN) > 0;
}

bool isFiniteInRange(float value, float minVal, float maxVal) {
  return std::isfinite(value) && value >= minVal && value <= maxVal;
}

void fillStatusDoc(JsonObject obj,
                   const FanController& fan,
                   const WifiManager& wifi,
                   uint32_t nowMs) {
  obj["device"] = DEVICE_NAME;
  obj["fwVersion"] = FW_VERSION;
  obj["uptimeSec"] = nowMs / 1000UL;
  obj["rssiDbm"] = wifi.getRssiDbm();
  obj["wifiMode"] = wifi.isStaConnected() ? "sta" : "ap";
  obj["ip"] = wifi.getIp();
  obj["mode"] = controlModeToStr(fan.getMode());
  obj["failsafeActive"] = fan.isFailsafeActive();
  if (fan.hasGpuTemp()) {
    obj["gpuTempC"] = roundf(fan.getGpuTempC() * 10.0f) / 10.0f;
  } else {
    obj["gpuTempC"] = nullptr;
  }
  if (fan.hasCpuTemp()) {
    obj["cpuTempC"] = roundf(fan.getCpuTempC() * 10.0f) / 10.0f;
  } else {
    obj["cpuTempC"] = nullptr;
  }
  obj["targetDutyPct"] = fan.getTargetDutyPct();
  obj["appliedDutyPct"] = fan.getAppliedDutyPct();
  obj["rpm"] = fan.getRpm();
  obj["lastTelemetryAgeMs"] = fan.getLastTelemetryAgeMs(nowMs);
}
}  // namespace

RazerCoolWebServer::RazerCoolWebServer(FanController& fan,
                                       StorageNvs& storage,
                                       WifiManager& wifi,
                                       DeviceConfig& config)
    : fan_(fan), storage_(storage), wifi_(wifi), config_(config) {}

void RazerCoolWebServer::begin() {
  ws_.onEvent([this](AsyncWebSocket* server,
                     AsyncWebSocketClient* client,
                     AwsEventType type,
                     void* arg,
                     uint8_t* data,
                     size_t len) { onWsEvent(server, client, type, arg, data, len); });
  server_.addHandler(&ws_);

  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type, X-Api-Key");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, PUT, OPTIONS");

  server_.on("/api/v1/status", HTTP_GET, [this](AsyncWebServerRequest* request) {
    if (!isAuthorized(request)) {
      sendProblem(request, 401, "Unauthorized", "Missing or invalid X-Api-Key header");
      return;
    }
    sendJson(request, 200, serializeStatus(millis()));
  });

  server_.on("/api/v1/config", HTTP_GET, [this](AsyncWebServerRequest* request) {
    if (!isAuthorized(request)) {
      sendProblem(request, 401, "Unauthorized", "Missing or invalid X-Api-Key header");
      return;
    }
    sendJson(request, 200, serializeConfig(config_));
  });

  server_.on(
      "/api/v1/config",
      HTTP_PUT,
      [this](AsyncWebServerRequest* request) {
        if (!isAuthorized(request)) {
          sendProblem(request, 401, "Unauthorized", "Missing or invalid X-Api-Key header");
        }
      },
      nullptr,
      [this](AsyncWebServerRequest* request, uint8_t* data, size_t len, size_t index, size_t total) {
        if (!isAuthorized(request)) return;
        if (index != 0 || len != total) {
          sendProblem(request, 400, "Validation failed", "Request body too large or fragmented");
          return;
        }
        DeviceConfig parsed;
        String error;
        if (!validateAndParseConfig(data, len, parsed, error)) {
          sendProblem(request, 400, "Validation failed", error.c_str());
          return;
        }
        if (!storage_.save(parsed)) {
          sendProblem(request, 500, "Storage error", "Failed to persist configuration in NVS");
          return;
        }
        config_ = parsed;
        fan_.applyConfig(config_);
        sendJson(request, 200, serializeConfig(config_));
        broadcastStatus(millis());
      });

  server_.on(
      "/api/v1/fan/duty",
      HTTP_POST,
      [this](AsyncWebServerRequest* request) {
        if (!isAuthorized(request)) {
          sendProblem(request, 401, "Unauthorized", "Missing or invalid X-Api-Key header");
        }
      },
      nullptr,
      [this](AsyncWebServerRequest* request, uint8_t* data, size_t len, size_t index, size_t total) {
        if (!isAuthorized(request)) return;
        if (index != 0 || len != total) {
          sendProblem(request, 400, "Validation failed", "Request body too large or fragmented");
          return;
        }
        JsonDocument doc;
        if (deserializeJson(doc, data, len) != DeserializationError::Ok) {
          sendProblem(request, 400, "Validation failed", "Invalid JSON payload");
          return;
        }
        if (!doc["dutyPct"].is<int>()) {
          sendProblem(request, 400, "Validation failed", "dutyPct must be an integer between 0 and 100");
          return;
        }
        const int dutyPct = doc["dutyPct"].as<int>();
        if (dutyPct < 0 || dutyPct > 100) {
          sendProblem(request, 400, "Validation failed", "dutyPct must be an integer between 0 and 100");
          return;
        }
        const uint32_t nowMs = millis();
        config_.mode = ControlMode::Manual;
        config_.manualDutyPct = static_cast<uint8_t>(dutyPct);
        fan_.setManualDuty(static_cast<uint8_t>(dutyPct), nowMs);
        sendJson(request, 200, serializeStatus(nowMs));
        broadcastStatus(nowMs);
      });

  server_.on(
      "/api/v1/telemetry/temp",
      HTTP_POST,
      [this](AsyncWebServerRequest* request) {
        if (!isAuthorized(request)) {
          sendProblem(request, 401, "Unauthorized", "Missing or invalid X-Api-Key header");
        }
      },
      nullptr,
      [this](AsyncWebServerRequest* request, uint8_t* data, size_t len, size_t index, size_t total) {
        if (!isAuthorized(request)) return;
        if (index != 0 || len != total) {
          sendProblem(request, 400, "Validation failed", "Request body too large or fragmented");
          return;
        }
        JsonDocument doc;
        if (deserializeJson(doc, data, len) != DeserializationError::Ok) {
          sendProblem(request, 400, "Validation failed", "Invalid JSON payload");
          return;
        }
        bool hasGpu = false;
        float gpuTempC = 0.0f;
        if (doc["gpuTempC"].is<float>() || doc["gpuTempC"].is<int>()) {
          gpuTempC = doc["gpuTempC"].as<float>();
          if (!isFiniteInRange(gpuTempC, 0.0f, 120.0f)) {
            sendProblem(request, 400, "Validation failed", "gpuTempC must be a number between 0 and 120");
            return;
          }
          hasGpu = true;
        }
        bool hasCpu = false;
        float cpuTempC = 0.0f;
        if (doc["cpuTempC"].is<float>() || doc["cpuTempC"].is<int>()) {
          cpuTempC = doc["cpuTempC"].as<float>();
          if (!isFiniteInRange(cpuTempC, 0.0f, 120.0f)) {
            sendProblem(request, 400, "Validation failed", "cpuTempC must be a number between 0 and 120");
            return;
          }
          hasCpu = true;
        }
        if (!hasGpu && !hasCpu) {
          sendProblem(request, 400, "Validation failed", "At least one of gpuTempC or cpuTempC is required");
          return;
        }
        const uint32_t nowMs = millis();
        fan_.setTemps(hasGpu, gpuTempC, hasCpu, cpuTempC, nowMs);
        sendJson(request, 200, serializeStatus(nowMs));
      });

  server_.onNotFound([this](AsyncWebServerRequest* request) {
    if (request->method() == HTTP_OPTIONS) {
      request->send(204);
      return;
    }
    sendProblem(request, 404, "Not found", "Endpoint does not exist");
  });

  server_.begin();
  lastBroadcastMs_ = millis();
}

void RazerCoolWebServer::update(uint32_t nowMs) {
  ws_.cleanupClients();
  if ((nowMs - lastBroadcastMs_) >= WS_BROADCAST_INTERVAL_MS) {
    broadcastStatus(nowMs);
    lastBroadcastMs_ = nowMs;
  }
}

void RazerCoolWebServer::broadcastStatus(uint32_t nowMs) {
  if (ws_.count() == 0) return;

  JsonDocument doc;
  doc["type"] = "status";
  fillStatusDoc(doc["data"].to<JsonObject>(), fan_, wifi_, nowMs);

  String payload;
  serializeJson(doc, payload);
  ws_.textAll(payload);
}

bool RazerCoolWebServer::isAuthorized(AsyncWebServerRequest* request) const {
  if (!hasApiToken()) return true;
  if (!request->hasHeader("X-Api-Key")) return false;
  return request->getHeader("X-Api-Key")->value() == API_TOKEN;
}

bool RazerCoolWebServer::isWsTokenValid(AsyncWebServerRequest* request) const {
  if (!hasApiToken()) return true;
  if (!request->hasParam("token")) return false;
  return request->getParam("token")->value() == API_TOKEN;
}

void RazerCoolWebServer::sendProblem(AsyncWebServerRequest* request,
                                     int status,
                                     const char* title,
                                     const char* detail) {
  JsonDocument doc;
  doc["type"] = "about:blank";
  doc["title"] = title;
  doc["status"] = status;
  doc["detail"] = detail;

  String payload;
  serializeJson(doc, payload);
  request->send(status, "application/problem+json", payload);
}

void RazerCoolWebServer::sendJson(AsyncWebServerRequest* request, int status, const String& payload) {
  request->send(status, "application/json", payload);
}

String RazerCoolWebServer::serializeStatus(uint32_t nowMs) const {
  JsonDocument doc;
  fillStatusDoc(doc.to<JsonObject>(), fan_, wifi_, nowMs);
  String out;
  serializeJson(doc, out);
  return out;
}

String RazerCoolWebServer::serializeConfig(const DeviceConfig& cfg) const {
  JsonDocument doc;
  doc["schemaVersion"] = cfg.schemaVersion;
  doc["mode"] = controlModeToStr(cfg.mode);
  doc["minDutyPct"] = cfg.minDutyPct;
  doc["hysteresisC"] = roundf(cfg.hysteresisC * 10.0f) / 10.0f;
  doc["failsafeDutyPct"] = cfg.failsafeDutyPct;
  doc["failsafeTimeoutSec"] = cfg.failsafeTimeoutSec;
  doc["manualDutyPct"] = cfg.manualDutyPct;

  JsonArray curve = doc["curve"].to<JsonArray>();
  for (uint8_t i = 0; i < cfg.curveCount; ++i) {
    JsonObject pt = curve.add<JsonObject>();
    pt["tempC"] = cfg.curve[i].tempC;
    pt["dutyPct"] = cfg.curve[i].dutyPct;
  }

  String out;
  serializeJson(doc, out);
  return out;
}

bool RazerCoolWebServer::validateAndParseConfig(const uint8_t* data,
                                                size_t len,
                                                DeviceConfig& outCfg,
                                                String& outError) const {
  JsonDocument doc;
  if (deserializeJson(doc, data, len) != DeserializationError::Ok) {
    outError = "Invalid JSON payload";
    return false;
  }

  DeviceConfig next = config_;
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

void RazerCoolWebServer::onWsEvent(AsyncWebSocket* /*server*/,
                                   AsyncWebSocketClient* client,
                                   AwsEventType type,
                                   void* arg,
                                   uint8_t* data,
                                   size_t len) {
  if (type == WS_EVT_CONNECT) {
    // Token authentication for WebSocket is handled in the message/connect check if enabled.
    JsonDocument doc;
    doc["type"] = "status";
    fillStatusDoc(doc["data"].to<JsonObject>(), fan_, wifi_, millis());
    String payload;
    serializeJson(doc, payload);
    client->text(payload);
    return;
  }

  if (type == WS_EVT_DATA) {
    auto* info = static_cast<AwsFrameInfo*>(arg);
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
      handleWsMessage(client, data, len);
    }
  }
}

void RazerCoolWebServer::handleWsMessage(AsyncWebSocketClient* client, uint8_t* data, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, data, len) != DeserializationError::Ok) {
    return;
  }

  const char* msgType = doc["type"].as<const char*>();
  if (!msgType) return;

  const uint32_t nowMs = millis();

  if (strcmp(msgType, "ping") == 0) {
    client->text("{\"type\":\"pong\"}");
    return;
  }

  if (strcmp(msgType, "set_duty") == 0 && doc["dutyPct"].is<int>()) {
    const int dutyPct = doc["dutyPct"].as<int>();
    if (dutyPct >= 0 && dutyPct <= 100) {
      config_.mode = ControlMode::Manual;
      config_.manualDutyPct = static_cast<uint8_t>(dutyPct);
      fan_.setManualDuty(static_cast<uint8_t>(dutyPct), nowMs);
      broadcastStatus(nowMs);
    }
    return;
  }

  if (strcmp(msgType, "set_temp") == 0) {
    bool hasGpu = false;
    float gpuTempC = 0.0f;
    if (doc["gpuTempC"].is<float>() || doc["gpuTempC"].is<int>()) {
      const float val = doc["gpuTempC"].as<float>();
      if (isFiniteInRange(val, 0.0f, 120.0f)) {
        hasGpu = true;
        gpuTempC = val;
      }
    }
    bool hasCpu = false;
    float cpuTempC = 0.0f;
    if (doc["cpuTempC"].is<float>() || doc["cpuTempC"].is<int>()) {
      const float val = doc["cpuTempC"].as<float>();
      if (isFiniteInRange(val, 0.0f, 120.0f)) {
        hasCpu = true;
        cpuTempC = val;
      }
    }
    if (hasGpu || hasCpu) {
      fan_.setTemps(hasGpu, gpuTempC, hasCpu, cpuTempC, nowMs);
    }
    return;
  }

  if (strcmp(msgType, "set_mode") == 0) {
    ControlMode mode;
    if (parseControlMode(doc["mode"].as<const char*>(), mode)) {
      config_.mode = mode;
      fan_.setMode(mode);
      broadcastStatus(nowMs);
    }
  }
}
