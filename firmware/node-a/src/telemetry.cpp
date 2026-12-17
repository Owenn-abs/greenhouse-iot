#include <Arduino.h>
#include <ArduinoJson.h>
#include <atomic>
#include "telemetry.h"
#include "network.h"

namespace {
std::atomic<bool> reportRequested{true};

void addWaterData(JsonObject root, const Controller& state, TimeMs now) {
    const bool valid = state.waterValid(now);
    root["water_level_valid"] = valid;
    root["tank_water_available"] = state.available(now);
    if (valid) {
        root["water_level_pct"] = state.water;
        root["tank_refill_needed"] = state.distance >= GH_REFILL_CM;
    }
    // Keep the raw distance available for calibration even when the percentage is unknown.
    if (now - state.measured < GH_WATER_FRESH_MS && std::isfinite(state.distance)) {
        root["water_distance_cm"] = state.distance;
    }
}

void addSensorData(JsonObject root, const Readings& sensors, TimeMs now) {
    const bool fresh = sensors.started && now - sensors.started < 5000;
    if (fresh && std::isfinite(sensors.light)) {
        root["light"] = sensors.light;
    }
    if (fresh && std::isfinite(sensors.zone3Rh)) {
        root["zone3_humidity"] = sensors.zone3Rh;
        root["zone3_temperature"] = sensors.zone3Temp;
    }
    root["modbus_errors"] = sensors.modbusErrors;
    if (fresh && sensors.soilRaw >= 0) {
        root["soil_raw"] = sensors.soilRaw;
        root["soil_in_air"] = sensors.soilInAir();
    }
    const bool soilValid = fresh && std::isfinite(sensors.soilPct);
    root["soil_valid"] = soilValid;
    if (soilValid) {
        root["soil_moisture"] = sensors.soilPct;
    }
}

void report(const Controller& state, const Readings& sensors, TimeMs now) {
    static uint32_t seq = 0;
    JsonDocument doc;
    JsonObject root = doc.to<JsonObject>();

    root["seq"] = ++seq;
    populateStateFields(root, state, sensors, now);

    char json[768];
    if (!doc.overflowed() && serializeJson(doc, json, sizeof(json)) < sizeof(json)) {
        Serial.println(json);
        publishTelemetry(json);
    }
}
} // namespace

void populateStateFields(JsonObject root, const Controller& state, const Readings& sensors, TimeMs now) {
    root["pump"] = int(state.pump);
    root["fan"] = int(state.fan);
    root["mode"] = state.automatic ? "auto" : "manual";
    root["simulated"] = false;  // The pump and fan outputs are live in both builds.
    root["demo_soil_pct"] = GH_DEMO_MODE ? state.demo.percent(state.pump, now) : -1;
    addWaterData(root, state, now);
    addSensorData(root, sensors, now);
}

void requestTelemetry() {
    reportRequested = true;
}

void reportIfDue(const Controller& state, const Readings& sensors, unsigned periodSeconds) {
    static TimeMs lastReport = 0;
    static uint32_t lastRevision = 0;
    const TimeMs now = clockMs();
    const bool stateChanged = state.revision != lastRevision;
    const TimeMs interval = GH_DEMO_MODE ? 1000ULL : periodSeconds * 1000ULL;
    const bool periodElapsed = now - lastReport >= interval;
    if (reportRequested.exchange(false) || stateChanged || periodElapsed) {
        report(state, sensors, now);
        lastReport = now;
        lastRevision = state.revision;
    }
}
