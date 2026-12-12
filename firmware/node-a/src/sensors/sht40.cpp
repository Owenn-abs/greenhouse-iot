#include <Arduino.h>
#include "config.h"
#include "sensors.h"

void beginProbe() {
    Serial1.begin(GH_PROBE_BAUD, SERIAL_8N1, GH_PIN_RS485_RX, GH_PIN_RS485_TX);
}

static uint16_t crc16(const uint8_t* bytes, size_t size) {
    uint16_t crc = 0xffff;
    for (size_t i = 0; i < size; ++i) {
        crc ^= bytes[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1) ? (crc >> 1) ^ 0xa001 : crc >> 1;
        }
    }
    return crc;
}

static bool sendReadRequest() {
    // Modbus function 03 reads two registers starting at 0x0000. Send the CRC low byte first.
    uint8_t request[] = {GH_PROBE_ADDRESS, 3, 0, 0, 0, 2, 0, 0};
    const uint16_t crc = crc16(request, 6);
    request[6] = uint8_t(crc);
    request[7] = uint8_t(crc >> 8);

    for (int pending = Serial1.available(); pending > 0; --pending) {
        Serial1.read();
    }
    return Serial1.write(request, sizeof(request)) == sizeof(request);
}

static bool readResponse(uint8_t* response, size_t length) {
    size_t count = 0;
    const TimeMs deadline = clockMs() + 150;
    while (count < length && clockMs() < deadline) {
        const int nextByte = Serial1.read();
        if (nextByte < 0) {
            delay(1);
        } else {
            response[count++] = uint8_t(nextByte);
        }
    }
    return count == length;
}

bool readProbe(Readings& sensors) {
    // Address, function and byte count take one byte each. RH, temperature and CRC take two each.
    uint8_t response[9];
    if (!sendReadRequest() || !readResponse(response, sizeof(response))) {
        return false;
    }
    if (response[0] != GH_PROBE_ADDRESS || response[1] != 3 || response[2] != 4) {
        return false;
    }
    if (crc16(response, sizeof(response)) != 0) {
        return false;
    }

    const float humidity = (response[3] * 256 + response[4]) / 10.0f;
    const float temperature = int16_t(response[5] * 256 + response[6]) / 10.0f;
    if (humidity > 100 || temperature < -40 || temperature > 85) {
        return false;
    }

    sensors.zone3Rh = humidity;
    sensors.zone3Temp = temperature;
    return true;
}
