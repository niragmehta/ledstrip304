#pragma once

#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "ControllerState.h"
#include "LedEngine.h"

class WebController {
 public:
  WebController(ControllerState& state, LedEngine& ledEngine);

  bool begin();
  void loop();

 private:
  static constexpr uint16_t HTTP_PORT = 80;
  static constexpr uint32_t SETTINGS_VERSION = 1;
  static constexpr unsigned long SAVE_DELAY_MS = 750;
  static constexpr unsigned long RECONNECT_INTERVAL_MS = 30000;

  ControllerState& state_;
  LedEngine& ledEngine_;
  WebServer server_;
  DNSServer dnsServer_;
  Preferences preferences_;
  String stationSsid_;
  String stationPassword_;
  String apSsid_;
  String apPassword_;
  bool settingsDirty_ = false;
  bool mdnsStarted_ = false;
  unsigned long settingsChangedAt_ = 0;
  unsigned long lastMutationAt_ = 0;
  unsigned long lastReconnectAt_ = 0;
  unsigned long lastAutoCycleAt_ = 0;
  unsigned long restartAt_ = 0;

  void loadState();
  void saveState();
  void markStateChanged();
  void startNetwork();
  void maintainNetwork(unsigned long now);
  void configureRoutes();
  void handleRoot();
  void handleGetState();
  void handleSetState();
  void handleStatus();
  void handleNetworks();
  void handleNetworkSettings();
  void handleSystemAction();
  void handleNotFound();
  void processAutoCycle(unsigned long now);

  bool allowMutation(unsigned long minimumIntervalMs = 75);
  bool readUnsignedArg(const char* name,
                       uint32_t minimum,
                       uint32_t maximum,
                       uint32_t& result,
                       String& error) const;
  bool readBooleanArg(const char* name, bool& result, String& error) const;
  bool readColorArg(const char* name, uint32_t& result, String& error) const;
  String stateJson() const;
  String statusJson() const;
  String jsonEscape(const String& value) const;
  String colorHex(uint32_t color) const;
  void sendJson(int statusCode, const String& json);
  void sendError(int statusCode, const String& message);
  void scheduleRestart();
};