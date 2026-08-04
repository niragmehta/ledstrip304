#pragma once

#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "ControllerState.h"
#include "LedEngine.h"
#include "MatterBridge.h"

class WebController {
 public:
  WebController(ControllerState& state, LedEngine& ledEngine);

  bool begin();
  void loop();

 private:
  // Matter and the setup hotspot are mutually exclusive for the lifetime of a
  // boot. esp-matter and Arduino's softAP both try to create the AP netif, and
  // esp-matter tears the softAP down whenever the station reconnects, so the
  // two cannot run together. Enabling Matter is opt-in precisely because it
  // costs the always-recoverable hotspot.
  enum class MatterBoot : uint8_t {
    Disabled,       // Matter off; normal AP+STA behaviour.
    WaitingForSta,  // STA-only, waiting to connect before starting Matter.
    Active,         // Matter running; the hotspot must stay down.
    FellBack,       // Wi-Fi or Matter failed; hotspot raised, Matter not started.
  };

  static constexpr uint16_t HTTP_PORT = 80;
  // Bumped to 2 when Effect::Off was removed: every persisted effect index
  // shifted down by one, so stored values must be discarded rather than
  // silently reinterpreted as the next effect along.
  static constexpr uint32_t SETTINGS_VERSION = 2;
  static constexpr unsigned long SAVE_DELAY_MS = 750;
  static constexpr unsigned long RECONNECT_INTERVAL_MS = 30000;
  // How long to wait for Wi-Fi in Matter mode before giving up and raising the
  // hotspot, so a device with stale credentials is never stranded.
  static constexpr unsigned long MATTER_STA_TIMEOUT_MS = 20000;
  // Coalesces web-UI slider drags before pushing them to Matter.
  static constexpr unsigned long PUBLISH_INTERVAL_MS = 200;

  ControllerState& state_;
  LedEngine& ledEngine_;
  MatterBridge matter_;
  WebServer server_;
  DNSServer dnsServer_;
  Preferences preferences_;
  String stationSsid_;
  String stationPassword_;
  String apSsid_;
  String apPassword_;
  bool settingsDirty_ = false;
  bool mdnsStarted_ = false;
  bool dnsStarted_ = false;
  bool matterEnabled_ = false;
  bool pendingDecommission_ = false;
  MatterBoot matterBoot_ = MatterBoot::Disabled;
  unsigned long settingsChangedAt_ = 0;
  unsigned long lastMutationAt_ = 0;
  unsigned long lastReconnectAt_ = 0;
  unsigned long lastAutoCycleAt_ = 0;
  unsigned long lastPublishAt_ = 0;
  unsigned long staWaitStartedAt_ = 0;
  unsigned long restartAt_ = 0;

  void loadState();
  void saveState();
  void markStateChanged();
  void startNetwork();
  void startAccessPoint();
  void startMatter();
  void maintainNetwork(unsigned long now);
  void applyMatterIntent();
  void publishMatter(unsigned long now);
  // The single predicate deciding whether Matter owns the radio and mDNS.
  bool matterOwnsNetwork() const;
  void configureRoutes();
  void handleRoot();
  void handleGetState();
  void handleSetState();
  void handleStatus();
  void handleNetworks();
  void handleNetworkSettings();
  void handleMatterSettings();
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