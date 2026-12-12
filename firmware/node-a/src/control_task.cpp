#include <Arduino.h>
#include "control_task.h"
#include "config.h"
#include "sensors.h"

#define GH_WATER_INTERVAL_MS 250ULL
#define GH_CONTROL_INTERVAL_MS 5U

namespace {
QueueHandle_t commands;
QueueHandle_t snapshots;

void writeOutputs(const Controller& state) {
    const bool runPump = GH_DRIVE_LOADS && state.pump;
    const bool runFan = GH_DRIVE_LOADS && state.fan;
    digitalWrite(GH_PIN_PUMP, runPump ? HIGH : LOW);
    digitalWrite(GH_PIN_FAN, runFan ? HIGH : LOW);
}

// Only this task writes the pump and fan pins after startup.
// Keep network calls, Modbus waits and flash writes out of this loop.
void controlTask(void*) {
    Controller state;
    TimeMs nextWater = 0;

    while (true) {
        TimeMs now = clockMs();
        state.guard(now);
        writeOutputs(state);

        if (now >= nextWater) {
            const float distanceCm = readWaterDistance();
            now = clockMs();
            state.sample(distanceCm, now, GH_FULL_CM, GH_EMPTY_CM);
            nextWater = now + GH_WATER_INTERVAL_MS;
        }

        // The timer may expire during the echo wait. Stop the pump before handling queued commands.
        state.guard(now);
        writeOutputs(state);

        Command command;
        if (xQueueReceive(commands, &command, 0) == pdTRUE) {
            state.apply(command, clockMs());
            writeOutputs(state);
        }

        xQueueOverwrite(snapshots, &state);
        vTaskDelay(pdMS_TO_TICKS(GH_CONTROL_INTERVAL_MS));
    }
}
} // namespace

void setupOutputPins() {
    digitalWrite(GH_PIN_PUMP, LOW);
    digitalWrite(GH_PIN_FAN, LOW);
    pinMode(GH_PIN_PUMP, OUTPUT);
    pinMode(GH_PIN_FAN, OUTPUT);
    beginWaterSensor();
}

bool startControlTask() {
    commands = xQueueCreate(8, sizeof(Command));
    snapshots = xQueueCreate(1, sizeof(Controller));
    if (!commands || !snapshots) {
        return false;
    }
    return xTaskCreate(controlTask, "pump_guard", 4096, nullptr, 3, nullptr) == pdPASS;
}

bool queueCommand(const Command& command) {
    return xQueueSend(commands, &command, 0) == pdTRUE;
}

bool getLatestState(Controller& state) {
    return xQueuePeek(snapshots, &state, 0) == pdTRUE;
}
