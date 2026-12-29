// User settings, kept in NVS (Preferences). WiFi credentials are kept by WiFiManager/the WiFi stack.
#pragma once

#include <Arduino.h>

#include "Glucose.h"

struct Config {
    String url;     // Gluroo Global Connect URL, e.g. https://abc123.ns.gluroo.com (a ?token=... is accepted)
    String token;   // access token (optional when it is in the URL)
    Units units = Units::MgDl;
    Limits limits;  // low/high drive the colours and the green band
    String timezone = "CST6CDT,M3.2.0,M11.1.0";  // POSIX TZ, default US Central
    bool use24h = false;
    uint8_t brightness = 80;       // percent
    uint8_t nightBrightness = 15;  // percent, 0 = backlight off
    uint8_t nightStart = 22;       // hour; nightStart == nightEnd turns dimming off
    uint8_t nightEnd = 6;
    bool flip = false;             // turn the picture 180 degrees
    bool treatments = true;        // boluses, carbs and IOB
    uint16_t iobMinutes = 300;     // insulin action time for IOB
    uint16_t carbMinutes = 300;    // active carbs absorb linearly over this
    uint16_t isf = 35;             // correction factor, mg/dL per unit (0 = hide the estimated BG)
    uint16_t carbRatio = 5;        // grams per unit
    uint16_t carbPeakMin = 60;     // carbs absorb fastest this long after eating
    uint16_t insulinDiaMin = 240;  // the insulin bell on the graph
    uint16_t insulinPeakMin = 75;
    // Scheduled basal (local time), for the effective-insulin bell and the dashed line. Pump profile.
    String basalSchedule = "0:00=2.2,6:30=1.8,12:00=2.2,17:00=2.2,22:00=2.1";
    bool futureStrip = true;       // graph continues 2 hours past now for the bells
    bool forecast = true;          // forecast BG line in the future strip; "est." comes from it
    uint8_t staleMinutes = 15;     // BG older than this is shown as stale ("NO NEW BG")
    uint8_t view = 0;              // last view chosen by tapping
    uint8_t graphHours = 6;        // graph window: 6, 12 or 24 (tap the graph)
    bool showCarbs = true;         // carb bell on the graph (tap COB)
    bool showInsulin = true;       // insulin bell on the graph (tap IOB)
    uint16_t historyIdleSec = 60;  // looking back returns to now after this long untouched
    uint8_t volume = 90;           // speaker, percent; 0 = silent
    bool microphone = false;       // listen for "Hey Gluroo"; off unless turned on

    bool hasSource() const { return url.length() > 0; }
    void load();
    void save() const;
};

extern Config config;
