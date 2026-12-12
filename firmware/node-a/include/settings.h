#pragma once

// Keep field order and types compatible with the settings stored in NVS.
struct Settings {
    float soilMin = 35;
    float soilMax = 60;
    float tempMax = 32;
    unsigned period = 10;  // seconds
    bool valid() const;
};

struct Payload;
bool beginSettings(Settings& settings);
bool queueAttributes(const Payload& payload);
bool applyPendingAttributes(Settings& settings);
