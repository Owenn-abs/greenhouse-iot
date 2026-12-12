#include <esp_timer.h>
#include "sensors.h"

TimeMs clockMs() {
    return esp_timer_get_time() / 1000;
}

void beginSensors() {
    beginLightSensor();
    beginProbe();
    beginSoilSensor();
}

void readSensorsIfDue(Readings& sensors) {
    static TimeMs nextSample = 0;
    static TimeMs nextDiagnostic = 0;
    const TimeMs now = clockMs();
    if (now < nextSample) {
        return;
    }

    sensors.started = now;
    nextSample = now + 2000;
    const bool diagnose = !GH_DRIVE_LOADS && now >= nextDiagnostic;
    if (diagnose) {
        nextDiagnostic = now + 10000;
    }

    sensors.light = readLight(diagnose);
    if (!readProbe(sensors)) {
        // Drop stale temperature and humidity readings if the RS485 poll fails.
        sensors.zone3Rh = NAN;
        sensors.zone3Temp = NAN;
        ++sensors.modbusErrors;
    }
    if (GH_SOIL_CONNECTED) {
        readSoil(sensors, diagnose);
    }
}
