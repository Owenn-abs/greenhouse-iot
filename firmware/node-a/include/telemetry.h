#pragma once
#include <ArduinoJson.h>
#include "sensors.h"

void requestTelemetry();
void populateStateFields(JsonObject root, const Controller& state, const Readings& sensors, TimeMs now);
void reportIfDue(const Controller& state, const Readings& sensors, unsigned periodSeconds);
