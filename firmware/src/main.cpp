#include <Arduino.h>

#include "config.h"
#include "fan_controller.h"
#include "protocol.h"
#include "serial_bridge.h"
#include "storage_nvs.h"
#include "web_server.h"
#include "wifi_manager.h"

namespace {
DeviceConfig g_config;
StorageNvs g_storage;
FanController g_fan;
WifiManager g_wifi;
RazerCoolWebServer g_webServer(g_fan, g_storage, g_wifi, g_config);
SerialBridge g_serialBridge(g_fan, g_storage, g_wifi, g_config);
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.printf("[%s] v%s booting...\n", DEVICE_NAME, FW_VERSION);

  DeviceConfig loadedCfg;
  const bool loaded = g_storage.load(loadedCfg);
  if (loaded) {
    g_config = loadedCfg;
  }
  Serial.printf("[NVS] Config %s\n", loaded ? "loaded" : "defaulted");

  WifiConfig wifiCfg;
  const bool wifiLoaded = g_storage.loadWifi(wifiCfg);
  Serial.printf("[NVS] WiFi %s\n", wifiLoaded ? "loaded" : "empty");

  g_fan.begin(g_config);
  g_wifi.begin(wifiCfg);
  Serial.printf("[WiFi] configured=%s connected=%s ip=%s\n",
                g_wifi.hasCredentials() ? "yes" : "no",
                g_wifi.isStaConnected() ? "yes" : "no",
                g_wifi.getIp().c_str());

  g_webServer.begin();
  Serial.printf("[HTTP] Server started (mDNS: http://%s.local)\n", MDNS_HOSTNAME);
}

void loop() {
  const uint32_t nowMs = millis();
  g_fan.update(nowMs);
  g_wifi.update(nowMs);
  g_webServer.update(nowMs);
  g_serialBridge.update(nowMs);
}
