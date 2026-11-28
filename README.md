# Signal Orb

A glowing orb you can control from any Matter home app (Apple Home, Google Home, Alexa, SmartThings, Home Assistant), meant for at-a-glance alerts like "laundry's done" or "garage is open".

It appears in your home app as:

- **Orb** – a color light (any color, any brightness)
- **Orb Breathe** – a switch that makes the orb fade slowly in and out
- **Orb Flash** – a switch that makes it pulse quickly (wins over Breathe)

A button on top dismisses the alert (turns everything off, and your home app sees it). Holding it for 10 seconds forgets the pairing.

## Hardware

- Seeed Studio XIAO ESP32-C6
- 12-LED WS2812B ("NeoPixel") ring
- Momentary push button, 330 ohm resistor, 470–1000 µF capacitor
- A frosted globe and a small base

Wiring: ring 5V → 5V, ring GND → GND, ring DIN → D0 (through the resistor), button between D1 and GND.

## Software

- Arduino IDE 2 with the **esp32** boards package by Espressif, **version 4.0.0 or newer**
- **Adafruit NeoPixel** library
- Tools → Board: **XIAO_ESP32C6**, Partition Scheme: **Matter**

Open `SignalOrb/SignalOrb.ino`, upload, then pair using the code shown in the Serial Monitor (115200).

Settings you might change (LED count, pins, brightness cap, effect speeds) are at the top of the sketch.

The full step-by-step build guide is here: https://claude.ai/artifact/JP56j1v8CSir5pfY2mv5Uu
