#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <WiFi.h>
#include <mbedtls/base64.h>
#include <cstring>
#include "control_task.h"
#include "network.h"
#include "protocol.h"
#include "telemetry.h"
#include "web_page.h"
#include "web_server.h"

#include "secrets.h"

#ifndef GH_WEB_USERNAME
#define GH_WEB_USERNAME ""
#endif
#ifndef GH_WEB_PASSWORD
#define GH_WEB_PASSWORD ""
#endif

#define GH_AUTH_WINDOW_MS 60000ULL
#define GH_AUTH_LOCKOUT_MS 30000ULL
#define GH_AUTH_MAX_FAILS 5U

namespace {
WebServer server(80);
bool webEnabled = false;
char expectedAuth[192]{};
size_t expectedAuthLen = 0;

uint8_t authFailures = 0;
TimeMs authWindowStart = 0;
TimeMs authLockedUntil = 0;

const Controller* currentState = nullptr;
const Readings* currentSensors = nullptr;
const Settings* currentSettings = nullptr;

char asciiLower(char c) {
    return (c >= 'A' && c <= 'Z') ? char(c + ('a' - 'A')) : c;
}

bool asciiEqIgnoreCase(const char* a, size_t aLen, const char* b, size_t bLen) {
    if (aLen != bLen) return false;
    for (size_t i = 0; i < aLen; ++i) {
        if (asciiLower(a[i]) != asciiLower(b[i])) return false;
    }
    return true;
}

bool asciiStartsWithIgnoreCase(const char* s, size_t sLen, const char* prefix, size_t pLen) {
    if (sLen < pLen) return false;
    for (size_t i = 0; i < pLen; ++i) {
        if (asciiLower(s[i]) != asciiLower(prefix[i])) return false;
    }
    return true;
}

bool isJsonContentType(const String& contentType) {
    static constexpr char kJson[] = "application/json";
    static constexpr size_t kJsonLen = sizeof(kJson) - 1;
    const size_t len = contentType.length();
    if (len < kJsonLen || !asciiStartsWithIgnoreCase(contentType.c_str(), len, kJson, kJsonLen)) {
        return false;
    }
    size_t pos = kJsonLen;
    while (pos < len && (contentType[pos] == ' ' || contentType[pos] == '\t')) {
        ++pos;
    }
    return pos == len || contentType[pos] == ';';
}

void addSecurityHeaders() {
    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader("X-Content-Type-Options", "nosniff");
    server.sendHeader("X-Frame-Options", "DENY");
    server.sendHeader(
        "Content-Security-Policy",
        "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; "
        "img-src 'self' data:; connect-src 'self'; base-uri 'none'; "
        "frame-ancestors 'none'; form-action 'self'"
    );
}

void sendJson(int code, const char* body) {
    addSecurityHeaders();
    server.send(code, "application/json; charset=utf-8", body);
}

void sendError(int code, const char* errorCode) {
    char body[96];
    snprintf(body, sizeof(body), "{\"ok\":false,\"error\":\"%s\"}", errorCode);
    sendJson(code, body);
}

bool constantTimeAuthEqual(const char* given, size_t givenLen) {
    volatile uint8_t diff = (givenLen == expectedAuthLen) ? 0U : 1U;
    for (size_t i = 0; i < expectedAuthLen; ++i) {
        const uint8_t a = static_cast<uint8_t>(expectedAuth[i]);
        const uint8_t b = (i < givenLen) ? static_cast<uint8_t>(given[i]) : 0U;
        diff |= static_cast<uint8_t>(a ^ b);
    }
    return diff == 0;
}

bool requireAuth() {
    const TimeMs now = clockMs();
    if (authLockedUntil != 0) {
        if (now < authLockedUntil) {
            const unsigned retryAfter = unsigned((authLockedUntil - now + 999ULL) / 1000ULL);
            char retryBuf[12];
            snprintf(retryBuf, sizeof(retryBuf), "%u", retryAfter ? retryAfter : 1U);
            server.sendHeader("Retry-After", retryBuf);
            sendError(429, "rate_limited");
            return false;
        }
        authLockedUntil = 0;
        authFailures = 0;
        authWindowStart = 0;
    }

    const String authHeader = server.header("Authorization");
    if (constantTimeAuthEqual(authHeader.c_str(), authHeader.length())) {
        authFailures = 0;
        authWindowStart = 0;
        authLockedUntil = 0;
        return true;
    }

    if (authFailures == 0 || now - authWindowStart >= GH_AUTH_WINDOW_MS) {
        authWindowStart = now;
        authFailures = 1;
    } else {
        ++authFailures;
    }
    if (authFailures >= GH_AUTH_MAX_FAILS) {
        authLockedUntil = now + GH_AUTH_LOCKOUT_MS;
    }

    server.sendHeader("WWW-Authenticate", "Basic realm=\"gh-node-a\", charset=\"UTF-8\"");
    sendError(401, "unauthorized");
    return false;
}

bool checkSameOrigin() {
    const String host = server.hostHeader();
    if (host.length() == 0) return false;
    if (!isJsonContentType(server.header("Content-Type"))) return false;
    if (server.header("X-Requested-With") != "gh-node-a") return false;

    const String fetchSite = server.header("Sec-Fetch-Site");
    if (fetchSite.length() > 0 && fetchSite != "same-origin" && fetchSite != "none") {
        return false;
    }

    char expectedOrigin[128];
    const int originLen = snprintf(expectedOrigin, sizeof(expectedOrigin), "http://%s", host.c_str());
    if (originLen <= 7 || size_t(originLen) >= sizeof(expectedOrigin)) return false;

    const String origin = server.header("Origin");
    if (origin.length() > 0) {
        return asciiEqIgnoreCase(origin.c_str(), origin.length(), expectedOrigin, size_t(originLen));
    }

    const String referer = server.header("Referer");
    if (referer.length() > 0) {
        char expectedPrefix[130];
        const int prefixLen = snprintf(expectedPrefix, sizeof(expectedPrefix), "%s/", expectedOrigin);
        if (prefixLen <= 8 || size_t(prefixLen) >= sizeof(expectedPrefix)) return false;
        return asciiStartsWithIgnoreCase(referer.c_str(), referer.length(), expectedPrefix, size_t(prefixLen));
    }
    return true;
}

void handleRoot() {
    if (!requireAuth()) return;
    addSecurityHeaders();
    server.send_P(200, "text/html; charset=utf-8", kWebPage, sizeof(kWebPage) - 1);
}

void handleGetState() {
    if (!requireAuth()) return;
    if (!currentState || !currentSensors || !currentSettings) {
        sendError(503, "unavailable");
        return;
    }

    const TimeMs now = clockMs();
    JsonDocument doc;
    JsonObject root = doc.to<JsonObject>();
    populateStateFields(root, *currentState, *currentSensors, now);

    const TimeMs remainingMs = (currentState->pump && currentState->pumpUntil > now)
                                   ? (currentState->pumpUntil - now)
                                   : 0ULL;
    const unsigned maxPumpSeconds = GH_DEMO_MODE ? GH_DEMO_PUMP_SECONDS : GH_MAX_PUMP_SECONDS;
    const bool wifiConnected = (WiFi.status() == WL_CONNECTED);

    root["pump_remaining_ms"] = remainingMs;
    root["pump_remaining_s"] = remainingMs ? ((remainingMs + 999ULL) / 1000ULL) : 0ULL;
    root["max_pump_s"] = maxPumpSeconds;
    root["demo_mode"] = (GH_DEMO_MODE != 0);
    root["demo_rule_used"] = currentState->demoRuleUsed;
    root["wifi_connected"] = wifiConnected;
    if (wifiConnected) {
        root["rssi"] = WiFi.RSSI();
        root["ip"] = WiFi.localIP().toString();
    } else {
        root["ip"] = "";
    }
    root["mqtt_configured"] = isMqttConfigured();
    root["mqtt_connected"] = isMqttConnected();
    root["uptime_s"] = now / 1000ULL;
    root["tele_period_s"] = currentSettings->period;

    char json[1024];
    const size_t written = serializeJson(doc, json, sizeof(json));
    if (doc.overflowed() || written == 0 || written >= sizeof(json)) {
        sendError(500, "internal");
        return;
    }
    sendJson(200, json);
}

void handlePostCommand() {
    if (!requireAuth()) return;
    if (!checkSameOrigin()) {
        sendError(403, "origin");
        return;
    }
    if (!currentState) {
        sendError(503, "unavailable");
        return;
    }

    const int contentLen = server.clientContentLength();
    const String body = server.arg("plain");
    if (contentLen <= 0 || contentLen > GH_MAX_PAYLOAD_BYTES ||
        body.length() != size_t(contentLen)) {
        sendError(400, "invalid");
        return;
    }

    Payload payload{};
    memcpy(payload.bytes, body.c_str(), body.length());

    JsonDocument doc;
    Command command{};
    if (!parseObject(doc, payload.bytes, body.length()) ||
        !decodeCommand(doc.as<JsonObjectConst>(), command)) {
        sendError(400, "invalid");
        return;
    }
    if (command.rule || command.method == Method::State) {
        sendError(400, "invalid");
        return;
    }

    const JsonObjectConst params = doc["params"].as<JsonObjectConst>();
    const unsigned maxPumpSeconds = GH_DEMO_MODE ? GH_DEMO_PUMP_SECONDS : GH_MAX_PUMP_SECONDS;
    if (command.method == Method::Pump) {
        const bool hasDuration = !params["duration_s"].isUnbound();
        if (command.value) {
            if (!hasDuration || command.seconds < 1 || command.seconds > maxPumpSeconds) {
                sendError(400, "duration_limit");
                return;
            }
        } else if (hasDuration) {
            sendError(400, "invalid");
            return;
        }
    }

    const TimeMs now = clockMs();
    const bool confirmed = server.header("X-Confirm-Action") == "yes";
    if (command.method == Method::Pump && command.value) {
        if (currentState->pump) {
            sendError(409, "pump_running");
            return;
        }
        if (!currentState->available(now)) {
            sendError(409, "water_lock");
            return;
        }
        if (currentState->automatic && !confirmed) {
            sendError(409, "confirm_auto");
            return;
        }
    } else if (command.method == Method::Fan && command.value) {
        if (currentState->automatic && !confirmed) {
            sendError(409, "confirm_auto");
            return;
        }
    } else if (command.method == Method::Mode) {
        if (currentState->automatic != command.value &&
            (currentState->pump || currentState->fan) && !confirmed) {
            sendError(409, "confirm_mode");
            return;
        }
    }

    command.received = now;
    command.rule = false;
    if (!queueCommand(command)) {
        sendError(503, "queue_full");
        return;
    }
    sendJson(202, "{\"ok\":true,\"status\":\"queued\"}");
}

void handleNotFound() {
    if (server.method() == HTTP_OPTIONS) {
        sendError(403, "origin");
        return;
    }
    sendError(404, "not_found");
}
} // namespace

void startWebServer() {
    if (!isWifiConfigured() || GH_WEB_USERNAME[0] == '\0' || GH_WEB_PASSWORD[0] == '\0') {
        Serial.println("Web UI disabled: configure Wi-Fi and GH_WEB_USERNAME/GH_WEB_PASSWORD in include/secrets.h");
        return;
    }
    if (strchr(GH_WEB_USERNAME, ':') != nullptr) {
        Serial.println("Web UI disabled: GH_WEB_USERNAME cannot contain ':'");
        return;
    }

    const size_t userLen = strlen(GH_WEB_USERNAME);
    const size_t passLen = strlen(GH_WEB_PASSWORD);
    char raw[128];
    if (userLen + 1 + passLen >= sizeof(raw)) {
        Serial.println("Web UI disabled: credentials exceed buffer limit");
        return;
    }
    memcpy(raw, GH_WEB_USERNAME, userLen);
    raw[userLen] = ':';
    memcpy(raw + userLen + 1, GH_WEB_PASSWORD, passLen);
    const size_t rawLen = userLen + 1 + passLen;

    memcpy(expectedAuth, "Basic ", 6);
    size_t encodedLen = 0;
    const int rc = mbedtls_base64_encode(
        reinterpret_cast<unsigned char*>(expectedAuth + 6),
        sizeof(expectedAuth) - 7,
        &encodedLen,
        reinterpret_cast<const unsigned char*>(raw),
        rawLen
    );
    memset(raw, 0, sizeof(raw));
    if (rc != 0 || 6 + encodedLen >= sizeof(expectedAuth)) {
        expectedAuthLen = 0;
        Serial.println("Web UI disabled: credential encoding failed");
        return;
    }
    expectedAuthLen = 6 + encodedLen;
    expectedAuth[expectedAuthLen] = '\0';

    const char* kHeaderKeys[] = {
        "Authorization", "Origin", "Referer", "Content-Type",
        "Sec-Fetch-Site", "X-Requested-With", "X-Confirm-Action"
    };
    server.collectHeaders(kHeaderKeys, sizeof(kHeaderKeys) / sizeof(kHeaderKeys[0]));
    server.enableDelay(false);
    server.enableCORS(false);

    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/state", HTTP_GET, handleGetState);
    server.on("/api/commands", HTTP_POST, handlePostCommand);
    server.onNotFound(handleNotFound);

    server.begin();
    webEnabled = true;
    Serial.println("Web UI enabled on port 80");
}

void handleWebServer(const Controller& state, const Readings& sensors, const Settings& settings) {
    if (!webEnabled) return;
    currentState = &state;
    currentSensors = &sensors;
    currentSettings = &settings;
    server.handleClient();
    currentState = nullptr;
    currentSensors = nullptr;
    currentSettings = nullptr;
}
