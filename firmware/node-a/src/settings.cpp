#include <Arduino.h>
#include <Preferences.h>
#include <cstring>
#include "protocol.h"

#define GH_SETTINGS_KEY "settings1"

namespace {
Preferences prefs;
bool prefsReady = false;
QueueHandle_t attributes;
}

bool beginSettings(Settings& settings) {
    attributes = xQueueCreate(4, sizeof(Payload));
    if (!attributes) {
        return false;
    }

    // Keep the defaults if NVS is unavailable so the bench can still run.
    prefsReady = prefs.begin("gh-node-a", false);
    Settings saved;
    if (prefsReady && prefs.getBytesLength(GH_SETTINGS_KEY) == sizeof(saved) &&
        prefs.getBytes(GH_SETTINGS_KEY, &saved, sizeof(saved)) == sizeof(saved) && saved.valid()) {
        settings = saved;
    }
    return true;
}

bool queueAttributes(const Payload& payload) {
    return xQueueSend(attributes, &payload, 0) == pdTRUE;
}

bool applyPendingAttributes(Settings& settings) {
    Payload payload;
    if (xQueueReceive(attributes, &payload, 0) != pdTRUE) {
        return false;
    }

    JsonDocument doc;
    Settings next = settings;
    if (!parseObject(doc, payload.bytes, strlen(payload.bytes)) ||
        !mergeAttributes(doc.as<JsonObjectConst>(), next)) {
        Serial.println("Invalid attribute update");
        return false;
    }
    if (memcmp(&next, &settings, sizeof(next)) == 0) {
        return false;
    }

    // Apply changes only after saving them so a reboot restores the same settings.
    if (!prefsReady || prefs.putBytes(GH_SETTINGS_KEY, &next, sizeof(next)) != sizeof(next)) {
        Serial.println("Attribute update failed to persist");
        return false;
    }

    settings = next;
    Serial.printf("Settings soil=%.1f..%.1f temp_max=%.1f period=%us\n",
                  next.soilMin, next.soilMax, next.tempMax, next.period);
    return true;
}
