#pragma once
#include <ArduinoJson.h>
#include "control.h"
#include "settings.h"

#define GH_MAX_PAYLOAD_BYTES 384

struct Payload {
    char bytes[GH_MAX_PAYLOAD_BYTES + 1];  // Reserve one byte for the null terminator.
};

bool parseObject(JsonDocument& doc, const char* text, size_t length);
bool decodeCommand(JsonObjectConst object, Command& command);
bool mergeAttributes(JsonObjectConst object, Settings& current);
