// Gluroo Display: glucose, trend, boluses, carbs and IOB from Gluroo Global Connect on the Freenove
// FNK0104N (ESP32-S3, 3.5" 480x320 landscape).
//
// Start-up: no saved WiFi -> setup hotspot "GlurooDisplay-xxxxxx" (WiFiManager). Once on WiFi the same
// settings pages stay reachable at http://<ip>/ and http://gluroo-display.local/ ("Setup" = Gluroo link,
// targets, time zone, brightness). Hold the screen 6 s to reopen the setup hotspot.
//
// Touch: tap the clock to show the settings address for a minute; tap the BG value for the large number (tap again to go back), COB or IOB to hide/show that bell on
// the graph, the graph to switch 6/12/24 hours. Swipe right on the graph for the window before, left to
// come back, or tap NOW; it returns to now by itself after a minute (a setting).
#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <Preferences.h>
#include <WiFiManager.h>
#include <time.h>

#include "Audio.h"
#include "Wake.h"
#include "Config.h"
#include "Gluroo.h"
#include "Panel.h"
#include "Render.h"
#include "Touch.h"

// 16 KB for loop(): TLS, JSON parsing and drawing share it (the default 8 KB overflowed).
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

namespace {

GFXcanvas16* frame = nullptr;
U8G2_FOR_ADAFRUIT_GFX u8;
WiFiManager wm;

ReadingBuffer readings;
TreatmentBuffer treatments;
BasalBuffer basals;
int onBoardIob = gluroo::NO_VALUE;  // Gluroo's own IOB (units x 100) and COB (g)
int onBoardCob = gluroo::NO_VALUE;
uint32_t onBoardMs = 0;  // when Gluroo's IOB/COB was last fetched (it carries no timestamp)
ScreenState screen;
String title, line1, line2, line3;
String apName, apPass;

bool portalByUser = false;  // the hotspot was opened on purpose (long press / no WiFi saved)
bool online = false;            // onConnected() has run for the current connection
bool tokenRejected = false;     // stop polling until the settings change
gluroo::Result lastResult = gluroo::Result::Ok;
bool haveResult = false;
uint32_t nextFetchMs = 0;
uint32_t lastFullFetchMs = 0;
uint32_t lastTreatmentsMs = 0;
bool haveTreatments = false;
bool reloadAfterGap = false;  // the first reading after a gap: reload the window for any filled-in readings
bool dirty = true;
int lastDrawnMinute = -1;
int appliedBrightness = -1;
uint32_t wakeUntilMs = 0;  // a tap lit the screen during night-off
int64_t liveEntriesWindow = 0;     // how many seconds the last full readings fetch covered
int64_t liveTreatmentsWindow = 0;  // and the last treatments fetch

// Looking back: the graph ends at histEnd (0 = live). Its data has its own buffers (PSRAM).
int64_t histEnd = 0;
int64_t histLoadedEnd = 0, histLoadedWindow = 0;  // what the history buffers hold
int64_t histFailedEnd = 0, histFailedWindow = 0;  // the last window that could not be fetched
ReadingBuffer* histReadings = nullptr;
TreatmentBuffer* histTreatments = nullptr;
BasalBuffer* histBasals = nullptr;
uint32_t lastTouchMs = 0;
uint32_t infoUntilMs = 0;  // the settings address shows under the clock until then (double tap the clock)
uint32_t clockTapMs = 0;   // a first tap on the clock, waiting to see if a second one follows
constexpr uint32_t DOUBLE_TAP_MS = 400;
String infoLine1;

constexpr uint32_t RETRY_MS = 60 * 1000UL;
constexpr uint32_t FULL_REFRESH_MS = 30 * 60 * 1000UL;
constexpr uint32_t TREATMENTS_MS = 5 * 60 * 1000UL;
constexpr int64_t READING_INTERVAL = 5 * 60;
constexpr int64_t READING_DELAY = 25;  // Gluroo publishes a little after the sensor reading
constexpr uint32_t LONG_PRESS_MS = 6000;
constexpr int64_t LOOKBACK_SECONDS = 6 * 3600;          // bells at the left edge need the hours before it
constexpr int64_t MAX_LOOKBACK_SECONDS = 30 * 86400LL;  // how far back swiping goes

int64_t windowSeconds() { return (int64_t)config.graphHours * 3600; }

// Settings fields on the "Setup" page.
char bufUrl[200], bufLow[6], bufHigh[6], bufUlow[6], bufUhigh[6], bufTz[48], bufH24[3], bufBright[5], bufNight[5],
    bufNStart[4], bufNEnd[4], bufFlip[3], bufTreat[3], bufIob[5], bufMmol[3], bufIsf[5], bufCr[5], bufCarbMin[5], bufStale[4], bufCPeak[5], bufIDia[5], bufIPeak[5], bufSched[96], bufFuture[3], bufForecast[3], bufHistIdle[6], bufVol[5], bufMic[3];
uint16_t schedSlots[48];  // scheduled basal per local half hour, u/hr x 100
WiFiManagerParameter pIntro("<p>Gluroo app &rarr; Settings &rarr; Global Connect &rarr; Nightscout: copy the URL and "
                            "the access token.</p>");
WiFiManagerParameter pUrl("url", "Gluroo URL (https://....ns.gluroo.com)", "", sizeof bufUrl - 1);
WiFiManagerParameter pToken("token", "Access token", "", 120, "type='password' placeholder='leave blank to keep the saved token'");
WiFiManagerParameter pLow("low", "Low target (mg/dL)", "", 4);
WiFiManagerParameter pHigh("high", "High target (mg/dL)", "", 4);
WiFiManagerParameter pUlow("ulow", "Urgent low (mg/dL, red)", "", 4);
WiFiManagerParameter pUhigh("uhigh", "Urgent high (mg/dL, red)", "", 4);
WiFiManagerParameter pMmol("mmol", "Show mmol/L (1 = yes, 0 = mg/dL)", "", 1);
WiFiManagerParameter pTz("tz", "Time zone (POSIX). US Central = CST6CDT,M3.2.0,M11.1.0; Eastern = EST5EDT,M3.2.0,M11.1.0",
                         "", sizeof bufTz - 1);
WiFiManagerParameter pH24("h24", "24-hour clock (1 = yes)", "", 1);
WiFiManagerParameter pBright("bright", "Brightness % (day)", "", 3);
WiFiManagerParameter pNight("nbright", "Brightness % at night (0 = off)", "", 3);
WiFiManagerParameter pNStart("nstart", "Night starts at hour (0-23)", "", 2);
WiFiManagerParameter pNEnd("nend", "Night ends at hour (same as start = no dimming)", "", 2);
WiFiManagerParameter pTreat("treat", "Show boluses, carbs and IOB (1 = yes)", "", 1);
WiFiManagerParameter pIob("iob", "Insulin action time for IOB (minutes)", "", 4);
WiFiManagerParameter pIsf("isf", "Correction factor, mg/dL per unit (for the estimated BG; 0 = hide it)", "", 4);
WiFiManagerParameter pCr("cr", "Carb ratio, grams per unit", "", 4);
WiFiManagerParameter pCarbMin("cabs", "Carb absorption time (minutes; absorption peaks at 40% of it)", "", 4);
WiFiManagerParameter pCPeak("cpeak", "Carbs absorb fastest at (minutes after eating)", "", 4);
WiFiManagerParameter pIDia("idia", "Insulin bell on the graph: action time (minutes)", "", 4);
WiFiManagerParameter pIPeak("ipeak", "Insulin bell: peak (minutes)", "", 4);
WiFiManagerParameter pSched("sched", "Scheduled basal, local time (e.g. 0:00=2.2,6:30=1.8,12:00=2.2)", "", sizeof bufSched - 1);
WiFiManagerParameter pFuture("future", "Graph shows the next 2 hours of carbs and insulin (1 = yes)", "", 1);
WiFiManagerParameter pForecastWarn(
    "<p style='border:2px solid #c00;background:#fee;color:#600;padding:6px'><b>&#9888; Forecast warning:</b> the "
    "forecast depends 100% on every carb you eat being logged in Gluroo. Carbs eaten but not logged (snacks, drinks, "
    "low treatments) are invisible to it, so it shows a <b>false downward trend every time</b>, and est. is just as "
    "low. If you don't log carbs reliably, set this to 0.</p>");
WiFiManagerParameter pForecast("forecast", "Forecast BG line over the next 2 hours from carbs minus insulin (1 = yes)", "", 1);
WiFiManagerParameter pHistIdle("histidle", "After swiping back to older data, return to now after (seconds)", "", 4);
WiFiManagerParameter pStale("stale", "Show BG as stale (NO NEW BG) after this many minutes", "", 2);
WiFiManagerParameter pMic("mic", "Listen for \"Hey Gluroo\" (1 = on). Heard on the display only, never recorded or sent", "", 1);
WiFiManagerParameter pVol("vol", "Speaker volume % (0 = silent). Tap the clock to hear the BG and insulin", "", 3);
WiFiManagerParameter pFlip("flip", "Turn the picture upside down (1 = yes)", "", 1);

// "0:00=2.2,6:30=1.8,12:00=2.2" -> 48 half-hour slots (u/hr x 100). False when nothing parses.
bool parseSchedule(const String& text, uint16_t* slots) {
    int startSlot[24];
    uint16_t rate[24];
    int n = 0;
    int pos = 0;
    while (pos < (int)text.length() && n < 24) {
        int comma = text.indexOf(',', pos);
        if (comma < 0) comma = text.length();
        const String part = text.substring(pos, comma);
        pos = comma + 1;
        const int eq = part.indexOf('='), colon = part.indexOf(':');
        if (eq < 0 || colon < 0 || colon > eq) continue;
        const int h = part.substring(0, colon).toInt(), m = part.substring(colon + 1, eq).toInt();
        const float r = part.substring(eq + 1).toFloat();
        if (h < 0 || h > 23 || m < 0 || m > 59 || r < 0 || r > 20) continue;
        startSlot[n] = (h * 60 + m) / 30;
        rate[n] = (uint16_t)lroundf(r * 100);
        n++;
    }
    if (n == 0) return false;
    for (int slot = 0; slot < 48; slot++) {
        int best = -1;  // the latest entry starting at or before this slot; before the first, the last one (wraps)
        for (int i = 0; i < n; i++) {
            if (startSlot[i] <= slot && (best < 0 || startSlot[i] >= startSlot[best])) best = i;
        }
        if (best < 0) {
            for (int i = 0; i < n; i++) {
                if (best < 0 || startSlot[i] > startSlot[best]) best = i;
            }
        }
        slots[slot] = rate[best];
    }
    return true;
}
bool haveSchedule = false;

// The setup hotspot's password: 10 random characters, made once and kept in NVS. It is shown on the
// screen while the hotspot is open. (It used to be derived from the chip ID, which the hotspot's own
// name gives away.)
String hotspotPassword() {
    Preferences p;
    p.begin("gluroo", false);
    String pass = p.getString("appass", "");
    if (pass.length() != 10) {
        static const char alphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";  // no 0/o, 1/l/i: easy to read
        pass = "";
        for (int i = 0; i < 10; i++) pass += alphabet[esp_random() % (sizeof alphabet - 1)];
        p.putString("appass", pass);
    }
    p.end();
    return pass;
}

int64_t utcNow() { return (int64_t)time(nullptr); }
bool clockSet() { return utcNow() > 1700000000; }

void fillParams() {
    auto num = [](char* buf, size_t n, int v) { snprintf(buf, n, "%d", v); };
    snprintf(bufUrl, sizeof bufUrl, "%s", config.url.c_str());
    num(bufLow, sizeof bufLow, config.limits.low);
    num(bufHigh, sizeof bufHigh, config.limits.high);
    num(bufUlow, sizeof bufUlow, config.limits.urgentLow);
    num(bufUhigh, sizeof bufUhigh, config.limits.urgentHigh);
    num(bufMmol, sizeof bufMmol, config.units == Units::MmolL);
    snprintf(bufTz, sizeof bufTz, "%s", config.timezone.c_str());
    num(bufH24, sizeof bufH24, config.use24h);
    num(bufBright, sizeof bufBright, config.brightness);
    num(bufNight, sizeof bufNight, config.nightBrightness);
    num(bufNStart, sizeof bufNStart, config.nightStart);
    num(bufNEnd, sizeof bufNEnd, config.nightEnd);
    num(bufTreat, sizeof bufTreat, config.treatments);
    num(bufIob, sizeof bufIob, config.iobMinutes);
    num(bufFlip, sizeof bufFlip, config.flip);
    num(bufIsf, sizeof bufIsf, config.isf);
    num(bufCr, sizeof bufCr, config.carbRatio);
    num(bufCarbMin, sizeof bufCarbMin, config.carbMinutes);
    num(bufStale, sizeof bufStale, config.staleMinutes);
    num(bufCPeak, sizeof bufCPeak, config.carbPeakMin);
    num(bufIDia, sizeof bufIDia, config.insulinDiaMin);
    num(bufIPeak, sizeof bufIPeak, config.insulinPeakMin);
    num(bufFuture, sizeof bufFuture, config.futureStrip);
    num(bufForecast, sizeof bufForecast, config.forecast);
    num(bufHistIdle, sizeof bufHistIdle, config.historyIdleSec);
    pHistIdle.setValue(bufHistIdle, 4);
    num(bufVol, sizeof bufVol, config.volume);
    pVol.setValue(bufVol, 3);
    num(bufMic, sizeof bufMic, config.microphone);
    pMic.setValue(bufMic, 1);
    snprintf(bufSched, sizeof bufSched, "%s", config.basalSchedule.c_str());
    pCPeak.setValue(bufCPeak, 4);
    pIDia.setValue(bufIDia, 4);
    pIPeak.setValue(bufIPeak, 4);
    pFuture.setValue(bufFuture, 1);
    pForecast.setValue(bufForecast, 1);
    pSched.setValue(bufSched, sizeof bufSched - 1);
    pStale.setValue(bufStale, 2);
    pIsf.setValue(bufIsf, 4);
    pCr.setValue(bufCr, 4);
    pCarbMin.setValue(bufCarbMin, 4);
    pUrl.setValue(bufUrl, sizeof bufUrl - 1);
    pToken.setValue("", 120);
    pLow.setValue(bufLow, 4);
    pHigh.setValue(bufHigh, 4);
    pUlow.setValue(bufUlow, 4);
    pUhigh.setValue(bufUhigh, 4);
    pMmol.setValue(bufMmol, 1);
    pTz.setValue(bufTz, sizeof bufTz - 1);
    pH24.setValue(bufH24, 1);
    pBright.setValue(bufBright, 3);
    pNight.setValue(bufNight, 3);
    pNStart.setValue(bufNStart, 2);
    pNEnd.setValue(bufNEnd, 2);
    pTreat.setValue(bufTreat, 1);
    pIob.setValue(bufIob, 4);
    pFlip.setValue(bufFlip, 1);
}

int clampInt(const char* s, int lo, int hi, int fallback) {
    if (s == nullptr || *s == '\0') return fallback;
    const int v = atoi(s);
    return v < lo ? lo : (v > hi ? hi : v);
}

void onSaveParams() {
    String url = pUrl.getValue();
    url.trim();
    const bool sourceChanged = url != config.url || strlen(pToken.getValue()) > 0;
    config.url = url;
    if (strlen(pToken.getValue()) > 0) {
        config.token = pToken.getValue();
        config.token.trim();
    }
    config.limits.low = clampInt(pLow.getValue(), 40, 200, config.limits.low);
    config.limits.high = clampInt(pHigh.getValue(), 80, 400, config.limits.high);
    config.limits.urgentLow = clampInt(pUlow.getValue(), 40, 100, config.limits.urgentLow);
    config.limits.urgentHigh = clampInt(pUhigh.getValue(), 150, 401, config.limits.urgentHigh);
    config.units = clampInt(pMmol.getValue(), 0, 1, 0) ? Units::MmolL : Units::MgDl;
    String tz = pTz.getValue();
    tz.trim();
    if (tz.length()) config.timezone = tz;
    config.use24h = clampInt(pH24.getValue(), 0, 1, config.use24h);
    config.brightness = clampInt(pBright.getValue(), 5, 100, config.brightness);
    config.nightBrightness = clampInt(pNight.getValue(), 0, 100, config.nightBrightness);
    config.nightStart = clampInt(pNStart.getValue(), 0, 23, config.nightStart);
    config.nightEnd = clampInt(pNEnd.getValue(), 0, 23, config.nightEnd);
    config.treatments = clampInt(pTreat.getValue(), 0, 1, config.treatments);
    config.iobMinutes = clampInt(pIob.getValue(), 120, 480, config.iobMinutes);
    config.flip = clampInt(pFlip.getValue(), 0, 1, config.flip);
    config.insulinDiaMin = clampInt(pIDia.getValue(), 120, 480, config.insulinDiaMin);
    config.insulinPeakMin = clampInt(pIPeak.getValue(), 30, config.insulinDiaMin * 2 / 5, config.insulinPeakMin);
    config.futureStrip = clampInt(pFuture.getValue(), 0, 1, config.futureStrip);
    config.forecast = clampInt(pForecast.getValue(), 0, 1, config.forecast);
    {
        String sc = pSched.getValue();
        sc.trim();
        if (sc.length()) config.basalSchedule = sc;
    }
    config.staleMinutes = clampInt(pStale.getValue(), 6, 60, config.staleMinutes);
    config.historyIdleSec = clampInt(pHistIdle.getValue(), 10, 3600, config.historyIdleSec);
    config.volume = clampInt(pVol.getValue(), 0, 100, config.volume);
    audio::setVolume(config.volume);
    config.microphone = clampInt(pMic.getValue(), 0, 1, config.microphone);
    audio::setMic(config.microphone);
    wake::setEnabled(config.microphone);
    config.isf = clampInt(pIsf.getValue(), 0, 400, config.isf);
    config.carbRatio = clampInt(pCr.getValue(), 1, 150, config.carbRatio);
    config.carbMinutes = clampInt(pCarbMin.getValue(), 60, 480, config.carbMinutes);
    config.carbPeakMin = clampInt(pCPeak.getValue(), 15, config.carbMinutes * 2 / 5, config.carbPeakMin);
    config.save();
    haveSchedule = parseSchedule(config.basalSchedule, schedSlots);
    fillParams();
    setenv("TZ", config.timezone.c_str(), 1);
    tzset();
    if (sourceChanged) {
        readings.clear();
        treatments.clear();
        basals.clear();
        onBoardIob = onBoardCob = gluroo::NO_VALUE;
        haveTreatments = false;
        haveResult = false;
    }
    tokenRejected = false;
    nextFetchMs = millis();
    appliedBrightness = -1;
    dirty = true;
    Serial.println("[settings] saved");
}

void setMessage(ScreenMode mode, const String& t, const String& a, const String& b, const String& c) {
    if (screen.mode != mode || title != t || line1 != a || line2 != b || line3 != c) dirty = true;
    screen.mode = mode;
    title = t;
    line1 = a;
    line2 = b;
    line3 = c;
}

void onConnected() {
    online = true;
    configTzTime(config.timezone.c_str(), "pool.ntp.org", "time.google.com");
    if (MDNS.begin("gluroo-display")) MDNS.addService("http", "tcp", 80);
    wm.startWebPortal();
    nextFetchMs = millis();
    Serial.printf("[wifi] connected, settings at http://%s/\n", WiFi.localIP().toString().c_str());
}

void fetch() {
    const uint32_t nowMs = millis();
    const int64_t window = windowSeconds();
    const bool full = readings.empty() || nowMs - lastFullFetchMs > FULL_REFRESH_MS || liveEntriesWindow < window || reloadAfterGap;
    const int64_t latestBefore = readings.empty() ? 0 : readings.latest().epoch;
    const bool inGap = latestBefore != 0 && utcNow() - latestBefore > 10 * 60;
    // ~125 readings per 6 hours from Gluroo, with room to spare.
    const int fullCount = config.graphHours * 25 + 10 > (int)MAX_READINGS ? (int)MAX_READINGS : config.graphHours * 25 + 10;
    gluroo::Result r = gluroo::fetchEntries(config, full ? fullCount : 6, readings);
    const size_t reposts = readings.dropReposts();  // never let a re-posted old value pass as new
    const bool newReading = r == gluroo::Result::Ok && !readings.empty() && readings.latest().epoch != latestBefore;
    if (r == gluroo::Result::Ok && full) {
        lastFullFetchMs = nowMs;
        liveEntriesWindow = window;
        reloadAfterGap = false;
    }
    // Data is flowing again after a gap (the phone came back in range and uploaded its backlog).
    if (newReading && inGap && !full) reloadAfterGap = true;
    if (r == gluroo::Result::Ok && config.treatments &&
        (newReading || !haveTreatments || nowMs - lastTreatmentsMs > TREATMENTS_MS || liveTreatmentsWindow < window)) {
        const gluroo::Result t = gluroo::fetchTreatments(config, utcNow() - window - LOOKBACK_SECONDS, treatments, basals);
        if (t == gluroo::Result::Ok) {
            haveTreatments = true;
            lastTreatmentsMs = nowMs;
            liveTreatmentsWindow = window;
        }
        int iob = gluroo::NO_VALUE, cob = gluroo::NO_VALUE;
        if (gluroo::fetchOnBoard(config, iob, cob) == gluroo::Result::Ok) {
            onBoardIob = iob;
            onBoardCob = cob;
            onBoardMs = nowMs;
        }
    }
    Serial.printf("[gluroo] %s (HTTP %d), %u readings (latest %d min old, %u re-posts dropped), %u treatments, %u basals, iob %d, heap %u, psram %u\n",
                  gluroo::describe(r), gluroo::lastHttpStatus(), (unsigned)readings.size(),
                  readings.empty() ? -1 : (int)((utcNow() - readings.latest().epoch) / 60), (unsigned)reposts,
                  (unsigned)treatments.size(), (unsigned)basals.size(), onBoardIob, (unsigned)ESP.getFreeHeap(),
                  (unsigned)ESP.getFreePsram());
    if (r != lastResult || !haveResult || newReading) dirty = true;
    lastResult = r;
    haveResult = true;
    if (r == gluroo::Result::BadToken) tokenRejected = true;
    readings.dropOlderThan(utcNow() - window - 600);

    // Next fetch: just after the next expected reading, or a minute from now.
    uint32_t wait = RETRY_MS;
    if (r == gluroo::Result::Ok && !readings.empty()) {
        const int64_t due = readings.latest().epoch + READING_INTERVAL + READING_DELAY - utcNow();
        if (due > 30 && due < (int64_t)READING_INTERVAL + READING_DELAY) wait = (uint32_t)due * 1000UL;
        if (due <= 30 && due > -60) wait = 30 * 1000UL;
    }
    if (reloadAfterGap) wait = 2000;
    nextFetchMs = millis() + wait;
}

bool isNight(int hour) {
    if (config.nightStart == config.nightEnd) return false;
    if (config.nightStart < config.nightEnd) return hour >= config.nightStart && hour < config.nightEnd;
    return hour >= config.nightStart || hour < config.nightEnd;
}

void updateBrightness(bool clockOk, int hour) {
    int want = clockOk && isNight(hour) ? config.nightBrightness : config.brightness;
    if (want == 0 && wakeUntilMs != 0 && (int32_t)(millis() - wakeUntilMs) < 0) want = config.brightness;
    if (want != appliedBrightness) {
        panel::setBrightness(want);
        appliedBrightness = want;
    }
}

// Data for the window being looked back at: readings in it, treatments from 6 hours before it.
void fetchHistory() {
    const int64_t end = histEnd, window = windowSeconds();
    histReadings->clear();
    const gluroo::Result a = gluroo::fetchEntries(config, MAX_READINGS, *histReadings, end - window, end + 1);
    histReadings->dropReposts();
    gluroo::Result b = gluroo::Result::Ok;
    if (a == gluroo::Result::Ok && config.treatments) {
        b = gluroo::fetchTreatments(config, end - window - LOOKBACK_SECONDS, *histTreatments, *histBasals, end + 1);
    }
    const bool ok = a == gluroo::Result::Ok && b == gluroo::Result::Ok;
    if (ok) {
        histLoadedEnd = end;
        histLoadedWindow = window;
    } else {
        histFailedEnd = end;
        histFailedWindow = window;
    }
    Serial.printf("[history] %dh window ending %lld: %s, %u readings, %u treatments, %u basals\n", config.graphHours,
                  (long long)end, ok ? "ok" : "failed", (unsigned)histReadings->size(), (unsigned)histTreatments->size(),
                  (unsigned)histBasals->size());
    dirty = true;
}

HistoryState historyState() {
    if (histEnd == 0) return HistoryState::Ready;
    if (histLoadedEnd == histEnd && histLoadedWindow == windowSeconds()) return HistoryState::Ready;
    if (histFailedEnd == histEnd && histFailedWindow == windowSeconds()) return HistoryState::Failed;
    return HistoryState::Loading;
}

void onTap(int16_t x, int16_t y) {
    Serial.printf("[touch] tap at %d,%d\n", x, y);
    if (screen.mode != ScreenMode::Glucose) return;
    if (config.view == 1) {  // large number: any tap brings the graph back
        config.view = 0;
    } else {
        const HitAreas& h = lastHitAreas();
        if (histEnd != 0 && h.now.contains(x, y)) {
            histEnd = 0;
            dirty = true;
            return;
        }
        if (h.clock.contains(x, y)) {  // one tap speaks; a double tap shows the settings address for a minute
            if (clockTapMs != 0 && millis() - clockTapMs < DOUBLE_TAP_MS) {
                clockTapMs = 0;
                infoUntilMs = infoUntilMs ? 0 : millis() + 60000UL;
                dirty = true;
            } else {
                clockTapMs = millis();
            }
            return;
        }
        if (h.carbs.contains(x, y)) {
            config.showCarbs = !config.showCarbs;
        } else if (h.insulin.contains(x, y)) {
            config.showInsulin = !config.showInsulin;
        } else if (h.value.contains(x, y)) {
            config.view = 1;
        } else if (h.graph.contains(x, y)) {
            if (historyState() == HistoryState::Failed) {
                histFailedEnd = 0;  // try that window again
            } else {
                config.graphHours = config.graphHours == 6 ? 12 : (config.graphHours == 12 ? 24 : 6);
                if (histEnd == 0 && liveEntriesWindow < windowSeconds()) nextFetchMs = millis();  // more data now
            }
        } else {
            return;
        }
    }
    config.save();
    dirty = true;
}

// Right: the window before this one; left: the next one, up to now.
void onSwipe(bool right, int16_t y) {
    Serial.printf("[touch] swipe %s at y %d\n", right ? "right" : "left", y);
    if (screen.mode != ScreenMode::Glucose || config.view == 1 || !clockSet()) return;
    if (y < lastHitAreas().graph.y0) return;  // only on the graph
    const int64_t now = utcNow(), window = windowSeconds();
    if (right) {
        histEnd = (histEnd ? histEnd : now) - window;
        if (histEnd < now - MAX_LOOKBACK_SECONDS) histEnd += window;
    } else {
        if (histEnd == 0) return;
        histEnd += window;
        if (histEnd >= now - 60) histEnd = 0;
    }
    dirty = true;
}

void handleTouch() {
    static bool wasDown = false;
    static uint32_t downAt = 0;
    static bool longFired = false;
    static uint32_t lastPoll = 0;
    static int16_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;  // where the finger went down and where it is now
    static uint32_t reportsAtDown = 0;
    if (millis() - lastPoll < 20) return;
    lastPoll = millis();
    const bool down = touch::pressed();
    if (down) {
        int16_t x, y;
        touch::position(config.flip, x, y);
        if (!wasDown) {
            downAt = millis();
            longFired = false;
            reportsAtDown = touch::reportCount();
            x0 = x;
            y0 = y;
        }
        x1 = x;
        y1 = y;
    }
    const int dx = x1 - x0, dy = y1 - y0;
    const bool still = abs(dx) < 30 && abs(dy) < 30;
    if (down && still && !longFired && millis() - downAt > LONG_PRESS_MS) {
        longFired = true;
        Serial.println("[touch] long press: opening setup hotspot");
        wm.stopWebPortal();
        wm.setConfigPortalTimeout(600);
        portalByUser = true;
        wm.startConfigPortal(apName.c_str(), apPass.c_str());
        online = false;
        dirty = true;
    }
    if (!down && wasDown) {
        Serial.printf("[touch] down %d,%d up %d,%d after %u ms, %u reports\n", x0, y0, x1, y1, (unsigned)(millis() - downAt),
                      (unsigned)(touch::reportCount() - reportsAtDown));
    }
    if (!down && wasDown && !longFired) {
        lastTouchMs = millis();
        if (appliedBrightness == 0) {  // backlight off at night: a touch only lights the screen for 15 s
            wakeUntilMs = millis() + 15000;
        } else if (abs(dx) >= 50 && abs(dx) > 2 * abs(dy)) {
            onSwipe(dx > 0, y0);
        } else if (still && millis() - downAt < 1500) {
            onTap(x0, y0);
        }
    }
    wasDown = down;
}

void buildScreen(bool clockOk, const struct tm& lt) {
    screen.clockValid = clockOk;
    screen.now = utcNow();
    screen.hour = lt.tm_hour;
    screen.minute = lt.tm_min;
    screen.use24h = config.use24h;
    screen.limits = config.limits;
    screen.units = config.units;
    screen.readings = &readings;
    screen.treatments = config.treatments && haveTreatments ? &treatments : nullptr;
    screen.basals = config.treatments && haveTreatments ? &basals : nullptr;
    screen.iobMinutes = config.iobMinutes;
    screen.carbMinutes = config.carbMinutes;
    screen.carbPeakMin = config.carbPeakMin;
    screen.insulinDiaMin = config.insulinDiaMin;
    screen.insulinPeakMin = config.insulinPeakMin;
    screen.schedCenti = haveSchedule ? schedSlots : nullptr;
    screen.insulinCurve = true;
    screen.futureMinutes = config.futureStrip ? 120 : 0;
    screen.predictCurve = config.forecast;
    screen.isf = config.isf;
    screen.carbRatio = config.carbRatio;
    screen.haveOnBoard = config.treatments && onBoardIob != gluroo::NO_VALUE;
    screen.iobCenti = onBoardIob;
    screen.onBoardStale = screen.haveOnBoard && millis() - onBoardMs > 10 * 60 * 1000UL;
    screen.staleMinutes = config.staleMinutes;
    screen.cobGrams = onBoardCob == gluroo::NO_VALUE ? -1 : onBoardCob;
    {
        // UTC offset from the local and UTC breakdowns of the same moment (newlib has no tm_gmtoff).
        time_t t0 = (time_t)screen.now;
        struct tm g;
        gmtime_r(&t0, &g);
        int32_t off = (lt.tm_hour - g.tm_hour) * 3600 + (lt.tm_min - g.tm_min) * 60;
        if (off > 14 * 3600) off -= 86400;   // local and UTC fall on different days
        if (off < -12 * 3600) off += 86400;
        screen.utcOffset = off;
    }
    screen.view = config.view == 1 ? View::LargeValue : View::ValueAndGraph;
    screen.windowSeconds = windowSeconds();
    screen.viewEnd = histEnd;
    screen.history = historyState();
    const bool histReady = histEnd != 0 && screen.history == HistoryState::Ready;
    screen.graphReadings = histReady ? histReadings : nullptr;
    screen.graphTreatments = histReady ? histTreatments : nullptr;
    screen.graphBasals = histReady ? histBasals : nullptr;
    if (infoUntilMs && (int32_t)(millis() - infoUntilMs) >= 0) {
        infoUntilMs = 0;
        dirty = true;
    }
    if (infoUntilMs && WiFi.status() == WL_CONNECTED) {
        infoLine1 = "http://" + WiFi.localIP().toString();
        screen.infoLine1 = infoLine1.c_str();
        screen.infoLine2 = "gluroo-display.local";
    } else {
        screen.infoLine1 = screen.infoLine2 = nullptr;
    }
    screen.showCarbs = config.showCarbs;
    screen.showInsulin = config.showInsulin;
    screen.fetchProblem = haveResult && lastResult != gluroo::Result::Ok;
    {
        // The microphone icon: gray while listening, green for a few seconds after "Hey Gluroo".
        const uint32_t heard = wake::lastHeardMs();
        const Mic mic = !wake::enabled() ? Mic::Off
                        : (heard && (millis() - heard < 4000 || audio::speaking())) ? Mic::Heard
                                                                                    : Mic::Listening;
        if (mic != screen.mic) dirty = true;
        screen.mic = mic;
    }

    if (wm.getConfigPortalActive()) {
        setMessage(ScreenMode::Setup, "Set up Gluroo Display", "Join WiFi  " + apName, "password  " + apPass,
                   "then open http://10.42.0.1");
    } else if (WiFi.status() != WL_CONNECTED) {
        setMessage(ScreenMode::Connecting, "Connecting to WiFi", WiFi.SSID(), "", "Hold the screen 6 s for setup");
    } else if (!config.hasSource()) {
        setMessage(ScreenMode::Setup, "Add your Gluroo link", "Open  http://" + WiFi.localIP().toString(),
                   "or  http://gluroo-display.local", "Setup: Gluroo URL + token");
    } else if (tokenRejected) {
        setMessage(ScreenMode::Error, "Gluroo rejected the token", "Check the token in Gluroo's Global Connect,",
                   "then enter it at http://" + WiFi.localIP().toString(), "");
    } else if (!clockOk) {
        setMessage(ScreenMode::Waiting, "Setting the clock", "", "", "");
    } else if (readings.empty()) {
        setMessage(ScreenMode::Waiting, haveResult ? gluroo::describe(lastResult) : "Loading Gluroo data",
                   haveResult && lastResult != gluroo::Result::Ok ? "Retrying every minute" : "", "", "");
        if (haveResult && lastResult != gluroo::Result::Ok) screen.mode = ScreenMode::Error;
    } else {
        if (screen.mode != ScreenMode::Glucose) dirty = true;
        screen.mode = ScreenMode::Glucose;
    }
    screen.title = title.c_str();
    screen.line1 = line1.c_str();
    screen.line2 = line2.c_str();
    screen.line3 = line3.c_str();
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.printf("\nGluroo Display %s, PSRAM %u bytes free\n", GLUROO_DISPLAY_VERSION, (unsigned)ESP.getFreePsram());

    panel::begin();
    frame = new GFXcanvas16(panel::WIDTH, panel::HEIGHT);  // 300 KB: lands in PSRAM
    if (frame->getBuffer() == nullptr) Serial.println("[display] no memory for the frame buffer");
    Serial.printf("[touch] %s\n", touch::begin() ? "ok" : "not answering");

    config.load();
    audio::setVolume(config.volume);
    Serial.printf("[audio] %s\n", audio::begin() ? "ok" : "codec not answering");
    Serial.printf("[wake] %s\n", wake::begin() ? "ready" : "not available");
    audio::setMic(config.microphone);
    wake::setEnabled(config.microphone);
    // ~20 KB together: in PSRAM (allocations this size go there).
    histReadings = new ReadingBuffer;
    histTreatments = new TreatmentBuffer;
    histBasals = new BasalBuffer;
    haveSchedule = parseSchedule(config.basalSchedule, schedSlots);
    setenv("TZ", config.timezone.c_str(), 1);
    tzset();
    panel::setBrightness(config.brightness);

    const uint64_t mac = ESP.getEfuseMac();
    char id[8];
    snprintf(id, sizeof id, "%06x", (unsigned)((mac >> 24) & 0xFFFFFF));
    apName = String("GlurooDisplay-") + id;
    apPass = hotspotPassword();

    screen.mode = ScreenMode::Connecting;
    title = "Connecting to WiFi";
    screen.title = title.c_str();
    renderScreen(*frame, u8, screen);
    panel::push(frame->getBuffer(), config.flip);

    WiFi.mode(WIFI_STA);
    WiFi.setHostname("gluroo-display");
    fillParams();
    for (WiFiManagerParameter* p : {&pIntro, &pUrl, &pToken, &pLow, &pHigh, &pUlow, &pUhigh, &pMmol, &pTz, &pH24, &pBright,
                                    &pNight, &pNStart, &pNEnd, &pTreat, &pIob, &pIsf, &pCr, &pCarbMin, &pCPeak, &pIDia, &pIPeak, &pSched, &pFuture, &pForecastWarn, &pForecast, &pHistIdle, &pStale, &pVol, &pMic, &pFlip}) {
        wm.addParameter(p);
    }
    const char* menu[] = {"wifi", "param", "info", "restart"};
    wm.setMenu(menu, 4);
    wm.setParamsPage(true);
    wm.setTitle("Gluroo Display");
    wm.setSaveParamsCallback(onSaveParams);
    wm.setConfigPortalBlocking(false);
    wm.setConnectTimeout(60);
    // Its own subnet: the default 192.168.4.1 clashes with home networks on 192.168.4.x, and with both
    // the hotspot and the home network up the display's traffic went out the wrong interface.
    wm.setAPStaticIPConfig(IPAddress(10, 42, 0, 1), IPAddress(10, 42, 0, 1), IPAddress(255, 255, 255, 0));
    wm.setDebugOutput(false);
    // With WiFi already saved, a failed join (router busy, slow DHCP) must not leave the display on the
    // setup hotspot: close it after 3 minutes and keep retrying the saved network (see loop()).
    if (wm.getWiFiIsSaved()) wm.setConfigPortalTimeout(180);
    portalByUser = !wm.getWiFiIsSaved();
    if (wm.autoConnect(apName.c_str(), apPass.c_str())) onConnected();
}

// Retries the saved network every 20 s while offline and no setup hotspot is open.
void keepWifi() {
    static uint32_t lastBegin = 0;
    if (WiFi.status() == WL_CONNECTED || wm.getConfigPortalActive() || !wm.getWiFiIsSaved()) return;
    if (millis() - lastBegin < 20000) return;
    lastBegin = millis();
    Serial.println("[wifi] retrying the saved network");
    WiFi.mode(WIFI_STA);
    WiFi.begin();
}

// Tapping the clock: the latest BG and insulin on board, by the same rules as the screen.
void speakNow() {
    speech::Facts f;
    f.haveReading = !readings.empty() && clockSet();
    if (f.haveReading) {
        const Reading& r = readings.latest();
        f.mgdl = r.mgdl;
        f.trend = r.trend;
        const int64_t age = utcNow() - r.epoch;
        f.ageMinutes = age < 0 ? 0 : (int)(age / 60);
    }
    f.staleMinutes = config.staleMinutes;
    f.units = config.units;
    f.fetchProblem = haveResult && lastResult != gluroo::Result::Ok;
    f.haveIob = config.treatments && onBoardIob != gluroo::NO_VALUE;
    f.iobStale = f.haveIob && millis() - onBoardMs > 10 * 60 * 1000UL;
    f.iobCenti = onBoardIob;
    const speech::Sentence s = speech::bgAndInsulin(f);
    const bool ok = audio::say(s);
    Serial.printf("[voice] %s: %u clips (BG %d, %d min old, IOB %d)\n", ok ? "speaking" : "not speaking",
                  (unsigned)s.count, f.mgdl, f.ageMinutes, f.iobCenti);
}

void loop() {
    wm.process();
    // The hotspot opened only because a join was slow: once the saved network is up, close it.
    if (wm.getConfigPortalActive() && !portalByUser && WiFi.status() == WL_CONNECTED) {
        Serial.println("[wifi] joined the saved network: closing the setup hotspot");
        wm.stopConfigPortal();
        WiFi.mode(WIFI_STA);
    }
    if (!wm.getConfigPortalActive()) portalByUser = false;
    keepWifi();
    if (!online && WiFi.status() == WL_CONNECTED && !wm.getConfigPortalActive()) onConnected();
    if (online && WiFi.status() != WL_CONNECTED) dirty = true;
    handleTouch();
    if (wake::heard()) speakNow();
    if (clockTapMs != 0 && millis() - clockTapMs >= DOUBLE_TAP_MS) {
        clockTapMs = 0;
        speakNow();
    }

    const bool clockOk = clockSet();
    if (online && clockOk && config.hasSource() && !tokenRejected && WiFi.status() == WL_CONNECTED &&
        (int32_t)(millis() - nextFetchMs) >= 0) {
        fetch();
    }

    time_t t = time(nullptr);
    struct tm lt;
    localtime_r(&t, &lt);
    updateBrightness(clockOk, lt.tm_hour);
    buildScreen(clockOk, lt);
    if (lt.tm_min != lastDrawnMinute) dirty = true;
    static bool lastFlip = config.flip;
    if (config.flip != lastFlip) {
        lastFlip = config.flip;
        dirty = true;
    }
    if (dirty && frame->getBuffer() != nullptr) {
        renderScreen(*frame, u8, screen);
        panel::push(frame->getBuffer(), config.flip);
        lastDrawnMinute = lt.tm_min;
        dirty = false;
    }
    // Looking back: fetch that window's data once "Loading..." is on screen; back to now when left alone.
    if (histEnd != 0 && millis() - lastTouchMs > config.historyIdleSec * 1000UL) {
        histEnd = 0;
        dirty = true;
    } else if (!dirty && historyState() == HistoryState::Loading && online && clockOk && config.hasSource() &&
               !tokenRejected && WiFi.status() == WL_CONNECTED) {
        fetchHistory();
    }
    delay(10);
}
