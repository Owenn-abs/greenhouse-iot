#pragma once
#include <cstdint>

// The control task records output transitions even when MQTT is disconnected.
struct SoilDemo {
    uint64_t startedAt = 0;
    uint64_t stoppedAt = 0;
    bool finished = false;

    int percent(bool pumpOn, uint64_t now) const {
        if (!pumpOn && !finished) return 25;

        // Gain five percentage points per second of pump ON time.
        const uint64_t runMs = (finished ? stoppedAt : now) - startedAt;
        const int peak = runMs >= 15000 ? 100 : 25 + int(runMs / 200);
        if (!finished || peak <= 60) return peak;

        // Lose one point every five seconds, then hold at 60% for the demo.
        const uint64_t loss = (now - stoppedAt) / 5000;
        return loss >= uint64_t(peak - 60) ? 60 : peak - int(loss);
    }
};
