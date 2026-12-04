#include "Config.h"

#include <Preferences.h>

Config config;

namespace {
constexpr const char* NS = "gluroo";
}

void Config::load() {
    Preferences p;
    p.begin(NS, true);
    url = p.getString("url", url);
    token = p.getString("token", token);
    units = p.getUChar("units", 0) ? Units::MmolL : Units::MgDl;
    limits.urgentLow = p.getShort("ulow", limits.urgentLow);
    limits.low = p.getShort("low", limits.low);
    limits.high = p.getShort("high", limits.high);
    limits.urgentHigh = p.getShort("uhigh", limits.urgentHigh);
    timezone = p.getString("tz", timezone);
    use24h = p.getBool("h24", use24h);
    brightness = p.getUChar("bright", brightness);
    nightBrightness = p.getUChar("nbright", nightBrightness);
    nightStart = p.getUChar("nstart", nightStart);
    nightEnd = p.getUChar("nend", nightEnd);
    flip = p.getBool("flip", flip);
    treatments = p.getBool("treat", treatments);
    iobMinutes = p.getUShort("iob", iobMinutes);
    carbMinutes = p.getUShort("cabs", carbMinutes);
    isf = p.getUShort("isf", isf);
    carbRatio = p.getUShort("cr", carbRatio);
    staleMinutes = p.getUChar("stale", staleMinutes);
    carbPeakMin = p.getUShort("cpeak", carbPeakMin);
    insulinDiaMin = p.getUShort("idia", insulinDiaMin);
    insulinPeakMin = p.getUShort("ipeak", insulinPeakMin);
    basalSchedule = p.getString("sched", basalSchedule);
    futureStrip = p.getBool("future", futureStrip);
    forecast = p.getBool("forecast", forecast);
    view = p.getUChar("view", view);
    graphHours = p.getUChar("ghours", graphHours);
    if (graphHours != 6 && graphHours != 12 && graphHours != 24) graphHours = 6;
    showCarbs = p.getBool("scarb", showCarbs);
    showInsulin = p.getBool("sins", showInsulin);
    historyIdleSec = p.getUShort("histidle", historyIdleSec);
    volume = p.getUChar("spkvol", volume);  // early test builds kept "vol" on a quieter scale
    microphone = p.getBool("mic", microphone);
    p.end();
}

void Config::save() const {
    Preferences p;
    p.begin(NS, false);
    p.putString("url", url);
    p.putString("token", token);
    p.putUChar("units", units == Units::MmolL ? 1 : 0);
    p.putShort("ulow", limits.urgentLow);
    p.putShort("low", limits.low);
    p.putShort("high", limits.high);
    p.putShort("uhigh", limits.urgentHigh);
    p.putString("tz", timezone);
    p.putBool("h24", use24h);
    p.putUChar("bright", brightness);
    p.putUChar("nbright", nightBrightness);
    p.putUChar("nstart", nightStart);
    p.putUChar("nend", nightEnd);
    p.putBool("flip", flip);
    p.putBool("treat", treatments);
    p.putUShort("iob", iobMinutes);
    p.putUShort("cabs", carbMinutes);
    p.putUShort("isf", isf);
    p.putUShort("cr", carbRatio);
    p.putUChar("stale", staleMinutes);
    p.putUShort("cpeak", carbPeakMin);
    p.putUShort("idia", insulinDiaMin);
    p.putUShort("ipeak", insulinPeakMin);
    p.putString("sched", basalSchedule);
    p.putBool("future", futureStrip);
    p.putBool("forecast", forecast);
    p.putUChar("view", view);
    p.putUChar("ghours", graphHours);
    p.putBool("scarb", showCarbs);
    p.putBool("sins", showInsulin);
    p.putUShort("histidle", historyIdleSec);
    p.putUChar("spkvol", volume);
    p.putBool("mic", microphone);
    p.end();
}
