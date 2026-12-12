#pragma once
#include <cmath>
#include <cstdint>
#include "config.h"

using TimeMs = uint64_t;
#define GH_WATER_FRESH_MS 1000ULL
#define GH_MAX_COMMAND_AGE_MS 1000ULL
#define GH_MAX_PUMP_SECONDS 300U

enum class Method { Pump, Fan, Mode, State };

struct Command {
    Method method;
    bool value;      // true turns the pump or fan on, or selects auto mode
    bool rule;       // true for commands from the Rule Engine
    unsigned seconds;
    TimeMs received;
};

struct Controller {
    bool pump = false;
    bool fan = false;
    bool automatic = false;

    float distance = NAN;  // Distance from the sensor to the water surface (cm)
    float water = NAN;     // Calibrated water level (%)
    TimeMs measured = 0;
    TimeMs pumpUntil = 0;
    TimeMs lastGuardStop = 0;
    uint32_t revision = 0;

    void sample(float cm, TimeMs now, float fullCm, float emptyCm) {
        distance = cm;
        measured = now;
        water = NAN;

        const bool calibrated = fullCm >= 3 && emptyCm <= 200 && emptyCm > fullCm;
        if (calibrated && cm >= fullCm && cm <= emptyCm) {
            water = 100 * (emptyCm - cm) / (emptyCm - fullCm);
        }
    }

    bool waterValid(TimeMs now) const {
        return std::isfinite(water) && now - measured < GH_WATER_FRESH_MS;
    }

    bool available(TimeMs now) const {
        return waterValid(now) && water >= GH_MIN_WATER_PCT;
    }

    void guard(TimeMs now) {
        if (pump && (now >= pumpUntil || !available(now))) {
            pump = false;
            lastGuardStop = now;
            ++revision;
        }
    }

    void apply(const Command& command, TimeMs now) {
        // One-way RPC needs state feedback even when the controller rejects a command.
        ++revision;
        if (now - command.received > GH_MAX_COMMAND_AGE_MS) return;
        if (command.rule && !automatic) return;

        switch (command.method) {
            case Method::State:
                return;
            case Method::Mode:
                if (automatic != command.value) {
                    pump = false;
                    fan = false;
                    automatic = command.value;
                }
                return;
            case Method::Fan:
                if (!command.rule) automatic = false;
                fan = command.value;
                return;
            case Method::Pump:
                applyPump(command, now);
                return;
        }
    }

private:
    void applyPump(const Command& command, TimeMs now) {
        if (command.value) {
            if (!available(now)) return;
            if (command.seconds < 1 || command.seconds > GH_MAX_PUMP_SECONDS) return;
            // Discard any start request queued before the last safety stop.
            if (lastGuardStop && command.received <= lastGuardStop) return;

            TimeMs runMs = command.seconds * 1000ULL;
            if (command.seconds == GH_MAX_PUMP_SECONDS) {
                runMs -= 30;  // Allow for the echo timeout and the next control cycle.
            }

            // A repeated ON command may shorten the current run but cannot extend it.
            const TimeMs deadline = now + runMs;
            if (!pump || deadline < pumpUntil) {
                pumpUntil = deadline;
            }
        }

        if (!command.rule) automatic = false;
        pump = command.value;
    }
};
