#pragma once

#include <Arduino.h>
#include "protocol.h"

class WifiManager {
 public:
  void begin(const WifiConfig& initialConfig);
  void update(uint32_t nowMs);

  void applyConfig(const WifiConfig& cfg);
  const WifiConfig& getConfig() const { return config_; }

  bool isStaConnected() const;
  bool hasCredentials() const;
  int32_t getRssiDbm() const;
  String getIp() const;

 private:
  void connectSta();
  void startMdns();

  WifiConfig config_;
  bool mdnsStarted_ = false;
  uint32_t lastRetryMs_ = 0;
};
