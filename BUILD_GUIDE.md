# Signal Orb Build Guide

*By [LunarLanded](https://github.com/LunarLanded) · last updated December 27, 2026*

This guide is also on the web at [docs.fododoto.com/signal-orb](https://docs.fododoto.com/signal-orb/). The code is in [`SignalOrb/SignalOrb.ino`](SignalOrb/SignalOrb.ino); the [README](README.md) has a shorter overview.

## What it does

The orb is a frosted globe with a ring of color LEDs inside, run by a tiny board that speaks Matter, plus a button, a light sensor, a buzzer and a temperature sensor. Once paired, it works with Apple Home, Google Home, Alexa, SmartThings or Home Assistant. It shows up as these controls. You name them when you add the orb to your home app; this guide uses the names below.

| Name in your home app | What it does |
| --- | --- |
| **Orb** (a color light) | Glows in any color and brightness you pick |
| **Orb Breathe** (a switch) | Slowly fades the orb in and out, about every 4 seconds. Good for "heads up." |
| **Orb Snow** (a switch) | White snowflakes twinkle in and melt away over a soft glow of the orb's color, with a soft "ding-dong" chime. Made for snow alerts. |
| **Orb Flash** (a switch) | Quick bright pulses, a bit faster than once a second, with a rising "powder alarm" chime. Good for "look now." Wins over the others. |
| **Orb Temperature** (a sensor) | The room temperature, updated every 30 seconds |
| **Orb Humidity** (a sensor) | The room humidity, updated every 30 seconds |

The button on top has two jobs:

- **Short press:** dismiss. The orb and all its effects turn off, and your home app sees it, so an automation can react (for example, stop re-sending the alert).
- **Hold for 10 seconds:** the orb blinks white three times and forgets its pairing, ready to add again. There are also ways to do this without the button; see [Starting over with pairing](#starting-over-with-pairing).

When the room is dark, the orb dims to 20% and skips its chimes, so a 3 a.m. snow alert won't wake anyone. Before it is paired, the orb slowly breathes a soft white. After a power cut, it comes back doing whatever it was doing.

The light sensor, buzzer and temperature sensor are optional. Leave any of them out and everything else still works.

To turn a part off in the code as well, open `SignalOrb.ino` and find **Parts you have** at the top of the settings. Change the part's line from `true` to `false`, then upload again:

```cpp
const bool USE_LIGHT_SENSOR = true;  // false = no auto-dimming at night; chimes play any time
const bool USE_BUZZER       = true;  // false = no chimes at all
const bool USE_TEMP_SENSOR  = true;  // false = no temperature or humidity
```

Turning off the temperature sensor also removes Orb Temperature and Orb Humidity from your home app.

## Parts list

The whole build runs about $35–45. Prices were checked on Nov 27, 2026 and may change.

All the electronics come in one order from Seeed Studio. The globe is a standard ceiling-light globe from a hardware store, so you can pick it up instead of paying shipping.

| Part | Why | Price | Buy |
| --- | --- | --- | --- |
| Seeed Studio XIAO ESP32-C6 | The brains. Tiny, speaks Matter over Wi-Fi, pairs over Bluetooth. | $5.20 | [Seeed Studio](https://www.seeedstudio.com/Seeed-Studio-XIAO-ESP32C6-p-5884.html) |
| Grove RGB LED Ring, 16 LEDs | The light. 58 mm across, so it fits through the globe's neck. | $10.30 | [Seeed Studio](https://www.seeedstudio.com/Grove-RGB-LED-Ring-16-WS2813-Mini-p-4201.html) |
| Grove Button | The dismiss button | $1.90 | [Seeed Studio](https://www.seeedstudio.com/Grove-Button.html) |
| Grove Light Sensor v1.2 | Dims the orb and silences chimes when the room is dark | $1.99 | [Seeed Studio](https://www.seeedstudio.com/Grove-Light-Sensor-v1-2-LS06-S-phototransistor.html) |
| Grove Passive Buzzer | Plays the chimes | $2.10 | [Seeed Studio](https://www.seeedstudio.com/Grove-Passive-Buzzer-p-4525.html) |
| Grove Temperature & Humidity Sensor (SHT40) | Reports the room's temperature and humidity to your home app | $5.50 | [Seeed Studio](https://www.seeedstudio.com/Grove-Temp-Humi-Sensor-SHT40-p-5384.html) |
| 6" frosted globe with 3¼" neck | Spreads the light into an even glow | about $10–15 | Hardware store, e.g. [Lowe's](https://www.lowes.com/pd/Litex-6-in-H-6-in-W-Frost-Globe-Flush-Mount-Light-Shade/1083357) or [Home Depot](https://www.homedepot.com/p/Westinghouse-6-in-Hand-Blown-Frosted-Victorian-Globe-with-3-1-4-in-Fitter-8570708/100351631) |
| USB-C cable + phone charger (1 A or more) | Power | you probably have these |  |
| Small base or box, a scrap of perfboard (optional) | Holding it together. See [Ski-themed touches](#ski-themed-touches) for base ideas. | $0–5 | any |

No resistors or capacitors are needed with the Grove parts.

Tools:

- A temperature-controlled soldering iron, thin rosin-core solder (0.6–0.8 mm) and a no-clean flux pen. See [Soldering tips](#soldering-tips).
- Wire strippers, small flush cutters, and heat-shrink tubing (or electrical tape).
- A computer to load the code.

## Wiring

Every Grove part connects with a Grove cable that has four colored wires. Cut the plug off one end of each cable and solder its wires to the board as below. Tape off any wire marked "not used."

[![Wiring diagram: the five Grove parts on the left, the XIAO ESP32-C6 board on the right. Yellow signal wires go to D0 to D5, the temperature sensor's white wire goes to D4, the LED ring's red wire goes to 5V, all other red wires are twisted together to 3V3, and all black wires are twisted together to GND.](docs/wiring.svg)](docs/wiring.svg)

*Tap or click the diagram to open it full size.*

The same connections as a table:

| Part | Yellow | White | Red (power) | Black (ground) |
| --- | --- | --- | --- | --- |
| LED ring | **D0** | not used | **5V** | GND |
| Button | **D1** | not used | **3V3** | GND |
| Light sensor | **D2** | not used | **3V3** | GND |
| Buzzer | **D3** | not used | **3V3** | GND |
| Temperature & humidity sensor | **D5** | **D4** | **3V3** | GND |

**Only the LED ring goes to 5V.** Every other red wire goes to **3V3**. The button, for example, passes its power wire straight to the board when pressed, and 5 volts there can damage the board.

Tips:

- **Sharing pins:** the board has one 3V3 pin and one GND pin, but four red wires and five black wires need them. Twist the matching wires together with a short jumper wire, solder, cover with heat-shrink or tape, and solder the jumper to the pin. A small piece of perfboard with a 3V3 row and a GND row is tidier.
- **Test as you go:** wire the LED ring and button first, load the code and check they work, then add the sensors one at a time.
- **Using a plain push button instead?** Wire it between D1 and GND, and set `BUTTON_IS_GROVE` to `false` in the code.
- The code caps brightness at about 55% so the USB port isn't overloaded and the globe stays cool.

### Soldering tips

New to soldering? The joints in this build are all simple wire-to-pad joints, so it's a good first project. A few habits make them come out right the first time.

**Set up**

- Set the iron to about **340 °C (650 °F)** for leaded solder, or **360 °C (680 °F)** for lead-free.
- Wipe the tip on a damp sponge or brass wool, then melt a little solder onto it. A shiny, "tinned" tip passes heat much better than a dull one.
- Slide heat-shrink onto each wire **before** you solder it. It's easy to forget, and you can't add it afterwards.

**Prepare each wire**

1. Strip about 3 mm (⅛") of insulation.
2. Twist the fine strands together tightly so none stick out.
3. Dab a little flux on the bare end, then touch it with the iron and a bit of solder so the strands soak it up. A "tinned" wire end is stiff, neat and much easier to attach.

**Make the joint**

1. Push the tinned wire through the pin's hole from the top of the board.
2. Touch the iron so it heats the pad **and** the wire at the same time, for 1–2 seconds.
3. Feed solder into the joint itself, not onto the iron. It should flow around the wire and fill the hole.
4. Take the solder away first, then the iron. The whole joint takes about 3 seconds.
5. Hold still for a few seconds while it cools.

A good joint is shiny and smooth, shaped like a small cone around the wire. A dull, lumpy or balled-up joint is a "cold joint" and may not conduct. Add a dab of flux and reheat it.

**Where to use flux**

Rosin-core solder already has some flux inside, which is enough for a simple joint on a clean pad. Extra flux from a pen helps wherever solder doesn't want to flow:

| Where | Why it helps |
| --- | --- |
| Tinning the Grove wire ends | Gets solder to soak into all the fine strands instead of beading on top |
| The board's pin pads (D0–D5, 5V, 3V3, GND) | Solder flows into the hole quickly, so the board spends less time hot |
| The twisted red and black wire groups | Several wires at once take a lot of heat; flux lets the solder soak through the whole bundle |
| The LED ring's pads, if you solder to them | Small pads; flux keeps the joint neat |
| Fixing any joint | Old solder has used up its flux. Add fresh flux before reheating, or the joint stays dull and lumpy |

Use only a small dab. Choose "no-clean" flux, which is safe to leave on. Other flux, and heavy rosin residue, can be cleaned off with isopropyl alcohol and an old toothbrush.

**Watch for bridges between pins.** The board's pins are close together. After each joint, look closely (a phone camera zoomed in works well) to check that no solder joins two neighboring pins. If it does, add flux and drag a clean iron tip between them, or soak it up with solder wick.

**Stay safe**

- Work with a window open or a small fan pulling the smoke away from your face.
- Keep the iron in its stand whenever it's not in your hand, and unplug it when you finish.
- Wear safety glasses when trimming wires; the cut ends can fly.
- Wash your hands afterwards, especially with leaded solder.

## Loading the code

You load the code once with the free Arduino IDE. It takes about 20 minutes the first time, mostly downloads.

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) (version 2).
2. Open **Settings** and paste this into *Additional boards manager URLs*: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Open **Boards Manager**, search **esp32** and install the one by **Espressif Systems**, version **4.0.0 or newer**. Older versions don't have the Matter pieces this code uses.
4. Open **Library Manager**, search **Adafruit NeoPixel** and install it. That's the only library needed; the sensors work without extra libraries.
5. Download this repository (the green **Code** button, then **Download ZIP**), unzip it, and open `SignalOrb/SignalOrb.ino`.
6. Under **Tools**, set:
   - **Board:** XIAO\_ESP32C6
   - **Partition Scheme:** the one named **Matter**
7. Plug the board in with USB, pick its port under **Tools > Port**, and click **Upload** (the right-arrow button).
8. Open **Tools > Serial Monitor** and set it to **115200**. Press the board's tiny RESET button. You should see a pairing code (repeated every 30 seconds until it's paired), plus a light reading and a temperature reading if those parts are turned on. The ring should breathe soft white.

**If the upload won't start.** If you see "No serial data received", hold the board's **B** (BOOT) button, plug in the USB cable (or tap **R**), let go of **B**, and click Upload again. Press **R** when it finishes. You normally only need this for the first upload. More fixes are in [Troubleshooting](#troubleshooting).

## Adding it to your home app

You need a Matter hub at home already: an Apple TV or HomePod, a Google Nest hub, a recent Echo, or Home Assistant. Turn on Bluetooth on your phone.

1. In your home app, choose **Add device** (or **Add accessory**) and pick **Matter**.
2. When asked for a QR code, choose **More options** or **Enter code** and type the pairing code from the Serial Monitor. You can also open the QR code link it printed and scan that.
3. Your app will warn that this is an **uncertified accessory**. That's expected for anything homemade. Choose **Add anyway**.
4. Name the controls and put them in a room. Your app shows the orb as one accessory with several controls; name them **Orb** (the light), **Orb Breathe**, **Orb Snow**, **Orb Flash**, **Orb Temperature** and **Orb Humidity** so they match this guide. To tell the three switches apart, turn the orb on, then flip each switch and watch which effect starts. The ring goes dark once pairing finishes (the orb starts out off).

Apple Home and Home Assistant take homemade devices most easily. Google Home asks for a one-time free setup step in its developer console before it accepts homemade Matter devices; search for "Google Home developer console Matter test device" if you use Google.

## Starting over with pairing

If pairing fails partway, you want to move the orb to a different home app, or its controls stop responding, you can wipe its pairing and add it again.

1. **Remove the orb from your home app first.** In Apple Home, long-press any of the orb's controls, scroll down, and choose **Remove Accessory**. Doing this first stops the app from holding on to a broken copy.
2. **Make the orb forget its pairing,** in whichever of these three ways is easiest:
    - **Button:** hold it for 10 seconds, until the orb blinks white three times.
    - **Serial Monitor:** with the orb plugged into your computer, open **Tools > Serial Monitor** (set to 115200), type `forget` and press Enter.
    - **Setting:** in `SignalOrb.ino`, change `PAIRING_RESET_NUMBER` to any other number (for example, from `0` to `1`) and upload. The orb forgets its pairing once, the first time it starts. Leave the new number in place afterwards; change it again only when you want another reset.
3. The orb restarts and slowly breathes soft white, meaning it's ready to pair. The Serial Monitor shows the pairing code, and repeats it every 30 seconds. Type `code` to see it right away.
4. **Add it again** as in the steps above. Then point your snow automations at the new controls, since the home app treats it as a new accessory.

## Putting it in the globe

Test everything on your desk first, then box it up.

1. Mount the ring flat, LEDs facing up, a few centimeters below the globe's center. Lower spreads light more evenly. Hot glue or double-sided foam tape both work.
2. If you can see bright dots through the globe, add a layer of baking paper or a sheet of white foam inside to soften them.
3. Put the board in the base with its USB port at an edge so the cable can reach it.
4. **Button:** drill a hole in the top of the base just big enough for the button's cap, and glue the Grove Button's little board underneath so the cap pokes through.
5. **Light sensor:** put it where it can see the room, such as a small hole in the side of the base. Keep it out of the globe, or the orb's own glow will make it think the room is bright.
6. **Buzzer:** glue it inside the base near a few small holes so the chime isn't muffled.
7. **Temperature sensor:** mount it on the outside of the base, or by vent holes near the bottom, away from the board. The board runs slightly warm and would make the room read high.
8. The board has a small Wi-Fi antenna built in. Avoid a metal base, or the signal will be weak.

## Snow alerts with SnowSense and Apple Home

[SnowSense](https://github.com/bbernstein/homebridge-snowsense) adds snow sensors to Apple Home through Homebridge. Each one switches on when snow is coming or falling, and Apple Home automations turn that into an orb signal. You need a home hub (an Apple TV or HomePod) for automations to run.

### Step 1: Set up three SnowSense sensors

SnowSense sensors are simple yes/no switches; they can't tell how many inches are coming. They differ in timing, and "hours of snow in a row" works as a stand-in for a big storm:

| Sensor name | Turns on when | Hours before | Hours after | Hours in a row |
| --- | --- | --- | --- | --- |
| Snow Coming | Snow is forecast within the next 12 hours | 12 | 3 | 0 |
| Big Storm | 6 or more hours of snow in a row are forecast within 12 hours | 12 | 3 | 6 |
| Snowing Now | Snow is falling right now | 0 | 0 | 0 |

In the SnowSense settings in Homebridge, the sensors part of the config looks like this:

```json
"sensors": [
  { "displayName": "Snow Coming", "hoursBeforeSnowIsSnowy": 12, "hoursAfterSnowIsSnowy": 3, "consecutiveHoursFutureIsSnowy": 0 },
  { "displayName": "Big Storm",   "hoursBeforeSnowIsSnowy": 12, "hoursAfterSnowIsSnowy": 3, "consecutiveHoursFutureIsSnowy": 6 },
  { "displayName": "Snowing Now", "hoursBeforeSnowIsSnowy": 0,  "hoursAfterSnowIsSnowy": 0, "consecutiveHoursFutureIsSnowy": 0 }
]
```

Change the 12 if you want more or less warning, or the 6 if "Big Storm" triggers too often or too rarely where you live.

### Step 2: The signals

The colors follow ski trail ratings:

| Sensor | Orb color | Effect | Meaning |
| --- | --- | --- | --- |
| Snow Coming | Blue | Breathe | Blue square: snow's on the way |
| Snowing Now | Light blue | Snow, with a soft chime | Look outside |
| Big Storm | White | Flash, with the powder alarm chime | Black diamond: powder day, set the early alarm |

### Step 3: Make the Apple Home automations

In the Home app, tap **+**, then **Add Automation**, then **A Sensor Detects Something**. Pick the SnowSense sensor, then **Detects Occupancy** (or **Stops Detecting** for the turn-off automations). Then pick the orb's controls and set them as in the table. In Apple Home, Orb Breathe, Orb Snow and Orb Flash appear as outlets.

| When | Set these |
| --- | --- |
| Snow Coming **detects** | Orb on, blue · Orb Breathe on |
| Snow Coming **stops detecting** | Orb off · Orb Breathe, Orb Snow and Orb Flash off |
| Snowing Now **detects** | Orb on, light blue · Orb Snow on |
| Snowing Now **stops detecting** | Orb Snow off · Orb blue |
| Big Storm **detects** | Orb on, white · Orb Flash on |
| Big Storm **stops detecting** | Orb Flash off · Orb blue |

When more than one is on at once, the orb shows the most urgent: Flash beats Snow, and Snow beats Breathe. Snow Coming stays on for 3 hours after the snow ends, so its turn-off automation is the one that clears everything at the end of a storm.

The chimes play by themselves when Orb Snow or Orb Flash turns on, except when the room is dark. To keep the orb quiet overnight even with the lights on, add a time limit to the Snowing Now and Big Storm automations in Apple Home (for example, 7 a.m. to 10 p.m.).

The temperature and humidity readings can drive automations too, for example flashing amber when the room drops below 15 °C (60 °F) so you remember to turn up the heat before a cold night.

To use the dismiss button, add an automation that runs when **Orb** turns off, for example to clear a reminder. Turn the effects off in the same automations that turn the orb off, or the next alert will start with the old effect.

## Ski-themed touches

- **Snow globe base:** paint the base white with textured paint (or white glue mixed with baking soda) so the globe looks like it's sitting in a snowbank. Add a tiny bottlebrush pine tree.
- **Mountain base:** 3D print a mountain-shaped base with the globe as the sun or moon above the peak. Searching "mountain lamp base" on Printables or Thingiverse turns up ready-made models.
- **Trail-sign key:** put small green circle, blue square and black diamond stickers on the base so guests know what each color means.
- **Black diamond button:** paint the button cap black, or put a small black diamond sticker or ring around it.
- **Lodge wood:** a small walnut or pine box as the base, with the button on top, gives it a ski-lodge feel.

## Troubleshooting

| Problem | Try this |
| --- | --- |
| Ring stays dark | Check the ring's yellow wire goes to D0 and its red wire to 5V |
| No pairing code in Serial Monitor | Speed must be 115200; press RESET after opening it |
| Pairing fails partway | Move closer to the hub, reset the pairing (hold the button 10 seconds, or type `forget` in the Serial Monitor), then try again |
| Upload fails with "Failed to connect to ESP32-C6: No serial data received" | Hold the board's **B** (BOOT) button, plug in the USB cable (or tap **R**), let go of **B**, then click Upload. Press **R** afterwards to start the code. Still failing? Try a different USB cable (many only carry power), pick the right port under Tools > Port, set Tools > Upload Speed to 115200, and plug straight into the computer rather than a hub. |
| Upload still fails with the parts connected | Try the bare board on its own. If that uploads, look for solder or a stray wire strand joining 3V3 to GND. |
| Removed it from the app and want to re-add, or pairing is stuck | See [Starting over with pairing](#starting-over-with-pairing): hold the button 10 seconds, type `forget` in the Serial Monitor, or change `PAIRING_RESET_NUMBER` and upload |
| Button does nothing, or acts pressed all the time | Check its yellow wire is on D1 and red on 3V3. Using a plain push button? Set `BUTTON_IS_GROVE` to `false`. |
| Orb dims at the wrong times | The Serial Monitor prints the light reading every 30 seconds. Note it with the room dark and lit, then set `DARK_BELOW` and `BRIGHT_ABOVE` between the two. Set `AUTO_DIM` to `false` to turn dimming off, or `USE_LIGHT_SENSOR` to `false` to ignore the light sensor completely. |
| No chimes | Check the buzzer's yellow wire is on D3, that `USE_BUZZER` is `true`, and that the room isn't reading as dark. Set `QUIET_WHEN_DARK` to `false` to always chime. |
| Orb Temperature and Orb Humidity still show after turning the sensor off | Apple Home can hold on to them. Remove the orb from the Home app, reset its pairing (see [Starting over with pairing](#starting-over-with-pairing)), then add it again. |
| "Temperature sensor not responding" | Check the sensor's yellow wire is on D5 and white on D4; swapping them is the usual mistake |
| Temperature reads a degree or two high | Move the sensor away from the board, or set `TEMP_OFFSET_C` to a correction like `-1.5` |
