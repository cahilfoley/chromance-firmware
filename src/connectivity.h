#pragma once

/// WiFi and over-the-air updates. Nothing here waits for a connection, so the wall works without one.
class Connectivity {
 public:
  void begin(const char* ssid, const char* password);

  /// Call regularly. Reconnects when needed and serves OTA updates.
  void loop();

  bool connected() const;

  /// Turn the radio off before deep sleep.
  void shutDown();

 private:
  void beginOta();

  bool wasConnected_ = false;
  bool otaStarted_ = false;
  unsigned long lastAttempt_ = 0;
};
