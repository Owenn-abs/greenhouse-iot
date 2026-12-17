#pragma once
#include "control.h"
#include "sensors.h"
#include "settings.h"

void startWebServer();
void handleWebServer(const Controller& state, const Readings& sensors, const Settings& settings);
