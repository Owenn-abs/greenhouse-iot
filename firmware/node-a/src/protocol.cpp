#include "protocol.h"
#include <cstring>
#include <initializer_list>

namespace {
bool hasOnlyKeys(JsonObjectConst object, std::initializer_list<const char*> allowed) {
    if (object.isNull()) return false;
    for (JsonPairConst item : object) {
        bool known = false;
        for (const char* key : allowed) {
            if (strcmp(item.key().c_str(), key) == 0) {
                known = true;
                break;
            }
        }
        if (!known) return false;
    }
    return true;
}

bool integerInRange(JsonVariantConst value, int low, int high) {
    if (!value.is<double>()) return false;
    const double number = value.as<double>();
    return number >= low && number <= high && number == int(number);
}
} // namespace

bool decodeCommand(JsonObjectConst object, Command& command) {
    if (!hasOnlyKeys(object, {"method", "params"})) return false;
    const JsonVariantConst method = object["method"];
    const JsonObjectConst params = object["params"].as<JsonObjectConst>();
    if (!method.is<const char*>() || params.isNull()) return false;

    command.rule = params["source"] == "rule";
    if (!params["source"].isUnbound() && !command.rule) return false;

    if (method == "getState") {
        command.method = Method::State;
        return params.size() == 0;
    }
    if (method == "setMode") {
        if (!hasOnlyKeys(params, {"mode", "source"})) return false;
        command.method = Method::Mode;
        command.value = params["mode"] == "auto";
        return command.value || params["mode"] == "manual";
    }

    if (!params["on"].is<bool>()) return false;
    command.value = params["on"].as<bool>();
    if (method == "setFan") {
        command.method = Method::Fan;
        return hasOnlyKeys(params, {"on", "source"});
    }
    if (method != "setPump" || !hasOnlyKeys(params, {"on", "source", "duration_s"})) {
        return false;
    }

    command.method = Method::Pump;
    command.seconds = 60;
    const JsonVariantConst duration = params["duration_s"];
    if (!duration.isUnbound()) {
        if (!integerInRange(duration, 1, GH_MAX_PUMP_SECONDS)) return false;
        command.seconds = duration.as<unsigned>();
    }
    return true;
}

bool Settings::valid() const {
    return soilMin >= 0 && soilMin < soilMax && soilMax <= 100 &&
           tempMax >= -40 && tempMax <= 85 && period >= 1 && period <= 3600;
}

bool mergeAttributes(JsonObjectConst object, Settings& current) {
    if (!hasOnlyKeys(object, {"soil_min", "soil_max", "temp_max", "tele_period_s"})) return false;
    if (object.size() == 0) return false;

    // Updates may contain a single key. Validate the thresholds together after merging.
    Settings next = current;
    for (JsonPairConst item : object) {
        const JsonVariantConst value = item.value();
        if (!value.is<double>() || !std::isfinite(value.as<double>())) return false;

        const char* key = item.key().c_str();
        if (strcmp(key, "soil_min") == 0) {
            next.soilMin = value.as<float>();
        } else if (strcmp(key, "soil_max") == 0) {
            next.soilMax = value.as<float>();
        } else if (strcmp(key, "temp_max") == 0) {
            next.tempMax = value.as<float>();
        } else if (strcmp(key, "tele_period_s") == 0) {
            if (!integerInRange(value, 1, 3600)) return false;
            next.period = value.as<unsigned>();
        }
    }
    if (!next.valid()) return false;
    current = next;
    return true;
}
