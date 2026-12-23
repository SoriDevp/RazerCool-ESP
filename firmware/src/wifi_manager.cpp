#include "wifi_manager.h"

#include <ESPmDNS.h>
#include <WiFi.h>
#include "config.h"

void WifiManager::begin(const WifiConfig& initialConfig) {
  config_ = initialConfig;
  WiFi.setHostname(MDNS_HOSTNAME);
  // No AP fallback: USB Serial is always available for provisioning and recovery.
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  if (hasCredentials()) {
    connectSta();
  }
  lastRetryMs_ = millis();
}

void WifiManager::applyConfig(const WifiConfig& cfg) {
  config_ = cfg;
  mdnsStarted_ = false;
  WiFi.disconnect(true, false);
  WiFi.mode(WIFI_STA);

  if (hasCredentials()) {
    connectSta();
  }
  lastRetryMs_ = millis();
}

void WifiManager::connectSta() {
  if (config_.useStaticIp) {
    IPAddress ip, gw, mask, dns;
    if (ip.fromString(config_.ip) && gw.fromString(config_.gateway) &&
        mask.fromString(strlen(config_.subnet) > 0 ? config_.subnet : "255.255.255.0")) {
      if (strlen(config_.dns) > 0 && dns.fromString(config_.dns)) {
        WiFi.config(ip, gw, mask, dns);
      } else {
        WiFi.config(ip, gw, mask, gw);
      }
    }
  } else {
    // Reset any previous static IP so DHCP is used.
    WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE, INADDR_NONE);
  }

  WiFi.begin(config_.ssid, config_.password);
}

void WifiManager::update(uint32_t nowMs) {
  if (!hasCredentials()) {
    return;
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (!mdnsStarted_) {
      startMdns();
    }
    return;
  }

  if ((nowMs - lastRetryMs_) >= WIFI_RETRY_INTERVAL_MS) {
    lastRetryMs_ = nowMs;
    WiFi.reconnect();
  }
}

void WifiManager::startMdns() {
  if (mdnsStarted_) return;
  if (MDNS.begin(MDNS_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    mdnsStarted_ = true;
  }
}

bool WifiManager::isStaConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool WifiManager::hasCredentials() const {
  return strlen(config_.ssid) > 0;
}

int32_t WifiManager::getRssiDbm() const {
  return isStaConnected() ? WiFi.RSSI() : 0;
}

String WifiManager::getIp() const {
  return isStaConnected() ? WiFi.localIP().toString() : String("");
}
