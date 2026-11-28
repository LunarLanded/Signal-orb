# Signal Orb

A glowing orb you can control from any Matter home app (Apple Home, Google Home, Alexa, SmartThings, Home Assistant), meant for at-a-glance alerts like "laundry's done" or "garage is open".

It appears in your home app as:

- **Orb** – a color light (any color, any brightness)
- **Orb Breathe** – a switch that makes the orb fade slowly in and out
- **Orb Snow** – a switch that makes white snowflakes twinkle over a soft glow of the orb's color
- **Orb Flash** – a switch that makes it pulse quickly (wins over the others)

A button on top dismisses the alert (turns everything off, and your home app sees it). Holding it for 10 seconds forgets the pairing.

## Parts

All the electronics come from one order at Seeed Studio. The globe is a standard ceiling-light globe you can pick up at a hardware store. Prices as of November 2026.

| Part | Price | Where |
| --- | --- | --- |
| Seeed Studio XIAO ESP32-C6 | $5.20 | [Seeed Studio](https://www.seeedstudio.com/Seeed-Studio-XIAO-ESP32C6-p-5884.html) |
| Grove RGB LED Ring, 16 LEDs (comes with a Grove cable) | $10.30 | [Seeed Studio](https://www.seeedstudio.com/Grove-RGB-LED-Ring-16-WS2813-Mini-p-4201.html) |
| Grove Button | $1.90 | [Seeed Studio](https://www.seeedstudio.com/Grove-Button.html) |
| 6" frosted globe with 3¼" neck | about $10–15 | Hardware store, e.g. [Lowe's](https://www.lowes.com/pd/Litex-6-in-H-6-in-W-Frost-Globe-Flush-Mount-Light-Shade/1083357) or [Home Depot](https://www.homedepot.com/p/Westinghouse-6-in-Hand-Blown-Frosted-Victorian-Globe-with-3-1-4-in-Fitter-8570708/100351631) |
| USB-C cable and any phone charger (1 A or more) | — | You probably have these |

No resistor or capacitor is needed with the Grove ring.

### Optional extras from Seeed

| Part | Price | What it adds |
| --- | --- | --- |
| [Grove Light Sensor](https://www.seeedstudio.com/Grove-Light-Sensor-v1-2-LS06-S-phototransistor.html) | $1.99 | Dim the orb automatically at night so a snow alert doesn't light up the bedroom |
| [Grove Passive Buzzer](https://www.seeedstudio.com/Grove-Passive-Buzzer-p-4525.html) | $2.10 | A short chime for the powder alarm |
| [Grove Temperature & Humidity Sensor (SHT40)](https://www.seeedstudio.com/Grove-Temp-Humi-Sensor-SHT40-p-5384.html) | $5.50 | The orb also reports the room temperature to your home app |
| [Grove Shield for XIAO](https://www.seeedstudio.com/Grove-Shield-for-Seeeduino-XIAO-p-4621.html) | $3.99 | Plug-in Grove sockets instead of soldering (needs the pre-soldered XIAO). Not yet tested with this project. |

These need small code additions; they're not in the sketch yet.

## Wiring

Grove cables have four colored wires. Cut the plug off one end of each cable and solder the wires to the board:

| Grove wire | LED ring cable goes to | Button cable goes to |
| --- | --- | --- |
| Yellow (signal) | **D0** | **D1** |
| Red (power) | **5V** | **3V3** — not 5V, or the button can damage the board |
| Black (ground) | **GND** | **GND** |
| White | not used, tape it off | not used, tape it off |

Using a plain two-leg push button instead of the Grove Button? Wire it between D1 and GND and set `BUTTON_IS_GROVE` to `false` in the sketch. Using a different LED ring? Change `LED_COUNT`.

## Software

- Arduino IDE 2 with the **esp32** boards package by Espressif, **version 4.0.0 or newer**
- **Adafruit NeoPixel** library
- Tools → Board: **XIAO_ESP32C6**, Partition Scheme: **Matter**

Open `SignalOrb/SignalOrb.ino`, upload, then pair using the code shown in the Serial Monitor (115200).

Settings you might change (LED count, button type, pins, brightness cap, effect speeds, how heavy the snow is) are at the top of the sketch.

The full step-by-step build guide is here: https://claude.ai/artifact/JP56j1v8CSir5pfY2mv5Uu
