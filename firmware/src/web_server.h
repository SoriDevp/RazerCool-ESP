#pragma once

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include "fan_controller.h"
#include "storage_nvs.h"
#include "wifi_manager.h"

class RazerCoolWebServer {
 public:
  RazerCoolWebServer(FanController& fan,
                     StorageNvs& storage,
                     WifiManager& wifi,
                     DeviceConfig& config);

  void begin();
  void update(uint32_t nowMs);
  void broadcastStatus(uint32_t nowMs);

 private:
  bool isAuthorized(AsyncWebServerRequest* request) const;
  bool isWsTokenValid(AsyncWebServerRequest* request) const;
  void sendProblem(AsyncWebServerRequest* request, int status, const char* title, const char* detail);
  void sendJson(AsyncWebServerRequest* request, int status, const String& payload);

  String serializeStatus(uint32_t nowMs) const;
  String serializeConfig(const DeviceConfig& cfg) const;
  bool validateAndParseConfig(const uint8_t* data, size_t len, DeviceConfig& outCfg, String& outError) const;

  void onWsEvent(AsyncWebSocket* server,
                 AsyncWebSocketClient* client,
                 AwsEventType type,
                 void* arg,
                 uint8_t* data,
                 size_t len);
  void handleWsMessage(AsyncWebSocketClient* client, uint8_t* data, size_t len);

  FanController& fan_;
  StorageNvs& storage_;
  WifiManager& wifi_;
  DeviceConfig& config_;

  AsyncWebServer server_{80};
  AsyncWebSocket ws_{"/ws"};
  uint32_t lastBroadcastMs_ = 0;
};
