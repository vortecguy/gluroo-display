# Installing Gluroo Display

This guide takes a new Freenove FNK0104N from the box to showing your Gluroo data. It takes about 20 minutes. You need a computer for the first step only.

> Read [the warnings and limitations](SAFETY.md) first. Gluroo Display is a hobby project, not a medical device.

## What you need

| | |
|---|---|
| **Display** | Freenove **FNK0104N**: ESP32-S3 board with a 3.5" 320×480 capacitive touch screen (ST77922), 16 MB flash, 8 MB PSRAM ([Amazon listing](https://a.co/d/03o7vps7)). Other FNK0104 variants have different screens and will not work. |
| **Cable** | A USB-C cable that carries data (some charging cables don't). |
| **Computer** | Mac, Windows or Linux, with Chrome or Edge for the browser flasher. |
| **Power** | Any USB power supply afterwards (a phone charger is fine). |
| **Speaker** (optional) | A small 8 Ω, 1–3 W speaker with a 2-pin plug for the SPEAKER socket, to hear the BG read out. |
| **WiFi** | A 2.4 GHz network. The display cannot join 5 GHz-only networks. |
| **Gluroo** | Gluroo set up for the person you follow, with **Global Connect** turned on. |

## 1. Get your Gluroo link

In the Gluroo app, open **Settings → Global Connect → Nightscout** and note two things:

- the **URL**, which looks like `https://xxxxxxxx.ns.gluroo.com`
- the **access token**

Keep them private. Anyone with both can read the data. You will type them into the display in step 4.

## 2. Install the firmware

Pick **A** (no software to install) or **B** (command line).

The board's original demo firmware is overwritten. Freenove publishes its demo sketches, so you can put them back later with the Arduino IDE. To keep an exact copy anyway, do the backup in option B first.

### A. Browser flasher

1. Download `gluroo-display-<version>.bin` from the [releases page](../../../releases/latest).
2. Plug the display into the computer with the USB-C cable.
3. In Chrome or Edge, open Espressif's flasher: <https://espressif.github.io/esptool-js/>.
4. Set the baud rate to **921600** and click **Connect**. Choose the port that appears when the display is plugged in (on a Mac `cu.usbmodem…`, on Windows `COM…`).
5. Under **Flash Address** enter `0x0`, choose the `.bin` file, and click **Program**.
6. When it reports that it has finished, unplug the display and plug it back in.

### B. esptool (command line)

```sh
pip install esptool
# optional: keep the original firmware (16 MB, a few minutes)
esptool.py --chip esp32s3 read_flash 0 0x1000000 freenove-original.bin
# install
esptool.py --chip esp32s3 write_flash 0x0 gluroo-display-<version>.bin
```

To put the original back later: `esptool.py --chip esp32s3 write_flash 0x0 freenove-original.bin`.

### If the computer cannot connect

- Try another cable or USB port. A charge-only cable is the most common problem.
- Close anything else that uses the port (Arduino IDE, a serial monitor), then try again.
- Put the board into download mode: if it has **BOOT** and **RESET** buttons (RESET may be labelled **RST** or **EN**), hold **BOOT**, press and release **RESET**, then release **BOOT**. Connect again. When flashing is done, press **RESET** or unplug and replug it.

### Building it yourself

With [PlatformIO](https://platformio.org/) and the display plugged in, run `pio run -t upload` in the repository folder. See the [README](../README.md#building).

## 3. Connect it to WiFi

The first time it starts, the display opens its own WiFi hotspot and shows how to join it:

<img src="screens/setup-hotspot.png" width="480" alt="Set up Gluroo Display: join WiFi GlurooDisplay-xxxxxx with the password shown, then open http://10.42.0.1">

1. On a phone or computer, join the WiFi network shown on the screen (**GlurooDisplay-** followed by six characters) with the **password shown on the screen**.
2. The setup page usually opens by itself. If it doesn't, open **http://10.42.0.1** in a browser.
3. Tap **Configure WiFi**, choose your home network, enter its password and save.

The display joins your network. If it cannot join within about a minute, it keeps the hotspot open so you can try again.

## 4. Add your Gluroo link

Once it is on your WiFi, the display shows its own address:

<img src="screens/setup-link.png" width="480" alt="Add your Gluroo link: open http://192.168.1.50 or http://gluroo-display.local">

1. From a phone or computer **on the same WiFi**, open the address shown, such as `http://192.168.1.50`. On most networks `http://gluroo-display.local` works too.
2. Tap **Setup**.
3. Enter the **Gluroo URL** and **access token** from step 1.
4. Check the targets and time zone, and enter your insulin settings if you want the estimate and the insulin curve (see [Settings](USER-MANUAL.md#settings)).
5. Tap **Save**.

Within a minute the display shows your data. The settings page stays at the same address. To find the address later, **double tap the clock**: the address shows under it for a minute.

<img src="screens/address.png" width="480" alt="The settings address shown under the clock">

## 5. Place it

- Put it where it can be seen but not where it is your only way of knowing: it has **no alarm**.
- To hear the BG when you tap the clock, plug a small speaker (8 Ω, 1–3 W) into the **SPEAKER** socket on the back.
- To ask for it by voice, set **Microphone** to 1 on the settings page and say **"Hey Gluroo"**. It uses the board's built-in microphone, so keep the hole marked MIC uncovered. See the [user manual](USER-MANUAL.md#hey-gluroo).
- Keep it within good WiFi range. When WiFi drops it shows "Connecting to WiFi" and keeps retrying.
- To use it upside down (cable on the other side), set **Turn the picture upside down** to 1 on the settings page.

## Moving it to another network

Hold a finger on the screen for **6 seconds**. The setup hotspot opens again (step 3). It closes by itself after 10 minutes. Gluroo settings are kept.

## Updating

Flash the new release the same way as in step 2. WiFi and Gluroo settings are kept unless the release notes say otherwise.

## Troubleshooting

| The screen shows | What to do |
|---|---|
| **Set up Gluroo Display** | Not on WiFi yet: follow step 3. |
| **Connecting to WiFi** | It is retrying the saved network. Check the router; hold the screen 6 s to change networks. |
| **Add your Gluroo link** | Open the address shown and enter the URL and token (step 4). |
| **Gluroo rejected the token** | Copy the token again from Gluroo's Global Connect and enter it on the settings page. |
| **cannot reach Gluroo** | The internet or Gluroo is down. It retries every minute. |
| A small **orange dot** top right | The last data fetch failed; the data shown is from earlier. |
| **NO NEW BG** | Gluroo has no new reading, often because the phone is away from the pump or sensor. See the [user manual](USER-MANUAL.md#how-it-shows-old-data). |
| No microphone icon left of the clock, or "Hey Gluroo" doesn't answer | Set **Microphone** to 1 on the settings page. Check the speaker is plugged in and **Speaker volume** isn't 0. Speak towards the display from a few metres at most. |
| Settings page won't open | Use the IP address, not `.local`, and make sure you are on the same WiFi. Double tap the clock to see the address. |
