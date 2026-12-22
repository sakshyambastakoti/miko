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
#include <Update.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

// System Components
static DeviceConfig config;
static Max7219Driver display(PIN_MAX7219_DIN, PIN_MAX7219_CLK, PIN_MAX7219_CS);
static AnimationEngine engine(display);
static PowerManager power;
static StorageManager storage;
static WiFiManager wifiMgr;
static ButtonController button(PIN_BUTTON);
static WebServerManager webServer(engine, power, storage, wifiMgr, config);

static bool holdOverlayActive = false;
static bool pendingConnectSavedWifi = false;

static DisplayMode getNormalAnimationMode() {
  return (config.defaultMode == MODE_OFF) ? MODE_LIBRARY
                                          : (DisplayMode)config.defaultMode;
}

static void startPredefinedAnimation() {
  DisplayMode m = getNormalAnimationMode();
  if (m == MODE_LIBRARY) {
    if (!engine.playBuiltinById(config.defaultAnimId)) {
      engine.playBuiltin(getFirstActiveBuiltinIndex());
    }
  } else {
    engine.setMode(m);
  }
}

static void enterDeepSleep() {
  Serial.println("[Power] Entering Deep Sleep (press button to wake)...");

  // Brief shrink animation cue so user sees MIKO power down cleanly
  if (display.isPowered()) {
    uint8_t shrink1[8] = {0x00, 0x00, 0x3C, 0x24, 0x24, 0x3C, 0x00, 0x00};
    uint8_t shrink2[8] = {0x00, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x00};
    display.writeBuffer(shrink1);
    delay(80);
    display.writeBuffer(shrink2);
    delay(80);
    display.clear();
    display.setPower(false);
  }

  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  // If button is currently held down, wait briefly for release so we don't wake instantly
  unsigned long waitStart = millis();
  while (digitalRead(PIN_BUTTON) == LOW && (millis() - waitStart < 1500)) {
    delay(15);
  }

  // Configure RTC pull-up so floating input in a bag cannot cause false wakes
  rtc_gpio_init((gpio_num_t)PIN_BUTTON);
  rtc_gpio_set_direction((gpio_num_t)PIN_BUTTON, RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en((gpio_num_t)PIN_BUTTON);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_BUTTON);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_BUTTON, 0);

  Serial.flush();
  esp_deep_sleep_start();
}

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
  storage.loadHiddenAnimations();

  // Apply loaded configuration to hardware
  display.setBrightness(config.brightness);
  display.setOrientation(config.rotation, config.flipHorizontal,
                         config.flipVertical);
  engine.setSpeedMultiplier(config.speedMultiplier);
  power.setAutoSleepTimeout(config.autoSleepSec);

  // Initialize inactivity power timer
  power.begin();

  // Initialize Physical Button with Interactions (reclaim pad from RTC domain after Deep Sleep)
  rtc_gpio_deinit((gpio_num_t)PIN_BUTTON);
  button.begin();

  // 1. Single Click: Next Animation (or restart sand timer if in Timer mode)
  button.onSingleClick([]() {
    power.recordUserActivity();

    if (engine.getMode() == MODE_OFF) {
      // Wake up display to predefined animation
      startPredefinedAnimation();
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

  // Visual cue when crossing 2s hold threshold while still pressing (Saved Wi-Fi ready)
  button.onHoldStageChange([](uint8_t stage) {
    if (stage == 1) {
      holdOverlayActive = true;
      if (!display.isPowered()) {
        display.setPower(true);
      }
      uint8_t wifiCue[8] = {0x00, 0x3C, 0x42, 0x18, 0x24, 0x00, 0x18, 0x18};
      display.writeBuffer(wifiCue);
    } else {
      holdOverlayActive = false;
    }
  });

  // 4. Hold 2s (release 2s..4s): Open / Toggle Saved Wi-Fi
  button.onHold2s([]() {
    power.recordUserActivity();
    if (wifiMgr.isConnected() && !wifiMgr.isApActive()) {
      Serial.println("[Button] 2s Hold -> Disconnecting Saved Wi-Fi (80 MHz power save)...");
      wifiMgr.disconnectWifi();
      uint8_t offIcon[8] = {0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81};
      display.writeBuffer(offIcon);
      delay(220);
      startPredefinedAnimation();
    } else {
      Serial.println("[Button] 2s Hold -> Connecting to Saved Wi-Fi...");
      pendingConnectSavedWifi = true;
      engine.playBuiltinById("loading_radar");
    }
  });

  // 5. Hold 4s: Connect / Toggle Hotspot Mode (SoftAP)
  button.onHold4s([]() {
    power.recordUserActivity();
    Serial.println("[Button] 4s Hold -> Toggling Hotspot Mode...");
    wifiMgr.toggleAp();

    if (wifiMgr.isApActive()) {
      engine.setMode(MODE_HOTSPOT);
      Serial.printf("[WiFi AP] Hotspot open -> SSID: %s (http://%s | %s)\n",
                    wifiMgr.getApSsid().c_str(), MIKO_WEB_DOMAIN,
                    wifiMgr.getIpAddress().c_str());
    } else {
      uint8_t offIcon[8] = {0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81};
      display.writeBuffer(offIcon);
      delay(220);
      startPredefinedAnimation();
    }
  });

  // Initialize Wireless Connectivity (respects wifiAutoConnect setting)
  wifiMgr.begin(config);

  // Initialize Web Server & WebSocket MIKO Studio
  webServer.begin();

  // Start Animation Engine with predefined animation
  engine.begin();
  startPredefinedAnimation();

  Serial.printf("[System] Boot complete! CPU: %u MHz | Sleep: %us (%s) | Portal: http://%s\n",
                getCpuFrequencyMhz(), config.autoSleepSec,
                config.deepSleepEnabled ? "Deep" : "Off", MIKO_WEB_DOMAIN);
}

void loop() {
  static bool lastUsingHotspot = wifiMgr.isUsingHotspot();

  webServer.lock();

  // 1. Non-blocking button polling & event dispatch
  button.update();

  // 2. Non-blocking display animation frame refresh
  if (!holdOverlayActive) {
    engine.update();
  }

  // 3. Check automatic sleep timeout (skip while Sand Timer runs, OTA updates, or Web Studio is live)
  bool timerActive = (engine.getMode() == MODE_TIMER && !engine.isTimerFinished());
  if (power.isSleepTimeoutReached() && !timerActive && !Update.isRunning() &&
      !webServer.hasClients()) {
    if (config.deepSleepEnabled) {
      webServer.unlock();
      enterDeepSleep();
      return;
    } else if (engine.getMode() != MODE_OFF) {
      Serial.println("[Power] Inactivity timeout reached. Turning display off.");
      engine.setMode(MODE_OFF);
    }
  }

  webServer.unlock();

  if (webServer.consumeDeepSleepRequest()) {
    enterDeepSleep();
    return;
  }

  // 4. Deferred 2s-hold Saved Wi-Fi connect (outside mutex)
  if (pendingConnectSavedWifi) {
    pendingConnectSavedWifi = false;
    bool connected = wifiMgr.connectSavedWifi();
    webServer.lock();
    if (connected) {
      Serial.printf("[WiFi] Saved Wi-Fi connected (%s) -> Predefined animation\n",
                    wifiMgr.getIpAddress().c_str());
    } else {
      Serial.println("[WiFi] Saved Wi-Fi unavailable -> Offline 80 MHz mode");
    }
    startPredefinedAnimation();
    webServer.unlock();
  }

  // 5. Wi-Fi connection monitor, DNS portal, and auto-reconnect
  wifiMgr.update();

  // 6. Update Hotspot screen on the matrix when entering/leaving Hotspot mode
  bool usingHotspot = wifiMgr.isUsingHotspot();
  if (usingHotspot != lastUsingHotspot) {
    lastUsingHotspot = usingHotspot;
    webServer.lock();
    if (usingHotspot) {
      engine.setMode(MODE_HOTSPOT);
      Serial.printf("[WiFi AP] Hotspot active -> Matrix screen updated (http://%s)\n",
                    MIKO_WEB_DOMAIN);
    } else if (engine.getMode() == MODE_HOTSPOT) {
      startPredefinedAnimation();
    }
    webServer.unlock();
  }

  // 7. WebSocket cleanup, periodic status push, and deferred restart
  webServer.update();
}
