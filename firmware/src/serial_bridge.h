#pragma once

#include <Arduino.h>
#include "fan_controller.h"
#include "storage_nvs.h"
#include "wifi_manager.h"

class SerialBridge {
 public:
  SerialBridge(FanController& fan,
               StorageNvs& storage,
               WifiManager& wifi,
               DeviceConfig& config);

  void update(uint32_t nowMs);

 private:
  void handleLine(const String& line, uint32_t nowMs);
  void sendStatus(uint32_t nowMs);
  void sendConfig();
  void sendWifiScan();
  void sendWifiStatus();
  void handleWifiSave(const String& line);
  void sendError(const char* detail);

  FanController& fan_;
  StorageNvs& storage_;
  WifiManager& wifi_;
  DeviceConfig& config_;
  String rxBuffer_;
};

