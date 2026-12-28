# Signal Orb

A glowing orb you can control from any Matter home app (Apple Home, Google Home, Alexa, SmartThings, Home Assistant), built for at-a-glance snow alerts and other signals like "laundry's done" or "garage is open".

It appears in your home app as these controls (you name them when you add the orb; these are the names the guide uses):

- **Orb** – a color light (any color, any brightness)
- **Orb Breathe** – a switch that makes the orb fade slowly in and out
- **Orb Snow** – a switch that makes white snowflakes twinkle over a soft glow of the orb's color, with a soft "ding-dong" chime
- **Orb Flash** – a switch that makes it pulse quickly (wins over the others), with a rising "powder alarm" chime
- **Orb Temperature** and **Orb Humidity** – readings from the room, updated every 30 seconds

It also looks after itself:

- **Dims at night.** When the room is dark, the orb drops to 20% brightness and skips the chimes.
- **Dismiss button.** A short press turns the orb and all its effects off, and your home app sees it. Holding it for 10 seconds forgets the pairing.
- **Remembers.** After a power cut it comes back doing whatever it was doing.

The light sensor, buzzer and temperature sensor are optional. Leave any of them out and the rest still works. To turn one off in the code too, set `USE_LIGHT_SENSOR`, `USE_BUZZER` or `USE_TEMP_SENSOR` to `false` under **Parts you have** at the top of the sketch's settings.

**New here? Start with the [Build Guide](BUILD_GUIDE.md)** for step-by-step instructions. It's also on the web at [docs.fododoto.com/signal-orb](https://docs.fododoto.com/signal-orb/).

## Parts

All the electronics come from one order at Seeed Studio. The globe is a standard ceiling-light globe you can pick up at a hardware store. Prices as of November 2026.

| Part | Price | Where |
| --- | --- | --- |
| Seeed Studio XIAO ESP32-C6 | $5.20 | [Seeed Studio](https://www.seeedstudio.com/Seeed-Studio-XIAO-ESP32C6-p-5884.html) |
| Grove RGB LED Ring, 16 LEDs | $10.30 | [Seeed Studio](https://www.seeedstudio.com/Grove-RGB-LED-Ring-16-WS2813-Mini-p-4201.html) |
| Grove Button | $1.90 | [Seeed Studio](https://www.seeedstudio.com/Grove-Button.html) |
| Grove Light Sensor v1.2 | $1.99 | [Seeed Studio](https://www.seeedstudio.com/Grove-Light-Sensor-v1-2-LS06-S-phototransistor.html) |
| Grove Passive Buzzer | $2.10 | [Seeed Studio](https://www.seeedstudio.com/Grove-Passive-Buzzer-p-4525.html) |
| Grove Temperature & Humidity Sensor (SHT40) | $5.50 | [Seeed Studio](https://www.seeedstudio.com/Grove-Temp-Humi-Sensor-SHT40-p-5384.html) |
| 6" frosted globe with 3¼" neck | about $10–15 | Hardware store, e.g. [Lowe's](https://www.lowes.com/pd/Litex-6-in-H-6-in-W-Frost-Globe-Flush-Mount-Light-Shade/1083357) or [Home Depot](https://www.homedepot.com/p/Westinghouse-6-in-Hand-Blown-Frosted-Victorian-Globe-with-3-1-4-in-Fitter-8570708/100351631) |
| USB-C cable and any phone charger (1 A or more) | — | You probably have these |

Each Grove part comes with (or uses) a Grove cable with four colored wires. No resistors or capacitors are needed.

## Wiring

Cut the plug off one end of each Grove cable and solder the wires to the board. White wires are unused on everything except the temperature sensor; tape them off.

[![Wiring diagram showing where each Grove part's wires connect to the XIAO ESP32-C6](docs/wiring.svg)](docs/wiring.svg)

| Part | Yellow | White | Red (power) | Black (ground) |
| --- | --- | --- | --- | --- |
| LED ring | **D0** | not used | **5V** | GND |
| Button | **D1** | not used | **3V3** | GND |
| Light sensor | **D2** | not used | **3V3** | GND |
| Buzzer | **D3** | not used | **3V3** | GND |
| Temperature & humidity sensor | **D5** (SCL) | **D4** (SDA) | **3V3** | GND |

- **Only the LED ring goes to 5V.** Everything else goes to 3V3. A sensor or the button on 5V can damage the board.
- **Sharing pins.** The board has one 3V3 pin and one GND pin, but four red wires and five black wires need them. Twist the matching wires together, solder them to a short jumper wire, and solder that to the pin. A small piece of perfboard with a 3V3 row and a GND row is tidier.
- **New to soldering?** The build guide has soldering tips, including where to use flux.
- **Sensor placement.** Put the light sensor where it can see the room, not inside the globe (the orb's own glow would fool it). Put the temperature sensor outside the base or near a vent hole, away from the board, which runs a little warm.

Using a plain two-leg push button instead of the Grove Button? Wire it between D1 and GND and set `BUTTON_IS_GROVE` to `false` in the sketch. Using a different LED ring? Change `LED_COUNT`.

## Software

- Arduino IDE 2 with the **esp32** boards package by Espressif, **version 4.0.0 or newer**
- **Adafruit NeoPixel** library (the only library to install; the sensors need nothing extra)
- Tools → Board: **XIAO_ESP32C6**, Partition Scheme: **Matter**

Open `SignalOrb/SignalOrb.ino`, upload, then pair using the code shown in the Serial Monitor (115200). In the Serial Monitor, type `code` to show the pairing code again or `forget` to reset the pairing.

Upload fails with "No serial data received"? Hold the board's **B** button while plugging in the USB cable (or tap **R**), let go, and upload again. More fixes are in the build guide's troubleshooting table.

## Snow alerts with SnowSense and Apple Home

The orb is designed to pair with [homebridge-snowsense](https://github.com/bbernstein/homebridge-snowsense), which adds yes/no snow sensors to Apple Home. SnowSense can't tell how much snow is coming, so three sensors with different timing stand in for "small" and "big" storms:

```json
"sensors": [
  { "displayName": "Snow Coming", "hoursBeforeSnowIsSnowy": 12, "hoursAfterSnowIsSnowy": 3, "consecutiveHoursFutureIsSnowy": 0 },
  { "displayName": "Big Storm",   "hoursBeforeSnowIsSnowy": 12, "hoursAfterSnowIsSnowy": 3, "consecutiveHoursFutureIsSnowy": 6 },
  { "displayName": "Snowing Now", "hoursBeforeSnowIsSnowy": 0,  "hoursAfterSnowIsSnowy": 0, "consecutiveHoursFutureIsSnowy": 0 }
]
```

Then six Apple Home automations (Home app → + → Add Automation → A Sensor Detects Something). The colors follow ski trail ratings:

| When | Set these |
| --- | --- |
| Snow Coming detects | Orb on, blue · Orb Breathe on (blue square: snow's on the way) |
| Snow Coming stops detecting | Orb off · Orb Breathe, Orb Snow and Orb Flash off |
| Snowing Now detects | Orb on, light blue · Orb Snow on (snowflakes + soft chime) |
| Snowing Now stops detecting | Orb Snow off · Orb blue |
| Big Storm detects | Orb on, white · Orb Flash on (black diamond: powder alarm chime) |
| Big Storm stops detecting | Orb Flash off · Orb blue |

When several are on, the orb shows the most urgent (Flash, then Snow, then Breathe). Snow Coming stays on 3 hours after the snow ends, so its turn-off automation clears everything at the end of a storm. Automations need an Apple home hub (Apple TV or HomePod). In Apple Home, the effect switches appear as outlets.

## Resetting the pairing

Remove the orb from your home app first, then make it forget its pairing in any of these ways:

- Hold the button for 10 seconds, until it blinks white three times.
- Type `forget` in the Serial Monitor (115200) and press Enter.
- Change `PAIRING_RESET_NUMBER` in the sketch to any other number and upload. It resets once, the first time it starts.

It then breathes soft white and prints its pairing code (type `code` to see it again). Full steps are in the build guide.

## Tuning

Settings are at the top of the sketch. The three `USE_` switches come first, under **Parts you have**:

| Setting | What it does |
| --- | --- |
| `USE_LIGHT_SENSOR` | `false` turns the light sensor off: no auto-dimming at night, and chimes play any time |
| `USE_BUZZER` | `false` turns the buzzer off completely: no chimes |
| `USE_TEMP_SENSOR` | `false` turns the temperature & humidity sensor off completely, and leaves Orb Temperature and Orb Humidity out of your home app |
| `DARK_BELOW`, `BRIGHT_ABOVE` | When the room counts as dark. The Serial Monitor prints the light reading every 30 seconds: note it with the room dark and lit, and set these between the two. |
| `NIGHT_DIM` | Brightness in the dark (0.2 = 20%). Set `AUTO_DIM` to `false` to turn dimming off. |
| `CHIME_ON_FLASH`, `CHIME_ON_SNOW`, `QUIET_WHEN_DARK` | Which alerts chime, and whether to stay quiet in the dark |
| `PAIRING_RESET_NUMBER` | Change to any other number and upload to make the orb forget its pairing once |
| `TEMP_OFFSET_C` | Corrects the temperature if it reads high, e.g. `-1.5` |
| `SNOW_FLAKE_CHANCE` | How heavy the snowfall looks |
| `MAX_BRIGHTNESS`, `BREATHE_PERIOD_MS`, `FLASH_PERIOD_MS` | Overall brightness cap and effect speeds |

The full step-by-step instructions, with assembly tips and troubleshooting, are in the **[Build Guide](BUILD_GUIDE.md)**.

## License

Free to use under the [MIT License](LICENSE). Copyright (c) 2026 [Fodo Doto Studio](https://fododoto.com) ([GitHub](https://github.com/LunarLanded)). You can use, change, share or sell this project, as long as you keep the copyright and license notice.
