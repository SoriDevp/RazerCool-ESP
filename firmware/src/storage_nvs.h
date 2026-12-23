#pragma once

#include "protocol.h"

class StorageNvs {
 public:
  bool load(DeviceConfig& outConfig);
  bool save(const DeviceConfig& config);

  bool loadWifi(WifiConfig& outWifi);
  bool saveWifi(const WifiConfig& wifi);
};
