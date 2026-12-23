#include "storage_nvs.h"

#include <Preferences.h>

namespace {
constexpr const char* NVS_NAMESPACE = "razercool";
constexpr const char* KEY_CONFIG_BLOB = "cfg_v1";
constexpr const char* KEY_WIFI_BLOB = "wifi_v1";
}  // namespace

bool StorageNvs::load(DeviceConfig& outConfig) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) {
    return false;
  }

  DeviceConfig loaded;
  const size_t readBytes = prefs.getBytes(KEY_CONFIG_BLOB, &loaded, sizeof(DeviceConfig));
  prefs.end();

  if (readBytes != sizeof(DeviceConfig) || loaded.schemaVersion != SCHEMA_VERSION ||
      loaded.curveCount < MIN_CURVE_POINTS || loaded.curveCount > MAX_CURVE_POINTS) {
    outConfig = DeviceConfig{};
    return false;
  }

  outConfig = loaded;
  return true;
}

bool StorageNvs::save(const DeviceConfig& config) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    return false;
  }
  const size_t written = prefs.putBytes(KEY_CONFIG_BLOB, &config, sizeof(DeviceConfig));
  prefs.end();
  return written == sizeof(DeviceConfig);
}

bool StorageNvs::loadWifi(WifiConfig& outWifi) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) {
    outWifi = WifiConfig{};
    return false;
  }

  WifiConfig loaded;
  const size_t readBytes = prefs.getBytes(KEY_WIFI_BLOB, &loaded, sizeof(WifiConfig));
  prefs.end();

  if (readBytes != sizeof(WifiConfig) || loaded.schemaVersion != SCHEMA_VERSION) {
    outWifi = WifiConfig{};
    return false;
  }

  loaded.ssid[sizeof(loaded.ssid) - 1] = '\0';
  loaded.password[sizeof(loaded.password) - 1] = '\0';
  loaded.ip[sizeof(loaded.ip) - 1] = '\0';
  loaded.gateway[sizeof(loaded.gateway) - 1] = '\0';
  loaded.subnet[sizeof(loaded.subnet) - 1] = '\0';
  loaded.dns[sizeof(loaded.dns) - 1] = '\0';

  outWifi = loaded;
  return strlen(loaded.ssid) > 0;
}

bool StorageNvs::saveWifi(const WifiConfig& wifi) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    return false;
  }
  const size_t written = prefs.putBytes(KEY_WIFI_BLOB, &wifi, sizeof(WifiConfig));
  prefs.end();
  return written == sizeof(WifiConfig);
}
