#pragma once

void startNetwork();
void reconnectWifiIfNeeded();
void publishTelemetry(const char* json);
bool isWifiConfigured();
bool isMqttConfigured();
bool isMqttConnected();
