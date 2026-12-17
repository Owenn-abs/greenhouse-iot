#include <Arduino.h>
#include <WiFi.h>
#include <mqtt_client.h>
#include <atomic>
#include <cstring>
#include "control_task.h"
#include "protocol.h"
#include "network.h"
#include "telemetry.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

#define GH_TOPIC_TELEMETRY "gh/node-a/telemetry"
#define GH_TOPIC_STATUS "gh/node-a/status"
#define GH_TOPIC_INFO "gh/node-a/info"
#define GH_TOPIC_CMD "gh/node-a/cmd"
#define GH_TOPIC_ATTRIBUTES "gh/node-a/attributes"

namespace {
esp_mqtt_client_handle_t mqtt = nullptr;
std::atomic<bool> connected{false};

void onConnected(esp_mqtt_client_handle_t client) {
    esp_mqtt_client_subscribe(client, GH_TOPIC_CMD, 0);
    esp_mqtt_client_subscribe(client, GH_TOPIC_ATTRIBUTES, 1);

    char info[32];
    snprintf(info, sizeof(info), "{\"ip\":\"%s\"}", WiFi.localIP().toString().c_str());
    esp_mqtt_client_publish(client, GH_TOPIC_INFO, info, 0, 1, true);
    esp_mqtt_client_publish(client, GH_TOPIC_STATUS, "online", 0, 1, true);
    connected = true;
    requestTelemetry();
}

bool topicIs(const esp_mqtt_event_t& event, const char* topic) {
    // ESP-MQTT supplies a topic length and does not guarantee a null terminator.
    return event.topic && size_t(event.topic_len) == strlen(topic) &&
           memcmp(event.topic, topic, event.topic_len) == 0;
}

void handleMessage(const esp_mqtt_event_t& event) {
    const bool complete = event.current_data_offset == 0 && event.data_len == event.total_data_len;
    if (!complete || event.data_len <= 0 || size_t(event.data_len) > GH_MAX_PAYLOAD_BYTES) {
        return;
    }
    if (memchr(event.data, '\0', event.data_len)) {
        return;
    }

    Payload payload{};
    memcpy(payload.bytes, event.data, event.data_len);

    // Accept retained settings but ignore replayed actuator commands.
    if (topicIs(event, GH_TOPIC_ATTRIBUTES)) {
        if (!queueAttributes(payload)) {
            Serial.println("Attribute queue full");
        }
        return;
    }
    if (event.retain || !topicIs(event, GH_TOPIC_CMD)) {
        return;
    }

    JsonDocument doc;
    Command command{};
    command.received = clockMs();
    if (!parseObject(doc, payload.bytes, event.data_len) ||
        !decodeCommand(doc.as<JsonObjectConst>(), command)) {
        Serial.println("Invalid RPC");
    } else if (!queueCommand(command)) {
        Serial.println("RPC queue full");
    }
}

void mqttEvent(void*, esp_event_base_t, int32_t id, void* data) {
    const auto& event = *static_cast<esp_mqtt_event_t*>(data);
    switch (id) {
        case MQTT_EVENT_CONNECTED:
            onConnected(event.client);
            break;
        case MQTT_EVENT_DISCONNECTED:
            connected = false;
            break;
        case MQTT_EVENT_DATA:
            handleMessage(event);
            break;
    }
}
} // namespace

bool isWifiConfigured() {
    return GH_WIFI_SSID[0] != '\0';
}

bool isMqttConfigured() {
    return isWifiConfigured() && GH_MQTT_BROKER[0] != '\0' &&
           GH_MQTT_USERNAME[0] != '\0' && GH_MQTT_PASSWORD[0] != '\0';
}

bool isMqttConnected() {
    return connected.load();
}

void startNetwork() {
    if (!isWifiConfigured()) {
        Serial.println("Serial bench: configure include/secrets.h to enable Wi-Fi");
        return;
    }

    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(GH_WIFI_SSID, GH_WIFI_PASSWORD);

    if (!isMqttConfigured()) {
        Serial.println("MQTT disabled: configure broker and credentials in include/secrets.h to enable MQTT");
        return;
    }

    esp_mqtt_client_config_t cfg{};
    cfg.host = GH_MQTT_BROKER;
    cfg.port = GH_MQTT_PORT;
    cfg.transport = MQTT_TRANSPORT_OVER_TCP;
    cfg.protocol_ver = MQTT_PROTOCOL_V_3_1_1;
    cfg.client_id = "gh-node-a";
    cfg.username = GH_MQTT_USERNAME;
    cfg.password = GH_MQTT_PASSWORD;
    cfg.lwt_topic = GH_TOPIC_STATUS;
    cfg.lwt_msg = "offline";
    cfg.lwt_qos = 1;
    cfg.lwt_retain = true;
    cfg.keepalive = 15;
    cfg.reconnect_timeout_ms = 3000;
    mqtt = esp_mqtt_client_init(&cfg);
    if (!mqtt || esp_mqtt_client_register_event(mqtt, MQTT_EVENT_ANY, mqttEvent, nullptr) != ESP_OK ||
        esp_mqtt_client_start(mqtt) != ESP_OK) {
        Serial.println("MQTT startup failed");
    }
}

void reconnectWifiIfNeeded() {
    static TimeMs lastAttempt = 0;
    static TimeMs lastStatusLog = 0;
    static bool wifiLogged = false;
    if (!isWifiConfigured()) {
        return;
    }
    const TimeMs now = clockMs();
    const wl_status_t status = WiFi.status();
    if (status == WL_CONNECTED) {
        if (!wifiLogged || now - lastStatusLog >= 10000) {
            wifiLogged = true;
            lastStatusLog = now;
            Serial.printf("[Net] http://%s/ | RSSI=%d dBm | MQTT=%s\n",
                          WiFi.localIP().toString().c_str(),
                          WiFi.RSSI(),
                          isMqttConfigured() ? (isMqttConnected() ? "online" : "offline") : "disabled");
        }
        return;
    }
    wifiLogged = false;
    if (now - lastAttempt >= 10000) {
        lastAttempt = now;
        Serial.printf("[Net] Wi-Fi disconnected (status=%d), reconnecting...\n", int(status));
        WiFi.reconnect();
    }
}

void publishTelemetry(const char* json) {
    if (connected) {
        esp_mqtt_client_publish(mqtt, GH_TOPIC_TELEMETRY, json, 0, 0, false);
    }
}
