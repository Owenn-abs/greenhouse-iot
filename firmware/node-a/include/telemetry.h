#pragma once
#include "sensors.h"

void requestTelemetry();
void reportIfDue(const Controller& state, const Readings& sensors, unsigned periodSeconds);
