#include <Arduino.h>
#include <Wire.h>
#include <BH1750.h>
#include "config.h"
#include "sensors.h"

static bool wireReady = false;

void beginLightSensor() {
    wireReady = Wire.begin(GH_PIN_SDA, GH_PIN_SCL, 100000);
    Wire.setTimeOut(25);
}

// The library reports only success or failure. Probe first to distinguish NACK from timeout.
static uint8_t probeAddress(uint8_t address) {
    Wire.beginTransmission(address);
    return Wire.endTransmission();
}

float readLight(bool diagnose) {
    if (!wireReady) {
        if (diagnose) Serial.println("[BH1750] Wire.begin failed");
        return NAN;
    }

    uint8_t address = GH_LIGHT_ADDRESS;
    const uint8_t result = probeAddress(address);
    if (result == 2) {
        address = address == 0x23 ? 0x5C : 0x23;
        const uint8_t alternate = probeAddress(address);
        if (alternate != 0) {
            if (diagnose) {
                Serial.printf("[BH1750] 0x%02X NACK, 0x%02X error=%u, SDA=%d SCL=%d\n",
                              GH_LIGHT_ADDRESS, address, alternate, GH_PIN_SDA, GH_PIN_SCL);
            }
            return NAN;
        }
    } else if (result != 0) {
        if (diagnose) Serial.printf("[BH1750] 0x%02X I2C error=%u\n", address, result);
        return NAN;
    }

    BH1750 meter(address);
    if (!meter.configure(BH1750::ONE_TIME_HIGH_RES_MODE)) return NAN;
    delay(185);

    const float lux = meter.readLightLevel();
    if (!std::isfinite(lux) || lux < 0) {
        if (diagnose) Serial.printf("[BH1750] 0x%02X read failed\n", address);
        return NAN;
    }

    // At the default measurement time the library converts 0xFFFF to 54612.5 lx.
    if (lux >= 65535.0f / 1.2f) {
        if (diagnose) Serial.printf("[BH1750] 0x%02X saturated (0xFFFF)\n", address);
        return NAN;
    }
    if (diagnose) Serial.printf("[BH1750] 0x%02X %.1f lx\n", address, lux);
    return lux;
}
