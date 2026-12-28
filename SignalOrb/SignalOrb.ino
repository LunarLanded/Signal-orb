// Signal Orb — a Matter-connected glowing orb for home automation alerts.
// Copyright (c) 2026 Fodo Doto Studio (https://fododoto.com, https://github.com/LunarLanded).
// MIT License; see LICENSE.
//
// It shows up in your home app as:
//   "Orb"             – a color light. Pick any color and brightness.
//   "Orb Breathe"     – a switch. When on, the orb slowly fades in and out.
//   "Orb Snow"        – a switch. When on, white snowflakes twinkle over a soft glow
//                       of the orb's color (wins over Breathe). Plays a soft chime.
//   "Orb Flash"       – a switch. When on, the orb pulses quickly (wins over the others).
//                       Plays the "powder alarm" chime.
//   "Orb Temperature" – the room temperature.
//   "Orb Humidity"    – the room humidity.
//
// Button on top:
//   - Short press:   dismiss — turns the orb and all its effects off.
//                    Your home app sees this, so automations can react to it.
//   - Hold 10 sec:   forget the pairing so it can be added to a home app again.
//                    (No button? Type "forget" in the Serial Monitor, or change
//                    PAIRING_RESET_NUMBER in the settings and upload.)
//
// Light sensor: when the room is dark, the orb dims itself and stays quiet (no chimes).
//
// Before it's paired, the orb slowly breathes white.
//
// Parts:  Seeed Studio XIAO ESP32-C6, Grove RGB LED Ring (16 LEDs), Grove Button,
//         Grove Light Sensor, Grove Passive Buzzer, Grove Temperature & Humidity Sensor (SHT40)
//         The sensors and buzzer are optional: the orb works fine without them.
//         To turn any of them off, see "Parts you have" at the top of the settings below.
// Needs:  "esp32" boards package by Espressif, version 4.0.0 or newer
//         "Adafruit NeoPixel" library
//         Tools > Partition Scheme > "Matter"

#include <Arduino.h>
#include <Wire.h>
#include <Matter.h>
#include <Preferences.h>
#include <Adafruit_NeoPixel.h>

// ---------- Settings you may want to change ----------

// Parts you have. Set any of these to false to turn that part off.
// You don't need to unplug it: a turned-off part is simply ignored.
const bool USE_LIGHT_SENSOR = true;  // false = no auto-dimming at night; chimes play any time
const bool USE_BUZZER       = true;  // false = no chimes at all
const bool USE_TEMP_SENSOR  = true;  // false = no temperature or humidity; "Orb Temperature" and
                                     // "Orb Humidity" are left out of your home app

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

// Forget the pairing without the button: change this to any other number and upload.
// The orb forgets its pairing once, the first time it starts with the new number,
// and is then ready to add to your home app again. Leave the number as it is after that.
const int PAIRING_RESET_NUMBER = 0;

// Light sensor (auto-dim at night)
#define LIGHT_SENSOR_PIN  A2     // same pin as D2
const bool  AUTO_DIM        = true;
const int   DARK_BELOW      = 300;   // 0-4095. Sensor reading that counts as "dark".
const int   BRIGHT_ABOVE    = 500;   // reading that counts as "light again" (a gap stops flickering back and forth)
const float NIGHT_DIM       = 0.2f;  // how bright the orb is in the dark, 0-1 (0.2 = 20%)
// Tip: the Serial Monitor prints the light reading every 30 seconds, so you can pick
// DARK_BELOW and BRIGHT_ABOVE for your room.

// Buzzer (chimes)
#define BUZZER_PIN        D3
const bool CHIME_ON_FLASH   = true;  // powder alarm chime when "Orb Flash" turns on
const bool CHIME_ON_SNOW    = true;  // soft chime when "Orb Snow" turns on
const bool QUIET_WHEN_DARK  = true;  // no chimes while the room is dark

// Temperature & humidity sensor (SHT40, on SDA = D4 and SCL = D5)
const uint32_t SENSOR_EVERY_MS = 30000;  // how often to measure
const float    TEMP_OFFSET_C   = 0.0f;   // correction if it reads high from the board's warmth, e.g. -1.5

// ---------- Matter devices ----------

MatterColorLight orbLight;
MatterOnOffPlugin breatheSwitch;
MatterOnOffPlugin flashSwitch;
MatterOnOffPlugin snowSwitch;
MatterTemperatureSensor tempSensor;
MatterHumiditySensor humiditySensor;

Adafruit_NeoPixel ring(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
MatterButton button;
Preferences prefs;

// Saving happens in loop() so the Matter background task never waits on flash storage.
volatile bool needSave = false;

// Chimes are requested from the Matter background task and played from loop().
volatile bool wantPowderChime = false;
volatile bool wantSnowChime = false;
bool setupDone = false;  // no chimes while restoring the last state at power-up

float dimLevel = 1.0f;   // 1 = full brightness, lower when the room is dark
bool  roomIsDark = false;
bool  haveTempSensor = false;

// A tune is a list of notes. Defined up here, before any functions, so Arduino's
// automatic setup of the sketch can find it.
struct Note { uint16_t freq; uint16_t ms; };  // freq 0 = a pause; ms 0 = end of tune

// ---------- Light sensor ----------

float lightAverage = 2048;

void updateLightSensor() {
  if (!USE_LIGHT_SENSOR) return;  // stays at full brightness, never "dark"
  static uint32_t lastRead = 0;
  if (millis() - lastRead < 100) return;  // 10 readings a second
  lastRead = millis();

  // Average out quick changes like a shadow passing by.
  lightAverage = lightAverage * 0.95f + analogRead(LIGHT_SENSOR_PIN) * 0.05f;
  if (!roomIsDark && lightAverage < DARK_BELOW) roomIsDark = true;
  if (roomIsDark && lightAverage > BRIGHT_ABOVE) roomIsDark = false;

  // Ease toward the new brightness instead of jumping.
  float target = (AUTO_DIM && roomIsDark) ? NIGHT_DIM : 1.0f;
  dimLevel += (target - dimLevel) * 0.05f;
}

// ---------- Buzzer ----------

const Note POWDER_CHIME[] = {                // rising "everybody up!" — played twice
  {1319, 110}, {1568, 110}, {2093, 260}, {0, 140},
  {1319, 110}, {1568, 110}, {2093, 380}, {0, 0}
};
const Note SNOW_CHIME[] = {                  // soft high "ding... dong"
  {1760, 160}, {0, 60}, {1319, 420}, {0, 0}
};

const Note *tune = nullptr;
uint8_t  noteIndex = 0;
uint32_t noteStarted = 0;

void playCurrentNote() {
  const Note &n = tune[noteIndex];
  if (n.ms == 0) { noTone(BUZZER_PIN); tune = nullptr; return; }
  if (n.freq) tone(BUZZER_PIN, n.freq); else noTone(BUZZER_PIN);
}

void startChime(const Note *t) {
  if (!USE_BUZZER) return;
  if (QUIET_WHEN_DARK && roomIsDark) return;
  tune = t;
  noteIndex = 0;
  noteStarted = millis();
  playCurrentNote();
}

void updateChime() {
  if (wantPowderChime) { wantPowderChime = false; startChime(POWDER_CHIME); }
  if (wantSnowChime)   { wantSnowChime = false;   startChime(SNOW_CHIME); }
  if (!tune) return;
  if (millis() - noteStarted >= tune[noteIndex].ms) {
    noteIndex++;
    noteStarted = millis();
    playCurrentNote();
  }
}

// ---------- Temperature & humidity (SHT40) ----------

const uint8_t SHT40_ADDRESS = 0x44;

uint8_t sht40Checksum(const uint8_t *data) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < 2; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : (crc << 1);
  }
  return crc;
}

bool readSHT40(float &tempC, float &humidity) {
  Wire.beginTransmission(SHT40_ADDRESS);
  Wire.write(0xFD);                       // "measure now, high accuracy"
  if (Wire.endTransmission() != 0) return false;
  delay(10);                              // the sensor needs about 9 ms
  if (Wire.requestFrom((uint16_t)SHT40_ADDRESS, (size_t)6) != 6) return false;
  uint8_t d[6];
  for (int i = 0; i < 6; i++) d[i] = Wire.read();
  if (sht40Checksum(d) != d[2] || sht40Checksum(d + 3) != d[5]) return false;

  tempC = -45.0f + 175.0f * ((d[0] << 8) | d[1]) / 65535.0f + TEMP_OFFSET_C;
  humidity = -6.0f + 125.0f * ((d[3] << 8) | d[4]) / 65535.0f;
  humidity = constrain(humidity, 0.0f, 100.0f);
  return true;
}

void updateTempSensor(bool force) {   // force = measure right now
  static uint32_t lastRead = 0;
  if (!force && millis() - lastRead < SENSOR_EVERY_MS) return;
  lastRead = millis();

  if (USE_LIGHT_SENSOR) {
    Serial.printf("Light sensor reading: %d (%s)\r\n", (int)lightAverage, roomIsDark ? "dark" : "light");
  }
  if (!USE_TEMP_SENSOR) return;

  float t, h;
  if (readSHT40(t, h)) {
    haveTempSensor = true;
    tempSensor.setTemperature(t);
    humiditySensor.setHumidity(h);
    Serial.printf("Temperature %.1f C, humidity %.0f%%\r\n", t, h);
  } else if (haveTempSensor || force) {
    Serial.println("Temperature sensor not responding (check its wiring)");
  }
}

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

void forgetPairing(const char *why) {
  Serial.printf("%s: forgetting pairing. Remove the orb from your home app too, then add it again.\r\n", why);
  for (int i = 0; i < 3; i++) {  // three white blinks so you know it worked
    showColor(255, 255, 255, 1.0f);
    delay(200);
    showColor(0, 0, 0, 0);
    delay(200);
  }
  Matter.decommission();  // erases pairing and restarts
}

void printPairingCode() {
  Serial.println("Not paired yet. Add it in your home app with this code:");
  Serial.printf("  Pairing code: %s\r\n", Matter.getManualPairingCode().c_str());
  Serial.printf("  QR code: %s\r\n", Matter.getOnboardingQRCodeUrl().c_str());
}

// Commands you can type in the Serial Monitor (115200), then press Enter:
//   forget  – forget the pairing so it can be added again
//   code    – show the pairing code again
//   anything else – list these commands
void checkSerialCommands() {
  static String line;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch != '\n' && ch != '\r') {
      if (line.length() < 40) line += ch;
      continue;
    }
    line.trim();
    line.toLowerCase();
    if (line == "forget" || line == "reset") {
      forgetPairing("Typed \"forget\"");
    } else if (line == "code") {
      if (Matter.isDeviceCommissioned()) {
        Serial.println("Already paired. Type \"forget\" first to pair it again.");
      } else {
        printPairingCode();
      }
    } else if (line.length() > 0) {
      Serial.println("Commands: forget (forget pairing), code (show pairing code)");
    }
    line = "";
  }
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
    static bool wasOn = false;
    Serial.printf("Flash %s\r\n", on ? "on" : "off");
    if (on && !wasOn && setupDone && CHIME_ON_FLASH) wantPowderChime = true;
    wasOn = on;
    needSave = true;
    return true;
  });
  snowSwitch.onChange([](bool on) {
    static bool wasOn = false;
    Serial.printf("Snow %s\r\n", on ? "on" : "off");
    if (on && !wasOn && setupDone && CHIME_ON_SNOW) wantSnowChime = true;
    wasOn = on;
    needSave = true;
    return true;
  });

  // Sensors. Turned-on sensors still show up in the home app if the part isn't
  // connected; they just won't update. Use the USE_ settings at the top to leave them out.
  if (USE_LIGHT_SENSOR) {
    lightAverage = analogRead(LIGHT_SENSOR_PIN);
  }
  if (USE_BUZZER) {
    pinMode(BUZZER_PIN, OUTPUT);
  }
  if (USE_TEMP_SENSOR) {
    Wire.begin();  // SDA = D4, SCL = D5
    tempSensor.begin(20.0);
    humiditySensor.begin(40.0);
  }

  Matter.setVendorName("DIY");
  Matter.setProductName("Signal Orb");
  Matter.setDeviceName("Signal Orb");
  Matter.begin();

  // One-time pairing reset from the PAIRING_RESET_NUMBER setting.
  int lastResetNumber = prefs.getInt("resetNum", 0);
  if (lastResetNumber != PAIRING_RESET_NUMBER) {
    prefs.putInt("resetNum", PAIRING_RESET_NUMBER);  // saved first, so it only happens once
    if (Matter.isDeviceCommissioned()) {
      forgetPairing("PAIRING_RESET_NUMBER changed");  // restarts the orb
    }
  }

  if (!Matter.isDeviceCommissioned()) {
    printPairingCode();
  }
  Serial.println("Type \"forget\" here and press Enter to reset the pairing at any time.");

  orbLight.updateAccessory();
  breatheSwitch.updateAccessory();
  flashSwitch.updateAccessory();
  snowSwitch.updateAccessory();

  updateTempSensor(true);  // first reading right away
  setupDone = true;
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

  checkSerialCommands();

  // While waiting to be paired, repeat the pairing code every 30 seconds,
  // in case the Serial Monitor was opened late.
  static uint32_t lastCodePrint = millis();
  if (!Matter.isDeviceCommissioned() && millis() - lastCodePrint > 30000) {
    lastCodePrint = millis();
    printPairingCode();
  }

  matterButtonEvent_t ev;
  while ((ev = button.poll()) != MATTER_BUTTON_NONE) {
    if (ev == MATTER_BUTTON_CLICK) {
      dismiss();
    } else if (ev == MATTER_BUTTON_LONG_HOLD) {
      forgetPairing("Button held");
    }
  }

  if (needSave) {
    needSave = false;
    saveState();
  }

  updateLightSensor();
  updateChime();
  updateTempSensor(false);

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
  c.r *= dimLevel;  // softer when the room is dark (light sensor)
  c.g *= dimLevel;
  c.b *= dimLevel;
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
