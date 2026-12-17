#include <Arduino.h>
#include "control_task.h"
#include "network.h"
#include "sensors.h"
#include "settings.h"
#include "telemetry.h"
#include "web_server.h"

namespace {
Settings settings;
Readings sensors;
}

void setup() {
    setupOutputPins();
    Serial.begin(115200);
    Serial.printf("gh-node-a | flash=%u PSRAM=%u bytes | LIVE outputs\n",
                  ESP.getFlashChipSize(), ESP.getPsramSize());
#if GH_DEMO_MODE
    Serial.println("DEMO | Zone 1 soil starts at 25% | real water sensor | one pump run per boot");
#endif

    // Start the pump control task before accepting MQTT commands.
    if (!startControlTask() || !beginSettings(settings)) {
        Serial.println("Control startup failed; outputs OFF");
        while (true) {
            delay(1000);
        }
    }

    beginSensors();
    startNetwork();
    startWebServer();
}

void loop() {
    if (applyPendingAttributes(settings)) {
        requestTelemetry();
    }

    reconnectWifiIfNeeded();
    readSensorsIfDue(sensors);

    Controller state;
    if (getLatestState(state)) {
        reportIfDue(state, sensors, settings.period);
        handleWebServer(state, sensors, settings);
    }

    delay(5);
}
