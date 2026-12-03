# Node B

Node B is a NodeMCU ESP32-S running stock Tasmota. It reads air temperature and humidity from a DHT20 sensor through a Berry driver.

## Hardware

| Part | Detail |
| --- | --- |
| Board | NodeMCU ESP32-S (`ESP32-D0WD-V3`) |
| Sensor | MKE-S11 DHT20, I2C address `0x38` |
| Firmware | Tasmota `16.0.0(release-tasmota32)` |

Wire the sensor to the board as follows:

| DHT20 pin | ESP32 pin |
| --- | --- |
| SDA | GPIO21 |
| SCL | GPIO22 |
| VCC | 3V3 |
| GND | GND |

## Files

| File | Purpose |
| --- | --- |
| `dht20.be` | Berry driver. Reads the DHT20 every second and reports `Temperature` (°C) and `Humidity` (%). |
| `autoexec.be` | Loads `dht20.be` when Tasmota boots. |

## Setup

1. Flash Tasmota `release-tasmota32` to the board.
2. In **Configuration > Module**, set GPIO21 to `I2C SDA` and GPIO22 to `I2C SCL`, then save.
3. In **Tools > Manage File system**, upload `dht20.be` and `autoexec.be`.
4. Restart the board.

## Check that it works

The console shows this line after boot:

```text
DHT20 Berry driver registered
```

The main page shows **DHT20 Temperature** and **DHT20 Humidity**. The `Status 10` command returns a `DHT20` object:

```json
{"StatusSNS":{"Time":"2026-12-03T15:50:44","DHT20":{"Temperature":30.02,"Humidity":48.34},"TempUnit":"C"}}
```

If no reading appears, run `I2CScan`. It must report a device at `0x38`.

## Why a Berry driver

The stock `tasmota32` build does not include the AHT2x driver that Tasmota normally uses for this sensor, so `I2CDriver43 1` has no effect. A Berry driver avoids a custom firmware build.

- [Investigation: why the DHT20 shows no data](../../docs/node-b/dht20-tasmota-investigation.md)
- [Solution: the Berry driver](../../docs/node-b/solution_implemented.md)
