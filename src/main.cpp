#include "AnimationEngine.h"
#include "ButtonController.h"
#include "Config.h"
#include "Max7219Driver.h"
#include "PowerManager.h"
#include "StorageManager.h"
#include "SystemDiagnostics.h"
#include "WebServerManager.h"
#include "WiFiManager.h"
#include <Arduino.h>

// System Components
static DeviceConfig config;
static Max7219Driver display(PIN_MAX7219_DIN, PIN_MAX7219_CLK, PIN_MAX7219_CS);
static AnimationEngine engine(display);
static PowerManager power;
static StorageManager storage;
static WiFiManager wifiMgr;
static ButtonController button(PIN_BUTTON);
static WebServerManager webServer(engine, power, storage, wifiMgr, config);

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=================================");
  Serial.println("  PROJECT MIKO - Firmware v" MIKO_FW_VERSION);
  Serial.println("  Smart Animated LED Keychain");
  Serial.println("=================================");

  // Initialize Display Driver & Animation Engine
  display.begin();
  display.setBrightness(MIKO_DEFAULT_BRIGHTNESS);
  display.setOrientation(MIKO_DEFAULT_ROTATION, false, false);

  // Show initial boot splash pattern (smile)
  uint8_t bootSplash[8] = {0x3C, 0x42, 0xA5, 0x81, 0x81, 0x99, 0x42, 0x3C};
  display.writeBuffer(bootSplash);

  // Initialize Persistent Storage
  storage.begin();
  storage.loadConfig(config);

  // Apply loaded configuration to hardware
  display.setBrightness(config.brightness);
  display.setOrientation(config.rotation, config.flipHorizontal,
                         config.flipVertical);
  engine.setSpeedMultiplier(config.speedMultiplier);
  power.setAutoSleepTimeout(config.autoSleepSec);

  // Initialize inactivity power timer
  power.begin();

  // Initialize Physical Button with Interactions
  button.begin();

  // 1. Single Click: Next Animation (or restart sand timer if in Timer mode)
  button.onSingleClick([]() {
    power.recordUserActivity();

    if (engine.getMode() == MODE_OFF) {
      // Wake up display
      engine.setMode(MODE_LIBRARY);
    } else if (engine.getMode() == MODE_TIMER) {
      // Flip / restart sand hourglass timer (12 grains x 2s = 24s)
      engine.startTimer(24);
      Serial.println("[Button] Sand Timer restarted (24s)");
    } else {
      engine.nextAnimation();
      Serial.printf("[Button] Next Animation -> %s\n",
                    engine.getActiveAnimationName());
    }
  });

  // 2. Double Click: Cycle Display Modes
  button.onDoubleClick([]() {
    power.recordUserActivity();

    DisplayMode cur = engine.getMode();
    DisplayMode nextMode = MODE_LIBRARY;

    if (cur == MODE_LIBRARY)
      nextMode = MODE_RANDOM;
    else if (cur == MODE_RANDOM)
      nextMode = MODE_TEXT;
    else if (cur == MODE_TEXT)
      nextMode = MODE_OFF;
    else if (cur == MODE_OFF)
      nextMode = MODE_LIBRARY;
    else
      nextMode = MODE_LIBRARY;

    engine.setMode(nextMode);
    Serial.printf("[Button] Mode Changed -> %d (%s)\n", (int)nextMode,
                  engine.getActiveAnimationName());
  });

  // 3. Triple Click: Sand Time Clock (Hourglass) Timer Mode (1 grain / 2s)
  button.onTripleClick([]() {
    power.recordUserActivity();
    engine.startTimer(24);
    Serial.println("[Button] Triple Click -> Sand Timer Mode (24s, 1 grain/2s)");
  });

  // 4. Long Press (>1.8s): Toggle Wi-Fi Portal & Display Animated Wi-Fi Symbol
  button.onLongPress([]() {
    power.recordUserActivity();
    Serial.println("[Button] Long Press detected! Toggling Wi-Fi AP...");
    wifiMgr.toggleAp();

    if (wifiMgr.isApActive()) {
      engine.playBuiltinById("wifi_portal");
      Serial.printf("[WiFi AP] Portal open -> SSID: %s (http://%s | %s)\n",
                    wifiMgr.getApSsid().c_str(), MIKO_WEB_DOMAIN,
                    wifiMgr.getIpAddress().c_str());
    } else {
      // Brief AP-off X indicator before returning to Library playback
      uint8_t offIcon[8] = {0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81};
      display.writeBuffer(offIcon);
      delay(250);
      engine.setMode(MODE_LIBRARY);
    }
  });

  // Initialize Wireless Connectivity (AP / Station)
  wifiMgr.begin(config);

  // Initialize Web Server & WebSocket MIKO Studio
  webServer.begin();

  // Start Animation Engine
  engine.begin();
  if (wifiMgr.isUsingHotspot()) {
    engine.playBuiltinById("wifi_portal");
    Serial.printf("[WiFi AP] Using Hotspot -> Matrix screen updated (http://%s)\n",
                  MIKO_WEB_DOMAIN);
  } else {
    engine.setMode((DisplayMode)config.defaultMode);
  }

  Serial.println("[System] Boot complete! MIKO is ready.");
}

void loop() {
  static bool lastUsingHotspot = wifiMgr.isUsingHotspot();

  webServer.lock();

  // 1. Non-blocking button polling & event dispatch
  button.update();

  // 2. Non-blocking display animation frame refresh
  engine.update();

  // 3. Check automatic sleep timeout
  if (power.isSleepTimeoutReached() && engine.getMode() != MODE_OFF) {
    Serial.println("[Power] Inactivity timeout reached. Entering sleep mode.");
    engine.setMode(MODE_OFF);
  }

  webServer.unlock();

  // 4. Wi-Fi connection monitor, DNS portal, and auto-reconnect
  wifiMgr.update();

  // 5. Update Hotspot screen on the matrix when entering/leaving Hotspot mode
  bool usingHotspot = wifiMgr.isUsingHotspot();
  if (usingHotspot != lastUsingHotspot) {
    lastUsingHotspot = usingHotspot;
    webServer.lock();
    if (usingHotspot) {
      engine.playBuiltinById("wifi_portal");
      Serial.printf("[WiFi AP] Hotspot active -> Matrix screen updated (http://%s)\n",
                    MIKO_WEB_DOMAIN);
    } else if (strcmp(engine.getActiveAnimationId(), "wifi_portal") == 0) {
      engine.setMode((DisplayMode)config.defaultMode);
    }
    webServer.unlock();
  }

  // 6. WebSocket cleanup, periodic status push, and deferred restart
  webServer.update();
}
