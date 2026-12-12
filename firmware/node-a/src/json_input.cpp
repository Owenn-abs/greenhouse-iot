#include "protocol.h"
#include <cstring>

namespace {
bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

bool readDigits(const char* text, size_t& pos) {
    const size_t start = pos;
    while (isDigitChar(text[pos])) {
        ++pos;
    }
    return pos > start;
}

// Reject non-JSON numbers such as 01 before conversion.
bool readNumber(const char* text, size_t& pos) {
    if (text[pos] == '-') ++pos;
    if (text[pos] == '0') {
        ++pos;
        if (isDigitChar(text[pos])) return false;
    } else if (!readDigits(text, pos)) {
        return false;
    }

    if (text[pos] == '.') {
        ++pos;
        if (!readDigits(text, pos)) return false;
    }
    if (text[pos] == 'E' || text[pos] == 'e') {
        ++pos;
        if (text[pos] == '-' || text[pos] == '+') ++pos;
        if (!readDigits(text, pos)) return false;
    }
    return true;
}

// ArduinoJson accepts some non-standard input and stops at the first object.
// Check the wire format and count keys before duplicate names are merged.
bool checkInput(const char* text, size_t length, size_t& keyCount) {
    unsigned depth = 0;
    bool quoted = false;
    bool expectKey = false;
    for (size_t pos = 0; pos < length; ) {
        const char c = text[pos++];
        if (quoted) {
            if (uint8_t(c) < 0x20) return false;
            if (c == '\\') {
                if (pos == length || !strchr("\"\\/bfnrtu", text[pos])) return false;
                ++pos;
            } else if (c == '"') {
                quoted = false;
            }
            continue;
        }

        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') continue;
        if (depth == 0 && c != '{') return false;
        if (expectKey && c != '"' && c != '}') return false;

        if (c == '"') {
            quoted = true;
            expectKey = false;
        } else if (c == '{') {
            if (++depth > 2) return false;
            expectKey = true;
        } else if (c == '}') {
            expectKey = false;
            if (--depth == 0) {
                return strspn(text + pos, " \t\r\n") == length - pos;
            }
        } else if (c == ',') {
            expectKey = true;
        } else if (c == ':') {
            ++keyCount;
        } else if (c == '-' || isDigitChar(c)) {
            --pos;
            if (!readNumber(text, pos)) return false;
        } else if (c == 't' || c == 'f' || c == 'n') {
            // ArduinoJson validates true, false and null.
            while (text[pos] >= 'a' && text[pos] <= 'z') ++pos;
        } else {
            return false;
        }
    }
    return false;
}
} // namespace

bool parseObject(JsonDocument& doc, const char* text, size_t length) {
    // MQTT payloads include a terminator after the last data byte.
    if (!length || length > GH_MAX_PAYLOAD_BYTES || text[length] != '\0') return false;
    if (memchr(text, '\0', length) || strstr(text, "\\u0000")) return false;

    size_t keyCount = 0;
    if (!checkInput(text, length, keyCount)) return false;
    if (deserializeJson(doc, text, length, DeserializationOption::NestingLimit(2))) return false;

    const JsonObjectConst root = doc.as<JsonObjectConst>();
    return !root.isNull() && keyCount == root.size() + root["params"].size();
}
