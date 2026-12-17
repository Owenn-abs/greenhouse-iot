#pragma once
#include "control.h"

struct Readings {
    float light = NAN;      // lux
    float zone3Temp = NAN;  // °C
    float zone3Rh = NAN;    // %RH
    int soilRaw = -1;
    float soilPct = NAN;
    unsigned modbusErrors = 0;
    TimeMs started = 0;

    bool soilInAir() const {
        return soilRaw >= GH_SOIL_AIR_ADC;
    }
};

TimeMs clockMs();
void beginSensors();
void readSensorsIfDue(Readings& sensors);

// The pump control task samples water independently of the other sensors.
void beginWaterSensor();
float readWaterDistance();

void beginLightSensor();
float readLight(bool diagnose);
void beginProbe();
bool readProbe(Readings& sensors);
void beginSoilSensor();
void readSoil(Readings& sensors, bool diagnose);
