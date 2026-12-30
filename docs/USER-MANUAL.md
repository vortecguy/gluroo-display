# Gluroo Display user manual

Gluroo Display shows the data Gluroo receives about the person you follow: glucose readings, boluses, carbs, insulin on board and basal rates. It reads them from Gluroo over WiFi about every 5 minutes. This manual explains what is on the screen, how to use the touch screen, and what each setting does.

> **Not a medical device.** Everything on this screen can be late, missing or wrong. It has no alarms. Read [the warnings and limitations](SAFETY.md).

- [The main screen](#the-main-screen)
- [Touch controls](#touch-controls)
- [Looking back](#looking-back)
- [How it shows old data](#how-it-shows-old-data)
- [The large-number view](#the-large-number-view)
- [The graph's curves and the estimate](#the-graphs-curves-and-the-estimate)
- [The forecast](#the-forecast)
- [Settings](#settings)

## The main screen

<img src="img/screen-tour.png" alt="The main screen with numbered labels">

| # | Part | What it shows |
|---|---|---|
| 1 | **Latest BG and trend arrow** | The latest reading in its range colour: **green** in your target range, **orange** above it, **red** below it. The arrow is the trend Gluroo reports; two arrows mean a fast change. `LOW` or `HIGH` means the sensor reported a value outside its range. |
| 2 | **COB \| IOB** | **COB**, carbs on board: grams of carbs still being absorbed, from the display's own carb model. **IOB**, insulin on board: Gluroo's own figure. Gray when the data behind them is old. Tap either half to hide or show its curve on the graph. |
| 3 | **Clock** | Local time from the internet. Tap it to hear the BG and insulin; double tap it to show the settings address. |
| 4 | **Microphone** | Shown only when the **Microphone** setting is on: the display is listening for ["Hey Gluroo"](#hey-gluroo). Gray while listening, green when it has heard you. |
| 5 | **Estimated BG** | Where BG may be, and when ("by 5:20p"). With the [forecast](#the-forecast) on, this is the value where the forecast line ends, 2 hours ahead, so the two always agree; with it off, where BG may end up once the carbs and insulin on board have finished. Hidden when your correction factor is not set or the data is old. When the pump data is more than 20 minutes behind, "Pump data 45 min old" (for example) shows here instead. |
| 6 | **Change and age** | The change since the previous reading (`+6`) and how long ago the latest reading was taken (`2m`). The age turns orange after 10 minutes. |
| 7 | **Basal** (graph) | The basal rate the pump delivered, as a solid step line, and your scheduled basal, dashed (if you entered your schedule in the settings). |
| 8 | **Readings** | Every reading in the window as a dot, coloured like the value. Gaps mean no readings arrived; nothing is filled in. |
| 9 | **Carb and insulin scale** | The pink numbers on the left are grams of carbs per hour (g/h), for the curves at the bottom. The scale grows (30, 40, 60, 80, 120) so a big meal is never cut off. |
| 10 | **Current basal rate** | The latest basal rate the pump reported. Pump data often reaches Gluroo in batches; when it is more than 15 minutes old, its age shows in gray after it (`77m`). |
| 11 | **Now** | The dotted line is the present. To its right, the next 2 hours. |
| 12 | **BG scale and target range** | Fixed scale from 40 to 400 mg/dL. The dark green band is your target range. |
| 13 | **Next 2 hours** | The carb and insulin curves carried forward, drawn stippled and dashed because they are projections. |
| 14 | **Forecast BG line** | Dotted, because it is an estimate and not a reading: where BG may go over the next 2 hours if only the carbs and insulin shown act: the latest reading plus carbs absorbing minus insulin acting. Coloured like the readings. See [The forecast](#the-forecast). |
| 15 | **Graph length** | 6h, 12h or 24h. Tap the graph to change it. |
| 16 | **Carbs absorbing and insulin acting** | Pink filled curve: how fast carbs are being absorbed. Blue line: how fast insulin is acting, in the same units (grams of carbs it covers per hour). **Hot pink** fills the gap where carbs are absorbing faster than insulin is acting, which is when BG tends to rise. |
| 17 | **Carbs and boluses** | A pink dot with its grams for each carb entry; a blue bar with its units for each bolus. Labels that would overlap are left out. |

A small **orange dot** in the top right corner means the last attempt to fetch data failed. What you see is from earlier.

## Touch controls

<img src="img/touch-zones.png" alt="The parts of the screen you can tap">

| Touch | Does |
|---|---|
| **Tap the BG value** | Switches to the [large-number view](#the-large-number-view). Tap anywhere to come back. |
| **Tap COB** | Hides or shows the carb curve on the graph. A hidden curve's half of the pill is drawn as an outline. |
| **Tap IOB** | Hides or shows the insulin curve. |
| **Tap the clock** | Says the BG and insulin on board out loud ([Speech](#speech)). |
| **Double tap the clock** | Shows the settings address under the clock for a minute (double tap again to hide it). |
| **Tap the graph** | Graph length: 6 h → 12 h → 24 h → 6 h. |
| **Swipe right on the graph** | Shows the hours before this window ([Looking back](#looking-back)). |
| **Swipe left on the graph** | Moves forward again, up to now. |
| **Hold anywhere for 6 seconds** | Opens the setup hotspot (to change WiFi). |
| **Say "Hey Gluroo"** | Same as tapping the clock, without touching it. Needs the **Microphone** setting on (["Hey Gluroo"](#hey-gluroo)). |

The display remembers the graph length and which curves are shown, even after a power cut.

If the screen is dimmed to off at night, the first touch only lights it for 15 seconds.

## Speech

With a speaker plugged into the board's **SPEAKER** socket, tapping the clock reads out the latest data in a calm British voice:

> "Blood sugar one hundred and fifty-eight, rising slowly. Three minutes ago. Four point one units of insulin on board."

Speech follows the same rules as the screen, so old data never sounds current:

| When | It says |
|---|---|
| The reading is newer than the stale limit | The value, its trend and its age. |
| Older than the stale limit (default 15 min) | "No new reading for 40 minutes. The last blood sugar was 158." |
| Older than an hour | "No new reading for over an hour." The value isn't read out, just as it isn't shown. |
| Gluroo can't be reached and the reading is stale | Adds "I can't reach Gluroo right now." |
| Gluroo's IOB is more than 10 minutes old | "The insulin figure is out of date." |

Set the loudness with **Speaker volume** on the settings page: 100 is the loudest, each step down is a little quieter, and 0 turns speech off. The words are recorded clips stored in the firmware, joined into sentences, so the display needs no internet to speak.

### "Hey Gluroo"

With **Microphone** turned on in the settings, say **"Hey Gluroo"** and the display answers as if you had tapped the clock. A small microphone shows left of the clock while it listens, and turns green when it hears you.

<img src="img/mic-states.png" width="640" alt="The top of the screen twice: a gray microphone left of the clock while listening, and a green one after Hey Gluroo is heard">

To turn it on, open the settings page (double tap the clock for its address), tap **Setup**, set **Microphone** to 1 and save. The microphone icon appears at once. Set it back to 0 to stop listening; the display then shows no icon. The microphone is the small hole marked MIC on the board, so leave it uncovered.

- The microphone is **off** until you turn it on.
- The wake word is recognised on the display itself. Sound is never recorded, stored or sent anywhere: it goes straight into the detector and is dropped.
- It does not listen while it is talking, so its own voice can't set it off.
- Like any wake word, it can miss you in a noisy room or now and then react to something that sounds similar. Speak towards the display from a few metres at most.
- If it doesn't answer, check the icon is showing, say it again a little more clearly ("hey GLOO-roo"), or tap the clock instead.

<p>
<img src="screens/12h.png" width="400" alt="12-hour graph">
<img src="screens/24h.png" width="400" alt="24-hour graph">
</p>
<p>
<img src="screens/cob-hidden.png" width="400" alt="Carb curve hidden: the COB half of the pill is an outline">
<img src="screens/iob-hidden.png" width="400" alt="Insulin curve hidden: the IOB half of the pill is an outline">
</p>

## Looking back

<img src="img/touch-history.png" alt="Looking back at an earlier window, with the NOW button">

Swipe right on the graph to see the window before the current one, at the same length: with a 6-hour graph, the 6 hours before that, and so on, up to 30 days back. The label at the top shows which hours you are looking at. "Loading..." shows while the display fetches that time from Gluroo, which takes a second or two.

- Swipe left to move forward again.
- Tap **NOW** (bottom right) to jump back to the latest data.
- If you leave it, the display returns to now by itself after a minute. The time is a setting.

The header (BG, COB, IOB, clock) always shows the latest data, even while the graph shows an earlier time.

## How it shows old data

A reading that looks current but isn't is the most dangerous thing a display like this can show. So the display marks the age of the latest reading in stages:

<img src="img/data-age.png" alt="Current, 10 minutes, 15 minutes and 60 minutes old">

| Age of the latest reading | The display |
|---|---|
| Up to 10 minutes | Normal. |
| From 10 minutes | The age turns orange. |
| From 15 minutes (a setting) | **Stale.** The value is gray and crossed out; arrow, change and estimate disappear; COB and IOB turn gray; **NO NEW BG** shows with how long it has been; the graph is hatched from the last reading to now. |
| From 60 minutes | The number is replaced by `---`. |

**Why readings stop.** Readings travel from the sensor to a phone, from the phone to Gluroo, and from Gluroo to the display. When the phone is out of range of the sensor or pump, or offline, no new readings reach Gluroo. When it is back in range, the phone uploads what it missed and the display catches up by itself.

**Gluroo's re-posts.** While it has no new readings, Gluroo keeps publishing the last value again every 10 to 18 minutes with a fresh timestamp, so an old value can look only minutes old. The display recognises these re-posts and ignores them: a reading with exactly the same value as the one before it, arriving more than 7½ minutes after it, is treated as a re-post. Real readings come every 5 minutes and nearly always change. The age shown is the age of the last real reading.

**IOB.** Gluroo's IOB has no timestamp. The display turns COB and IOB gray if it could not refresh them for 10 minutes.

## The large-number view

<img src="screens/large.png" width="480" alt="Large-number view">

Tap the BG value to show just the reading, very large, with its trend, change, IOB and COB. It follows the same rules for old data. Tap anywhere to return to the graph.

## The graph's curves and the estimate

These are calculated by the display from the boluses, carbs and basal rates in Gluroo and the settings you enter. They are **simple models**, not your pump's or Gluroo's calculations, and they will differ from both. They are there to make timing visible, not to dose from.

- **Carbs absorbing** (pink): each carb entry is absorbed along a bell-shaped curve that peaks at *carbs absorb fastest at* (default 60 minutes) and ends at *carb absorption time* (default 5 hours). Every meal is treated the same, whatever it was.
- **Insulin acting** (blue): each bolus acts along a bell-shaped curve that peaks at *insulin peak* (default 75 minutes) and ends at *insulin action time* (default 4 hours). Basal above or below your schedule counts too, if you entered the schedule. The curve is multiplied by your carb ratio, so both curves are in grams of carbs per hour.
- **Hot pink gap**: carbs absorbing faster than insulin is acting. A pre-bolus moves the blue curve earlier and shrinks the gap.
- **COB**: grams of carbs not yet absorbed, from the same carb curve. This is the display's own figure: Gluroo's COB is not used, because it often reads 0.
- **Estimate**: with the forecast on (the default), the value where the forecast line ends, 2 hours ahead. With it off: latest BG − IOB × correction factor + COB × correction factor ÷ carb ratio. Either way it ignores exercise, illness, hormones and everything else that moves BG.

## The forecast

The line to the right of **now** is where BG may go over the next 2 hours if nothing but the carbs and insulin on the graph act on it.

> [!WARNING]
> **The forecast is only as good as the carbs you log.** It depends 100% on every carb you eat being entered in Gluroo (or your pump). Carbs eaten but not logged are invisible to it: it sees only the insulin, so **it will show a false downward trend, every time**, and the "est." figure will be just as low. This includes snacks, drinks, and glucose tabs or juice taken to treat a low. Logging carbs you then don't eat does the opposite and shows a false rise. If you don't log carbs reliably, turn the forecast off with the **Forecast BG line** setting.

<table>
<tr>
<td width="50%"><img src="screens/forecast.png" alt="A late bolus: the hot pink gap pushes the forecast up toward 180, then it settles back to 157"></td>
<td width="50%"><img src="screens/forecast-low.png" alt="Too much insulin on board: the forecast falls below 70 and a red triangle marks the lowest point"></td>
</tr>
<tr>
<td><b>Carbs ahead of insulin.</b> 60 g eaten 90 minutes ago, 3.5 u given 30 minutes ago. The hot pink gap pushes the line up, then the insulin catches up and it settles.</td>
<td><b>Heading low.</b> The same meal with a full 6 u given late. Insulin outweighs the carbs still to absorb, the line drops below the low limit, and a red triangle marks its lowest point.</td>
</tr>
</table>

How it is worked out: starting from the latest reading, the display steps forward 5 minutes at a time. In each step it adds what the carbs absorbing (the pink curve) would raise BG and subtracts what the insulin acting (the blue line) would lower it: (carbs g/h − insulin acting × carb ratio) × 5/60 × correction factor ÷ carb ratio. So:

- **Pink above blue**: the line climbs. **Blue above pink**: it falls. **Level**: it flattens.
- Insulin is the same as the blue line: boluses, plus basal above or below your schedule if you entered it. Scheduled basal is assumed to hold BG steady.
- The line is dotted (small dots, finer than the reading dots) so it is never mistaken for real readings, and takes their range colours: green in range, orange above, red below.
- It ends at the chart's edge with **HIGH** or **LOW** instead of running along it. When it goes under your low target, a red triangle marks its lowest point with the value.
- It is not drawn when the reading is stale, while you look back at older hours, or when the correction factor or carb ratio is not set.

What it leaves out: the current trend (the first 15–20 minutes can look wrong while BG is already moving), exercise, illness and everything else the curves don't model. Carbs already absorbed are assumed to be in the latest reading, so a bolus for a whole meal given long after eating shows as too much insulin. Pump data often reaches Gluroo late, so a recent bolus may not be counted yet. When the latest basal record from the pump is more than 20 minutes old, the forecast line and "est." are hidden until it catches up (the header says how old the pump data is): with a closed loop such as Control-IQ, the insulin given in that time is missing, so the forecast would be wrong. A basal rate is counted only for the time the pump says it lasts; after that the scheduled basal is assumed. The IOB in the pill is Gluroo's own figure; when it differs a lot from what the blue line shows, Gluroo is probably missing or doubling a bolus, and the forecast will be off by that much.

Turn it off with **Forecast BG line** in the [settings](#settings).

## Settings

Open the settings page from a phone or computer on the same WiFi: double tap the clock to see the address, open it, and tap **Setup**. Save applies the changes at once.

| Setting | What it does | Default |
|---|---|---|
| Gluroo URL | Your Global Connect Nightscout URL, `https://….ns.gluroo.com`. | — |
| Access token | From Global Connect. Leave blank to keep the saved one; it is never shown again. | — |
| Low target, High target | Your target range: the green band and the colours. In mg/dL. | 70, 180 |
| Urgent low, Urgent high | Reserved for sound alerts, which are planned. Not used yet. | 55, 250 |
| Show mmol/L | 1 shows values in mmol/L. Targets are still entered in mg/dL. | 0 |
| Time zone | POSIX time zone, for the clock and hour labels. US Eastern `EST5EDT,M3.2.0,M11.1.0`, Central `CST6CDT,M3.2.0,M11.1.0`, Mountain `MST7MDT,M3.2.0,M11.1.0`, Pacific `PST8PDT,M3.2.0,M11.1.0`. | US Central |
| 24-hour clock | 1 for 13:05 instead of 1:05 PM. | 0 |
| Brightness % (day) | Screen brightness. | 80 |
| Brightness % at night | 0 turns the screen off at night (a touch lights it for 15 s). | 15 |
| Night starts / ends at hour | The night window, 0–23. The same hour for both turns night dimming off. | 22, 6 |
| Show boluses, carbs and IOB | 0 shows glucose only. | 1 |
| Insulin action time for IOB | Used for IOB only if Gluroo sends none. Minutes. | 300 |
| Correction factor | mg/dL one unit lowers BG. Needed for the estimate; 0 hides it. **Use your own value.** | — |
| Carb ratio | Grams of carbs one unit covers. Puts insulin on the carb scale. **Use your own value.** | — |
| Carb absorption time | How long carbs take to absorb. Minutes. | 300 |
| Carbs absorb fastest at | Minutes after eating. | 60 |
| Insulin action time, insulin peak | The insulin curve's length and peak, in minutes. The action time must be at least 2.5 × the peak. | 240, 75 |
| Scheduled basal | Your pump's basal schedule in local time, such as `0:00=0.9,6:00=1.1,12:00=1.0`. Draws the dashed line and lets the insulin curve count basal above or below it. **Use your own schedule.** | — |
| Graph shows the next 2 hours | 0 ends the graph at now. | 1 |
| Forecast BG line | 1 draws the [forecast](#the-forecast) in the next 2 hours, and "est." is where that line ends. 0 hides the line and "est." uses the simple sum. | 1 |
| Return to now after | Seconds before a look-back returns to now by itself (10–3600). | 60 |
| Show BG as stale after | Minutes before the value is marked stale (6–60). | 15 |
| Speaker volume | Loudness when tapping the clock reads out the BG, 0–100. 100 is the loudest, 0 is silent. | 90 |
| Microphone | 1 to listen for "Hey Gluroo". Heard on the display only, never recorded or sent. | 0 (off) |
| Turn the picture upside down | 1 for the other landscape orientation. | 0 |

WiFi is changed from the setup hotspot: hold the screen for 6 seconds, or use **Configure WiFi** on the settings page.
