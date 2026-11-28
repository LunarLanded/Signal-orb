# Signal Orb

A glowing orb you can control from any Matter home app (Apple Home, Google Home, Alexa, SmartThings, Home Assistant), meant for at-a-glance alerts like "laundry's done" or "garage is open".

It appears in your home app as:

- **Orb** – a color light (any color, any brightness)
- **Orb Breathe** – a switch that makes the orb fade slowly in and out
- **Orb Snow** – a switch that makes white snowflakes twinkle over a soft glow of the orb's color
- **Orb Flash** – a switch that makes it pulse quickly (wins over the others)

A button on top dismisses the alert (turns everything off, and your home app sees it). Holding it for 10 seconds forgets the pairing.

## Hardware

| Part | Link |
| --- | --- |
| Seeed Studio XIAO ESP32-C6 | https://www.seeedstudio.com/Seeed-Studio-XIAO-ESP32C6-p-5884.html |
| NeoPixel Ring, 12 x RGB (or 16 x RGB, Adafruit 1463) | https://www.adafruit.com/product/1643 |
| 6" frosted acrylic globe, 3" neck | https://lightbulbsurplus.com/6-frost-acrylic-plastic-light-globe-with-3-neck-flange |
| 16 mm momentary push button | https://www.adafruit.com/product/1503 |
| 470 ohm resistors (300–500 ohm is fine) | https://www.adafruit.com/product/2781 |
| 1000 µF 10 V capacitor | https://www.digikey.com/en/products/detail/panasonic-industry/EEU-FR1A102/9921022 |
| 5 V USB-C power supply (any 1 A+ charger works) | https://www.adafruit.com/product/5802 |

Wiring: ring 5V → 5V, ring GND → GND, ring DIN → D0 (through the resistor), button between D1 and GND. Capacitor across the ring's 5V and GND.

## Software

- Arduino IDE 2 with the **esp32** boards package by Espressif, **version 4.0.0 or newer**
- **Adafruit NeoPixel** library
- Tools → Board: **XIAO_ESP32C6**, Partition Scheme: **Matter**

Open `SignalOrb/SignalOrb.ino`, upload, then pair using the code shown in the Serial Monitor (115200).

Settings you might change (LED count, pins, brightness cap, effect speeds) are at the top of the sketch.

The full step-by-step build guide is here: https://claude.ai/artifact/JP56j1v8CSir5pfY2mv5Uu
