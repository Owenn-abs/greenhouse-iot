#include <Arduino.h>
#include "config.h"
#include "sensors.h"

void beginSoilSensor() {
    if (GH_SOIL_CONNECTED) {
        analogReadResolution(12);
        pinMode(GH_PIN_SOIL, INPUT);
    }
}

static float soilPercent(int raw, int dry, int wet) {
    const bool calibrated = dry >= 0 && dry <= 4095 && wet >= 0 && wet <= 4095 && dry != wet;
    if (!calibrated || raw <= 0 || raw >= 4095) {
        return NAN;
    }

    // Wetter soil gives lower ADC readings. Clamp the very wet range to 100%.
    if (dry > wet && raw < wet && raw >= GH_SOIL_WET_MIN_ADC) {
        return 100.0f;
    }
    if (raw < min(dry, wet) || raw > max(dry, wet)) {
        return NAN;
    }
    return 100.0f * (raw - dry) / (wet - dry);
}

void readSoil(Readings& sensors, bool diagnose) {
    sensors.soilRaw = analogRead(GH_PIN_SOIL);
    if (sensors.soilInAir()) {
        sensors.soilPct = NAN;
        if (diagnose) {
            Serial.printf("[Soil] ADC=%d - ngoài không khí\n", sensors.soilRaw);
        }
        return;
    }
    sensors.soilPct = soilPercent(sensors.soilRaw, GH_DRY_ADC, GH_WET_ADC);
}
