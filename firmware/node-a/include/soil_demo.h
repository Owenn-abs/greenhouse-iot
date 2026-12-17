#pragma once
#include <cstdint>

// The control task records output transitions even when MQTT is disconnected.
struct SoilDemo {
    uint64_t changedAt = 0;
    int percentAtChange = 25;

    // Capture the current moisture before the pump changes state.
    void recordTransition(bool wasOn, uint64_t now) {
        percentAtChange = percent(wasOn, now);
        changedAt = now;
    }

    int percent(bool pumpOn, uint64_t now) const {
        const uint64_t elapsed = now - changedAt;
        if (pumpOn) {
            // Gain five points per second, up to 100%.
            const uint64_t gain = elapsed / 200;
            return gain >= uint64_t(100 - percentAtChange) ? 100 : percentAtChange + int(gain);
        }
        if (percentAtChange <= 60) return percentAtChange;
        // Lose one point every five seconds until the reading settles at 60%.
        const uint64_t loss = elapsed / 5000;
        return loss >= uint64_t(percentAtChange - 60) ? 60 : percentAtChange - int(loss);
    }
};
