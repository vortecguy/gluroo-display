# Gluroo Display

**[Flyer](docs/flyer.pdf)** · [Install guide](docs/INSTALL.md) · [User manual](docs/USER-MANUAL.md) · [Warnings and limitations](docs/SAFETY.md) · [Download](../../releases/latest)

Open-source firmware that turns the **Freenove FNK0104N** 3.5" ESP32-S3 touch display into a desk or bedside screen for **[Gluroo](https://gluroo.com)** data. It shows the latest glucose, active carbs and insulin, the current basal rate, and a graph modelled on the Gluroo app's chart, read over WiFi from Gluroo's **Global Connect** (Nightscout-compatible) link. No phone, server or Nightscout site is needed beside the screen.

<p>
<img src="docs/screens/main.png" width="400" alt="158 mg/dL rising, 36 g active carbs, 4.1 u insulin on board, and a 6-hour graph">
<img src="docs/img/data-age.png" width="400" alt="How the screen marks a reading as it gets old: orange age, then crossed out, then hidden">
</p>

> **Not a medical device.** Gluroo Display is a hobby project. It is not approved or cleared by any regulator, and it is not affiliated with Gluroo, Freenove, Dexcom, Tandem or any other company. It can show old, delayed or missing data, and its carb, insulin and estimate figures are simple models, not your pump's or Gluroo's. Never use it for treatment decisions or as your only alert. Keep using your CGM and pump apps and their alarms. Read [the warnings and limitations](docs/SAFETY.md) before you rely on it for anything.

## What it shows

- **The latest reading** in its range colour (green in range, orange high, red low), its trend arrow, the change since the last reading, and its age.
- **Active carbs (AC) and insulin on board (IOB)** in a pill at the top, and an **estimated BG** once both have run out.
- **The clock and the current basal rate.** Tap the clock and, with a speaker plugged in, it says the BG and insulin on board out loud. Turn the microphone on and **"Hey Gluroo"** does the same, recognised on the display itself.
- **A graph** of the last 6, 12 or 24 hours: readings, your target range, delivered and scheduled basal, boluses and carbs, and two curves for carbs being absorbed and insulin acting, carried 2 hours into the future.
- **Old data is never shown as new.** At 10 minutes the age turns orange; at 15 the value is crossed out and "NO NEW BG" appears; at 60 the number is hidden. Gluroo re-posts the last value with fresh timestamps while the phone is away from the pump; the display recognises those re-posts and ignores them.

It is all driven by touch:

<img src="docs/img/touch-zones.png" width="640" alt="Touch areas: BG value, AC, IOB, clock and graph">

| Touch | Does |
|---|---|
| The BG value | Large-number view (tap again for the graph) |
| AC or IOB | Hides or shows that curve on the graph |
| The clock | Says the BG and insulin on board out loud |
| Double tap the clock | Shows the settings address for a minute |
| Say **"Hey Gluroo"** | Says the BG and insulin on board out loud (microphone setting on) |
| The graph | 6 h → 12 h → 24 h |
| Swipe right / left on the graph | Earlier / later data; **NOW** returns to the latest |
| Hold 6 seconds | Opens the setup hotspot |

The [user manual](docs/USER-MANUAL.md) explains every part of the screen.

## What you need

- A **Freenove FNK0104N** (ESP32-S3, 16 MB flash, 8 MB PSRAM, 3.5" 320×480 ST77922 touch screen), [on Amazon](https://a.co/d/03o7vps7). Other FNK0104 variants use different screens and will not work as is.
- A USB-C data cable and a computer (Mac, Windows or Linux) for the one-time install, then any USB power supply.
- Optional: a small speaker (8 Ω, 1–3 W, 2-pin plug) in the board's SPEAKER socket, to hear the BG. "Hey Gluroo" uses the board's built-in microphone; nothing else is needed.
- **Gluroo** with **Global Connect** turned on: its Nightscout URL and access token.
- 2.4 GHz WiFi.

## Install

Flash `gluroo-display-<version>.bin` from the [releases page](../../releases) at address `0x0`, with Espressif's browser-based flasher or `esptool`, or build it yourself. Then join the display's setup hotspot and enter your WiFi and Gluroo link. The [install guide](docs/INSTALL.md) walks through every step.

## Building

Requires [PlatformIO](https://platformio.org/). To keep it inside the project: `python3 -m venv .venv && .venv/bin/pip install platformio`, then use `.venv/bin/pio`.

```sh
pio run -t upload               # build and flash over USB
tools/make-release.sh           # release/gluroo-display-<version>.bin, one image for address 0x0
```

Screen previews render on your computer with the firmware's own drawing code (macOS or Linux, C++17 compiler):

```sh
pio pkg install
make -C test/host preview       # every screen to test/host/build/*.png (PNG conversion uses macOS sips)
python3 tools/make-doc-images.py   # the images in docs/ (needs Google Chrome)
```

All screens in this repository use made-up data.

## Privacy and security

- The Gluroo token and WiFi password are stored on the display only. The settings page never sends the saved token back to the browser.
- The connection to Gluroo is HTTPS, checked against the root certificates Gluroo and most Nightscout sites use (`include/RootCAs.h`).
- **Anyone on your WiFi can open the settings page** and change the settings (but not read the token). Keep the display on a network you trust.
- If Gluroo rejects the token, the display stops asking until the settings change.
- The microphone is off by default. When on, "Hey Gluroo" is detected on the device; no audio is recorded or sent.

## Credits and license

See [CREDITS.md](CREDITS.md). Gluroo Display's own code is MIT licensed ([LICENSE](LICENSE)); bundled third-party components keep their own licenses ([THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)).

Gluroo is a trademark of its owner, and Freenove is a trademark of Freenove Creative Technology Co., Ltd. They are named here only to say what this project works with.
