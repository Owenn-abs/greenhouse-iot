#pragma once
#include <cmath>
#include <cstdint>
#include "config.h"
#include "soil_demo.h"

using TimeMs = uint64_t;
#define GH_WATER_FRESH_MS 1000ULL
#define GH_MAX_COMMAND_AGE_MS 1000ULL
#define GH_MAX_PUMP_SECONDS 300U
#define GH_DEMO_PUMP_SECONDS 10U

enum class Method { Pump, Fan, Mode, State };

struct Command {
    Method method;
    bool value;      // true turns the pump or fan on, or selects auto mode
    bool rule;       // CoreIOT rules and Pi schedules both use source "rule"
    unsigned seconds;
    TimeMs received;
};

struct Controller {
    bool pump = false;
    bool fan = false;
    bool automatic = false;
    SoilDemo demo;
    bool demoRuleUsed = false;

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
            stopPump(now);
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
                    stopPump(now);
                    fan = false;
                    automatic = command.value;
                }
                return;
            case Method::Fan:
                if (automatic && !command.rule) {
                    // Manual mode ignores subsequent rule commands, including pump OFF.
                    stopPump(now);
                    automatic = false;
                }
                fan = command.value;
                return;
            case Method::Pump:
                applyPump(command, now);
                return;
        }
    }

private:
    void stopPump(TimeMs now) {
        if (GH_DEMO_MODE && pump) demo.recordTransition(pump, now);
        pump = false;
    }

    void applyPump(const Command& command, TimeMs now) {
        if (command.value) {
            if (GH_DEMO_MODE && command.rule && !pump && demoRuleUsed) return;
            if (!available(now)) return;
            if (command.seconds < 1 || command.seconds > GH_MAX_PUMP_SECONDS) return;
            // Discard any start request queued before the last safety stop.
            if (lastGuardStop && command.received <= lastGuardStop) return;

            const unsigned limit = GH_DEMO_MODE ? GH_DEMO_PUMP_SECONDS : GH_MAX_PUMP_SECONDS;
            TimeMs runMs = command.seconds * 1000ULL;
            if (command.seconds >= limit) {
                // Allow for the echo timeout and the next control cycle at the hard limit.
                runMs = limit * 1000ULL - 30;
            }

            // A repeated ON command may shorten the current run but cannot extend it.
            const TimeMs deadline = now + runMs;
            if (!pump || deadline < pumpUntil) {
                pumpUntil = deadline;
            }
            if (GH_DEMO_MODE && !pump) {
                demo.recordTransition(pump, now);
                if (command.rule) demoRuleUsed = true;
            }
            pump = true;
        } else {
            stopPump(now);
        }

        // Only an accepted manual pump command can take over from Auto.
        if (automatic && !command.rule) {
            fan = false;
            automatic = false;
        }
    }
};
