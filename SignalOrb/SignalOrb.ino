// Signal Orb — a Matter-connected glowing orb for home automation alerts.
//
// It shows up in your home app as three things:
//   1. "Orb"         – a color light. Pick any color and brightness.
//   2. "Orb Breathe" – a switch. When on, the orb slowly fades in and out.
//   3. "Orb Flash"   – a switch. When on, the orb pulses quickly (wins over the others).
//   4. "Orb Snow"    – a switch. When on, white snowflakes twinkle over a soft glow
//                      of the orb's color (wins over Breathe).
//
// Button on top:
//   - Short press:   dismiss — turns the orb and both effect switches off.
//                    Your home app sees this, so automations can react to it.
//   - Hold 10 sec:   forget the pairing so it can be added to a home app again.
//
// Before it's paired, the orb slowly breathes white.
//
// Parts:  Seeed Studio XIAO ESP32-C6, Grove RGB LED Ring (16 LEDs), Grove Button
//         (any ESP32-C6 board and WS2812-style ring work too; see the settings below)
// Needs:  "esp32" boards package by Espressif, version 4.0.0 or newer
//         "Adafruit NeoPixel" library
//         Tools > Partition Scheme > "Matter"

#include <Arduino.h>
#include <Matter.h>
#include <Preferences.h>
#include <Adafruit_NeoPixel.h>

// ---------- Settings you may want to change ----------

#define LED_PIN        D0    // data wire of the LED ring
#define LED_COUNT      16    // how many LEDs are on your ring (Grove 16-LED ring: 16)
#define BUTTON_PIN     D1    // top button signal wire

// Which kind of button you have:
//   true  = Seeed Grove Button (little board with 4 wires; sends a signal when pressed)
//   false = plain push button with two legs, wired between BUTTON_PIN and GND
#define BUTTON_IS_GROVE true
#define MAX_BRIGHTNESS 140   // 0-255. Keeps power draw safe for a USB port and the orb cool.

// Wi-Fi is only needed on boards without Bluetooth pairing (plain ESP32 / ESP32-S2).
// On the ESP32-C6 your home app sends the Wi-Fi details during pairing.
#define WIFI_SSID     "your-ssid"
#define WIFI_PASSWORD "your-password"

const uint32_t BREATHE_PERIOD_MS = 4000;  // one slow in-and-out
const uint32_t FLASH_PERIOD_MS   = 700;   // one quick pulse
const uint32_t RESET_HOLD_MS     = 10000; // how long to hold the button to forget pairing
const uint8_t  SNOW_FLAKE_CHANCE = 6;     // 0-100: how often a new snowflake appears. Higher = heavier snow.
const float    SNOW_GLOW_LEVEL   = 0.35f; // how bright the orb's color glows behind the snowflakes

// ---------- Matter devices ----------

MatterColorLight orbLight;
MatterOnOffPlugin breatheSwitch;
MatterOnOffPlugin flashSwitch;
MatterOnOffPlugin snowSwitch;

Adafruit_NeoPixel ring(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
MatterButton button;
Preferences prefs;

// Saving happens in loop() so the Matter background task never waits on flash storage.
volatile bool needSave = false;

// ---------- Helpers ----------

// Smooth 0..1 curve for a fade-in/fade-out cycle.
float breatheLevel(uint32_t now, uint32_t period, float minLevel) {
  float phase = (now % period) / (float)period;           // 0..1
  float wave = 0.5f - 0.5f * cosf(phase * 2.0f * PI);     // 0..1..0
  return minLevel + (1.0f - minLevel) * wave;
}

// Quick bright blip that fades out — reads as "urgent" more than a plain on/off blink.
float flashLevel(uint32_t now, uint32_t period) {
  float phase = (now % period) / (float)period;           // 0..1
  if (phase < 0.15f) return phase / 0.15f;                // fast rise
  float fall = 1.0f - (phase - 0.15f) / 0.85f;            // slower fall
  return fall * fall;
}

void showColor(uint8_t r, uint8_t g, uint8_t b, float level) {
  // Square the level so fades look even to the eye (LEDs look too bright at low values otherwise).
  float l = level * level;
  ring.fill(ring.Color((uint8_t)(r * l), (uint8_t)(g * l), (uint8_t)(b * l)));
  ring.show();
}

// Snowfall: each LED can hold a snowflake that sparkles in quickly, then melts away.
float flakes[LED_COUNT] = {0};   // 0 = no flake, 1 = brightest
bool  flakeRising[LED_COUNT] = {false};

void showSnow(uint8_t r, uint8_t g, uint8_t b) {
  // Snowflakes are white, as bright as the brightness you picked in the app.
  uint8_t white = max(r, max(g, b));
  for (int i = 0; i < LED_COUNT; i++) {
    if (flakeRising[i]) {
      flakes[i] += 0.25f;                       // quick sparkle in
      if (flakes[i] >= 1.0f) { flakes[i] = 1.0f; flakeRising[i] = false; }
    } else if (flakes[i] > 0) {
      flakes[i] -= 0.03f;                       // slow melt
      if (flakes[i] < 0) flakes[i] = 0;
    } else if (random(1000) < SNOW_FLAKE_CHANCE * 2) {
      flakeRising[i] = true;                    // a new flake lands here
    }

    // Blend from the dimmed background color toward white as the flake brightens.
    float glow = SNOW_GLOW_LEVEL * SNOW_GLOW_LEVEL;  // same even-to-the-eye curve as showColor()
    float f = flakes[i] * flakes[i];
    uint8_t pr = (uint8_t)(r * glow * (1 - f) + white * f);
    uint8_t pg = (uint8_t)(g * glow * (1 - f) + white * f);
    uint8_t pb = (uint8_t)(b * glow * (1 - f) + white * f);
    ring.setPixelColor(i, ring.Color(pr, pg, pb));
  }
  ring.show();
}

void saveState() {
  espHsvColor_t c = orbLight.getColorHSV();
  prefs.putBool("on", orbLight.getOnOff());
  prefs.putUInt("hsv", (uint32_t)c.h << 16 | (uint32_t)c.s << 8 | c.v);
  prefs.putBool("breathe", breatheSwitch.getOnOff());
  prefs.putBool("flash", flashSwitch.getOnOff());
  prefs.putBool("snow", snowSwitch.getOnOff());
}

void dismiss() {
  Serial.println("Button: dismissing alert");
  // Changing these from here also tells the home app, so automations see it.
  orbLight.setOnOff(false);
  breatheSwitch.setOnOff(false);
  flashSwitch.setOnOff(false);
  snowSwitch.setOnOff(false);
  needSave = true;
}

void forgetPairing() {
  Serial.println("Button held: forgetting pairing");
  for (int i = 0; i < 3; i++) {  // three white blinks so you know it worked
    showColor(255, 255, 255, 1.0f);
    delay(200);
    showColor(0, 0, 0, 0);
    delay(200);
  }
  Matter.decommission();  // erases pairing and restarts
}

// ---------- Setup ----------

void setup() {
  Serial.begin(115200);

  ring.begin();
  ring.setBrightness(MAX_BRIGHTNESS);
  ring.clear();
  ring.show();

#if BUTTON_IS_GROVE
  button.setActiveLow(false);              // must be set before begin()
  button.begin(BUTTON_PIN, INPUT_PULLDOWN);
#else
  button.begin(BUTTON_PIN);                // plain button to GND
#endif
  button.setLongHoldMs(RESET_HOLD_MS);

#if !CONFIG_ENABLE_CHIPOBLE
  matterConnectWiFi(WIFI_SSID, WIFI_PASSWORD);
#endif

  // Bring back whatever the orb was doing before it lost power.
  prefs.begin("SignalOrb", false);
  bool lastOn = prefs.getBool("on", false);
  uint32_t hsv = prefs.getUInt("hsv", 30u << 16 | 254u << 8 | 254u);  // default: amber
  espHsvColor_t lastColor = {uint8_t(hsv >> 16), uint8_t(hsv >> 8), uint8_t(hsv)};

  orbLight.begin(lastOn, lastColor);
  breatheSwitch.begin(prefs.getBool("breathe", false));
  flashSwitch.begin(prefs.getBool("flash", false));
  snowSwitch.begin(prefs.getBool("snow", false));

  // The LEDs are drawn in loop(); these just log changes and remember them.
  orbLight.onChange([](bool on, espHsvColor_t c) {
    Serial.printf("Orb %s, color HSV(%u,%u,%u)\r\n", on ? "on" : "off", c.h, c.s, c.v);
    needSave = true;
    return true;
  });
  breatheSwitch.onChange([](bool on) {
    Serial.printf("Breathe %s\r\n", on ? "on" : "off");
    needSave = true;
    return true;
  });
  flashSwitch.onChange([](bool on) {
    Serial.printf("Flash %s\r\n", on ? "on" : "off");
    needSave = true;
    return true;
  });
  snowSwitch.onChange([](bool on) {
    Serial.printf("Snow %s\r\n", on ? "on" : "off");
    needSave = true;
    return true;
  });

  Matter.setVendorName("DIY");
  Matter.setProductName("Signal Orb");
  Matter.setDeviceName("Signal Orb");
  Matter.begin();

  if (!Matter.isDeviceCommissioned()) {
    Serial.println("Not paired yet. Add it in your home app with this code:");
    Serial.printf("  Pairing code: %s\r\n", Matter.getManualPairingCode().c_str());
    Serial.printf("  QR code: %s\r\n", Matter.getOnboardingQRCodeUrl().c_str());
  }

  orbLight.updateAccessory();
  breatheSwitch.updateAccessory();
  flashSwitch.updateAccessory();
  snowSwitch.updateAccessory();
}

// ---------- Loop ----------

void loop() {
  // If it was paired and then removed from the home app, restart so it's ready to pair again.
  // (Only check after it's been paired once, or it would keep rebooting while waiting to pair.)
  static bool wasPaired = false;
  if (Matter.isDeviceCommissioned()) {
    wasPaired = true;
  } else if (wasPaired) {
    matterRestartIfNoFabric();
  }

  matterButtonEvent_t ev;
  while ((ev = button.poll()) != MATTER_BUTTON_NONE) {
    if (ev == MATTER_BUTTON_CLICK) {
      dismiss();
    } else if (ev == MATTER_BUTTON_LONG_HOLD) {
      forgetPairing();
    }
  }

  if (needSave) {
    needSave = false;
    saveState();
  }

  // Redraw about 50 times a second.
  static uint32_t lastDraw = 0;
  uint32_t now = millis();
  if (now - lastDraw < 20) return;
  lastDraw = now;

  if (!Matter.isDeviceCommissioned()) {
    showColor(255, 255, 255, breatheLevel(now, BREATHE_PERIOD_MS, 0.15f) * 0.5f);  // "pair me" glow
    return;
  }

  if (!orbLight.getOnOff()) {
    showColor(0, 0, 0, 0);
    return;
  }

  espRgbColor_t c = orbLight.getColorRGB();  // already includes the brightness set in the app
  float level = 1.0f;
  if (flashSwitch.getOnOff()) {
    level = flashLevel(now, FLASH_PERIOD_MS);
  } else if (snowSwitch.getOnOff()) {
    showSnow(c.r, c.g, c.b);
    return;
  } else if (breatheSwitch.getOnOff()) {
    level = breatheLevel(now, BREATHE_PERIOD_MS, 0.1f);
  }
  showColor(c.r, c.g, c.b, level);
}
