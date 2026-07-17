#include "WebController.h"

#include <ESPmDNS.h>

#include "web_ui.h"

namespace {
constexpr char HOSTNAME[] = "led-controller";
constexpr char DEVICE_NAME[] = "Lumen 275";

bool isHexCharacter(char value) {
  return (value >= '0' && value <= '9') ||
         (value >= 'a' && value <= 'f') ||
         (value >= 'A' && value <= 'F');
}
}  // namespace

WebController::WebController(ControllerState& state, LedEngine& ledEngine)
    : state_(state), ledEngine_(ledEngine), server_(HTTP_PORT) {}

bool WebController::begin() {
  if (!preferences_.begin("ledctrl", false)) {
    Serial.println("Unable to open persistent settings.");
    return false;
  }

  loadState();
  startNetwork();
  configureRoutes();
  server_.begin();
  Serial.println("HTTP controller started.");
  return true;
}

void WebController::loop() {
  const unsigned long now = millis();
  dnsServer_.processNextRequest();
  server_.handleClient();
  maintainNetwork(now);
  processAutoCycle(now);

  if (settingsDirty_ && now - settingsChangedAt_ >= SAVE_DELAY_MS) {
    saveState();
  }
  if (restartAt_ != 0 && static_cast<long>(now - restartAt_) >= 0) {
    ESP.restart();
  }
}

void WebController::loadState() {
  if (preferences_.getUInt("version", 0) != SETTINGS_VERSION) {
    state_ = ControllerState{};
    saveState();
  } else {
    ControllerState loaded = state_;
    loaded.power = preferences_.getBool("power", loaded.power);
    loaded.effect = static_cast<Effect>(
        preferences_.getUChar("effect", static_cast<uint8_t>(loaded.effect)));
    loaded.palette = static_cast<Palette>(
        preferences_.getUChar("palette", static_cast<uint8_t>(loaded.palette)));
    loaded.primaryColor = preferences_.getUInt("primary", loaded.primaryColor);
    loaded.secondaryColor = preferences_.getUInt("secondary", loaded.secondaryColor);
    loaded.brightness = preferences_.getUChar("bright", loaded.brightness);
    loaded.speed = preferences_.getUChar("speed", loaded.speed);
    loaded.intensity = preferences_.getUChar("intensity", loaded.intensity);
    loaded.reverse = preferences_.getBool("reverse", loaded.reverse);
    loaded.mirror = preferences_.getBool("mirror", loaded.mirror);
    loaded.segmentStart = preferences_.getUShort("segStart", loaded.segmentStart);
    loaded.segmentEnd = preferences_.getUShort("segEnd", loaded.segmentEnd);
    loaded.autoCycleSeconds = preferences_.getUShort("autoCycle", loaded.autoCycleSeconds);
    loaded.currentLimitMa = preferences_.getUShort("currentMa", loaded.currentLimitMa);
    state_ = sanitizeState(loaded);
  }

  stationSsid_ = preferences_.getString("ssid", "");
  stationPassword_ = preferences_.getString("wifiPass", "");
}

void WebController::saveState() {
  preferences_.putUInt("version", SETTINGS_VERSION);
  preferences_.putBool("power", state_.power);
  preferences_.putUChar("effect", static_cast<uint8_t>(state_.effect));
  preferences_.putUChar("palette", static_cast<uint8_t>(state_.palette));
  preferences_.putUInt("primary", state_.primaryColor);
  preferences_.putUInt("secondary", state_.secondaryColor);
  preferences_.putUChar("bright", state_.brightness);
  preferences_.putUChar("speed", state_.speed);
  preferences_.putUChar("intensity", state_.intensity);
  preferences_.putBool("reverse", state_.reverse);
  preferences_.putBool("mirror", state_.mirror);
  preferences_.putUShort("segStart", state_.segmentStart);
  preferences_.putUShort("segEnd", state_.segmentEnd);
  preferences_.putUShort("autoCycle", state_.autoCycleSeconds);
  preferences_.putUShort("currentMa", state_.currentLimitMa);
  settingsDirty_ = false;
}

void WebController::markStateChanged() {
  settingsDirty_ = true;
  settingsChangedAt_ = millis();
  lastAutoCycleAt_ = settingsChangedAt_;
  ledEngine_.forceRefresh();
}

void WebController::startNetwork() {
  const uint32_t chipSuffix = static_cast<uint32_t>(ESP.getEfuseMac()) & 0xFFFFFF;
  char suffix[7];
  snprintf(suffix, sizeof(suffix), "%06lX",
           static_cast<unsigned long>(chipSuffix));
  apSsid_ = String("LED-Controller-") + suffix;
  apPassword_ = String("led-") + suffix;

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.softAP(apSsid_.c_str(), apPassword_.c_str());
  dnsServer_.start(53, "*", WiFi.softAPIP());

  Serial.printf("Setup hotspot: %s\n", apSsid_.c_str());
  Serial.printf("Setup password: %s\n", apPassword_.c_str());
  Serial.printf("Setup page: http://%s\n", WiFi.softAPIP().toString().c_str());

  if (!stationSsid_.isEmpty()) {
    WiFi.begin(stationSsid_.c_str(), stationPassword_.c_str());
    lastReconnectAt_ = millis();
  }
}

void WebController::maintainNetwork(unsigned long now) {
  if (WiFi.status() == WL_CONNECTED) {
    if (!mdnsStarted_ && MDNS.begin(HOSTNAME)) {
      MDNS.addService("http", "tcp", HTTP_PORT);
      mdnsStarted_ = true;
      Serial.printf("Wi-Fi connected: http://%s.local\n", HOSTNAME);
      Serial.printf("Wi-Fi address: http://%s\n",
                    WiFi.localIP().toString().c_str());
    }
    return;
  }

  if (mdnsStarted_) {
    MDNS.end();
    mdnsStarted_ = false;
  }
  if (!stationSsid_.isEmpty() && now - lastReconnectAt_ >= RECONNECT_INTERVAL_MS) {
    WiFi.begin(stationSsid_.c_str(), stationPassword_.c_str());
    lastReconnectAt_ = now;
  }
}

void WebController::configureRoutes() {
  server_.on("/", HTTP_GET, [this]() { handleRoot(); });
  server_.on("/api/state", HTTP_GET, [this]() { handleGetState(); });
  server_.on("/api/state", HTTP_POST, [this]() { handleSetState(); });
  server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
  server_.on("/api/networks", HTTP_GET, [this]() { handleNetworks(); });
  server_.on("/api/network", HTTP_POST,
             [this]() { handleNetworkSettings(); });
  server_.on("/api/system", HTTP_POST, [this]() { handleSystemAction(); });
  server_.onNotFound([this]() { handleNotFound(); });
}

void WebController::handleRoot() {
  server_.sendHeader("Cache-Control", "no-store");
  server_.sendHeader("X-Content-Type-Options", "nosniff");
  server_.sendHeader("X-Frame-Options", "DENY");
  server_.sendHeader(
      "Content-Security-Policy",
      "default-src 'self'; style-src 'self' 'unsafe-inline'; script-src 'self' "
      "'unsafe-inline'; connect-src 'self'; img-src 'self' data:; "
      "frame-ancestors 'none'");
  server_.send_P(200, "text/html; charset=utf-8", WEB_UI);
}

void WebController::handleGetState() {
  sendJson(200, stateJson());
}

void WebController::handleSetState() {
  if (!allowMutation()) {
    return;
  }

  ControllerState candidate = state_;
  String error;
  uint32_t number = 0;
  bool boolean = false;

  if (server_.hasArg("power")) {
    if (!readBooleanArg("power", boolean, error)) {
      sendError(400, error);
      return;
    }
    candidate.power = boolean;
  }
  if (server_.hasArg("effect")) {
    Effect effect;
    if (!parseEffect(server_.arg("effect"), effect)) {
      sendError(400, "Unknown effect.");
      return;
    }
    candidate.effect = effect;
  }
  if (server_.hasArg("palette")) {
    Palette palette;
    if (!parsePalette(server_.arg("palette"), palette)) {
      sendError(400, "Unknown palette.");
      return;
    }
    candidate.palette = palette;
  }
  if (server_.hasArg("primaryColor")) {
    if (!readColorArg("primaryColor", candidate.primaryColor, error)) {
      sendError(400, error);
      return;
    }
  }
  if (server_.hasArg("secondaryColor")) {
    if (!readColorArg("secondaryColor", candidate.secondaryColor, error)) {
      sendError(400, error);
      return;
    }
  }

#define READ_NUMBER(ARGUMENT, MINIMUM, MAXIMUM, TARGET)                 \
  if (server_.hasArg(ARGUMENT)) {                                      \
    if (!readUnsignedArg(ARGUMENT, MINIMUM, MAXIMUM, number, error)) { \
      sendError(400, error);                                           \
      return;                                                          \
    }                                                                  \
    TARGET = number;                                                   \
  }

  READ_NUMBER("brightness", 0, 255, candidate.brightness)
  READ_NUMBER("speed", 1, 100, candidate.speed)
  READ_NUMBER("intensity", 1, 100, candidate.intensity)
  READ_NUMBER("autoCycleSeconds", 0, 3600, candidate.autoCycleSeconds)
  READ_NUMBER("currentLimitMa", MIN_CURRENT_LIMIT_MA,
              MAX_CURRENT_LIMIT_MA, candidate.currentLimitMa)

  if (server_.hasArg("segmentStart")) {
    if (!readUnsignedArg("segmentStart", 1, LED_COUNT, number, error)) {
      sendError(400, error);
      return;
    }
    candidate.segmentStart = number - 1;
  }
  if (server_.hasArg("segmentEnd")) {
    if (!readUnsignedArg("segmentEnd", 1, LED_COUNT, number, error)) {
      sendError(400, error);
      return;
    }
    candidate.segmentEnd = number - 1;
  }
  if (candidate.segmentStart > candidate.segmentEnd) {
    sendError(400, "First pixel must not exceed last pixel.");
    return;
  }
  if (server_.hasArg("reverse")) {
    if (!readBooleanArg("reverse", boolean, error)) {
      sendError(400, error);
      return;
    }
    candidate.reverse = boolean;
  }
  if (server_.hasArg("mirror")) {
    if (!readBooleanArg("mirror", boolean, error)) {
      sendError(400, error);
      return;
    }
    candidate.mirror = boolean;
  }

#undef READ_NUMBER

  state_ = sanitizeState(candidate);
  markStateChanged();
  sendJson(200, stateJson());
}

void WebController::handleStatus() {
  sendJson(200, statusJson());
}

void WebController::handleNetworks() {
  const int scanResult = WiFi.scanComplete();
  if (scanResult == WIFI_SCAN_FAILED) {
    WiFi.scanNetworks(true, true);
    sendJson(202, "{\"scanning\":true}");
    return;
  }
  if (scanResult == WIFI_SCAN_RUNNING) {
    sendJson(202, "{\"scanning\":true}");
    return;
  }

  String json;
  json.reserve(128 + scanResult * 80);
  json = "{\"scanning\":false,\"networks\":[";
  const int resultCount = min(scanResult, 20);
  for (int index = 0; index < resultCount; ++index) {
    if (index > 0) {
      json += ',';
    }
    json += "{\"ssid\":\"";
    json += jsonEscape(WiFi.SSID(index));
    json += "\",\"rssi\":";
    json += WiFi.RSSI(index);
    json += ",\"secure\":";
    json += WiFi.encryptionType(index) == WIFI_AUTH_OPEN ? "false" : "true";
    json += '}';
  }
  json += "]}";
  WiFi.scanDelete();
  sendJson(200, json);
}

void WebController::handleNetworkSettings() {
  if (!allowMutation(1000)) {
    return;
  }
  if (!server_.hasArg("ssid")) {
    sendError(400, "Network name is required.");
    return;
  }

  String ssid = server_.arg("ssid");
  const String password = server_.arg("password");
  ssid.trim();
  if (ssid.isEmpty() || ssid.length() > 32) {
    sendError(400, "Network name must contain 1 to 32 characters.");
    return;
  }
  if (!password.isEmpty() && (password.length() < 8 || password.length() > 63)) {
    sendError(400, "Wi-Fi password must contain 8 to 63 characters.");
    return;
  }

  preferences_.putString("ssid", ssid);
  preferences_.putString("wifiPass", password);
  stationSsid_ = ssid;
  stationPassword_ = password;
  sendJson(202, "{\"restarting\":true}");
  scheduleRestart();
}

void WebController::handleSystemAction() {
  if (!allowMutation(1000)) {
    return;
  }
  if (!server_.hasArg("action")) {
    sendError(400, "System action is required.");
    return;
  }

  const String action = server_.arg("action");
  if (action == "restart") {
    sendJson(202, "{\"restarting\":true}");
    scheduleRestart();
    return;
  }
  if (action == "forget-network") {
    preferences_.remove("ssid");
    preferences_.remove("wifiPass");
    sendJson(202, "{\"restarting\":true}");
    scheduleRestart();
    return;
  }
  if (action == "factory-reset") {
    preferences_.clear();
    sendJson(202, "{\"restarting\":true}");
    scheduleRestart();
    return;
  }

  sendError(400, "Unknown system action.");
}

void WebController::handleNotFound() {
  if (server_.uri().startsWith("/api/")) {
    sendError(404, "API route not found.");
    return;
  }
  server_.sendHeader("Location", String("http://") + WiFi.softAPIP().toString(), true);
  server_.send(302, "text/plain", "");
}

void WebController::processAutoCycle(unsigned long now) {
  if (!state_.power || state_.autoCycleSeconds == 0) {
    lastAutoCycleAt_ = now;
    return;
  }
  const unsigned long interval = state_.autoCycleSeconds * 1000UL;
  if (now - lastAutoCycleAt_ < interval) {
    return;
  }

  ControllerState next = state_;
  uint8_t effectIndex = static_cast<uint8_t>(next.effect) + 1;
  if (effectIndex >= EFFECT_COUNT) {
    effectIndex = static_cast<uint8_t>(Effect::Solid);
  }
  next.effect = static_cast<Effect>(effectIndex);
  state_ = next;
  markStateChanged();
}

bool WebController::allowMutation(unsigned long minimumIntervalMs) {
  const unsigned long now = millis();
  if (lastMutationAt_ != 0 && now - lastMutationAt_ < minimumIntervalMs) {
    sendError(429, "Please wait before sending another update.");
    return false;
  }
  lastMutationAt_ = now;
  return true;
}

bool WebController::readUnsignedArg(const char* name,
                                    uint32_t minimum,
                                    uint32_t maximum,
                                    uint32_t& result,
                                    String& error) const {
  const String value = server_.arg(name);
  if (value.isEmpty()) {
    error = String(name) + " is required.";
    return false;
  }
  for (size_t index = 0; index < value.length(); ++index) {
    if (!isDigit(value[index])) {
      error = String(name) + " must be a whole number.";
      return false;
    }
  }
  const unsigned long parsed = strtoul(value.c_str(), nullptr, 10);
  if (parsed < minimum || parsed > maximum) {
    error = String(name) + " is outside its allowed range.";
    return false;
  }
  result = parsed;
  return true;
}

bool WebController::readBooleanArg(const char* name,
                                   bool& result,
                                   String& error) const {
  const String value = server_.arg(name);
  if (value == "1" || value.equalsIgnoreCase("true") ||
      value.equalsIgnoreCase("on")) {
    result = true;
    return true;
  }
  if (value == "0" || value.equalsIgnoreCase("false") ||
      value.equalsIgnoreCase("off")) {
    result = false;
    return true;
  }
  error = String(name) + " must be true or false.";
  return false;
}

bool WebController::readColorArg(const char* name,
                                 uint32_t& result,
                                 String& error) const {
  const String value = server_.arg(name);
  if (value.length() != 7 || value[0] != '#') {
    error = String(name) + " must use #RRGGBB format.";
    return false;
  }
  for (size_t index = 1; index < value.length(); ++index) {
    if (!isHexCharacter(value[index])) {
      error = String(name) + " must use #RRGGBB format.";
      return false;
    }
  }
  result = strtoul(value.substring(1).c_str(), nullptr, 16);
  return true;
}

String WebController::stateJson() const {
  String json;
  json.reserve(420);
  json = "{\"power\":";
  json += state_.power ? "true" : "false";
  json += ",\"effect\":\"";
  json += effectName(state_.effect);
  json += "\",\"palette\":\"";
  json += paletteName(state_.palette);
  json += "\",\"primaryColor\":\"";
  json += colorHex(state_.primaryColor);
  json += "\",\"secondaryColor\":\"";
  json += colorHex(state_.secondaryColor);
  json += "\",\"brightness\":";
  json += state_.brightness;
  json += ",\"speed\":";
  json += state_.speed;
  json += ",\"intensity\":";
  json += state_.intensity;
  json += ",\"reverse\":";
  json += state_.reverse ? "true" : "false";
  json += ",\"mirror\":";
  json += state_.mirror ? "true" : "false";
  json += ",\"segmentStart\":";
  json += state_.segmentStart + 1;
  json += ",\"segmentEnd\":";
  json += state_.segmentEnd + 1;
  json += ",\"autoCycleSeconds\":";
  json += state_.autoCycleSeconds;
  json += ",\"currentLimitMa\":";
  json += state_.currentLimitMa;
  json += '}';
  return json;
}

String WebController::statusJson() const {
  const bool connected = WiFi.status() == WL_CONNECTED;
  String json;
  json.reserve(480);
  json = "{\"deviceName\":\"";
  json += DEVICE_NAME;
  json += "\",\"ledCount\":";
  json += LED_COUNT;
  json += ",\"uptimeSeconds\":";
  json += millis() / 1000UL;
  json += ",\"freeHeap\":";
  json += ESP.getFreeHeap();
  json += ",\"stationConnected\":";
  json += connected ? "true" : "false";
  json += ",\"stationSsid\":\"";
  json += connected ? jsonEscape(WiFi.SSID()) : "";
  json += "\",\"stationIp\":\"";
  json += connected ? WiFi.localIP().toString() : "";
  json += "\",\"rssi\":";
  json += connected ? WiFi.RSSI() : 0;
  json += ",\"apSsid\":\"";
  json += jsonEscape(apSsid_);
  json += "\",\"apIp\":\"";
  json += WiFi.softAPIP().toString();
  json += "\",\"effectiveBrightness\":";
  json += ledEngine_.effectiveBrightness();
  json += ",\"estimatedCurrentMa\":";
  json += ledEngine_.estimatedCurrentMa();
  json += '}';
  return json;
}

String WebController::jsonEscape(const String& value) const {
  String escaped;
  escaped.reserve(value.length() + 8);
  for (size_t index = 0; index < value.length(); ++index) {
    const char character = value[index];
    if (character == '"' || character == '\\') {
      escaped += '\\';
      escaped += character;
    } else if (static_cast<uint8_t>(character) >= 0x20) {
      escaped += character;
    }
  }
  return escaped;
}

String WebController::colorHex(uint32_t color) const {
  char result[8];
  snprintf(result, sizeof(result), "#%06lX", color & 0xFFFFFFUL);
  return String(result);
}

void WebController::sendJson(int statusCode, const String& json) {
  server_.sendHeader("Cache-Control", "no-store");
  server_.sendHeader("X-Content-Type-Options", "nosniff");
  server_.send(statusCode, "application/json; charset=utf-8", json);
}

void WebController::sendError(int statusCode, const String& message) {
  sendJson(statusCode,
           String("{\"error\":\"") + jsonEscape(message) + "\"}");
}

void WebController::scheduleRestart() {
  restartAt_ = millis() + 1200;
}