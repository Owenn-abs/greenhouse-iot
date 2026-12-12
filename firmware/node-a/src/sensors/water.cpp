#include <Arduino.h>
#include "config.h"
#include "sensors.h"

void beginWaterSensor() {
    pinMode(GH_PIN_TRIG, OUTPUT);
    digitalWrite(GH_PIN_TRIG, LOW);
    pinMode(GH_PIN_ECHO, INPUT);
}

float readWaterDistance() {
    digitalWrite(GH_PIN_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(GH_PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(GH_PIN_TRIG, LOW);
    // The echo pulse covers the round trip to the water surface.
    const unsigned long echoUs = pulseIn(GH_PIN_ECHO, HIGH, 15000);
    const float cm = echoUs * 0.0343f / 2;
    return cm >= 3 && cm <= 200 ? cm : NAN;
}
