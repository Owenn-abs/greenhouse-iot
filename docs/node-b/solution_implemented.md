# Node B: reading the DHT20 with a Berry driver

The driver works. Tasmota now shows the DHT20 temperature and humidity.

This note follows [the investigation](dht20-tasmota-investigation.md). The stock `release-tasmota32` 16.0.0 build has no AHT2x driver, so `I2CDriver43` does nothing. I did not want to maintain a custom Tasmota build. Instead, I wrote a driver in Berry, which the stock build already includes. The board needs no reflash.

## How the driver reads the sensor

Once per second, the driver runs these steps:

1. It sends `0xAC 0x33 0x00` to address `0x38` to start a measurement.
2. It waits 120 ms with `tasmota.set_timer`, which does not block Tasmota. The datasheet asks for at least 80 ms.
3. It reads 7 bytes: one status byte, five data bytes, and one CRC byte.
4. It drops the reading if any of these checks fails:
	- Fewer than 7 bytes arrived.
	- `status & 0x98` is not `0x18`. That means the busy bit is set or a calibration bit is clear.
	- The CRC-8 does not match. The CRC uses initial value `0xFF` and polynomial `0x31`.
5. It converts the raw values:
	- humidity = `raw_h / 2^20 * 100` %
	- temperature = `raw_t / 2^20 * 200 - 50` °C

`web_sensor()` shows the values on the main page. `json_append()` adds them to the sensor JSON, which `Status 10`, telemetry, and MQTT read.

## Code in `firmware/node-b/dht20.be`

The driver is [`firmware/node-b/dht20.be`](../../firmware/node-b/dht20.be). It defines one class, `GreenhouseDHT20`, and registers it with `tasmota.add_driver()`.

| Method | Called by Tasmota | What it does |
| --- | --- | --- |
| `every_second()` | Once per second | Starts a measurement and schedules `read_measurement()` 120 ms later |
| `read_measurement()` | The 120 ms timer | Reads 7 bytes, validates them, and converts them to °C and % |
| `web_sensor()` | Each main page refresh | Adds **DHT20 Temperature** and **DHT20 Humidity**, rounded to 0.1 |
| `json_append()` | `Status 10`, telemetry | Adds `"DHT20":{"Temperature":..,"Humidity":..}`, rounded to 0.01 |

These lines start a measurement and read it later without blocking Tasmota:

```berry
wire1.write_bytes(0x38, 0xAC, bytes("3300"))
tasmota.set_timer(120, /-> self.read_measurement())
```

This line rejects a reading while the sensor is busy or reports itself as uncalibrated:

```berry
if (data[0] & 0x98) != 0x18
```

## Load at boot with `autoexec.be`

At first, I loaded `dht20.be` by hand from the Berry console after each restart. That got tedious, so I added [`firmware/node-b/autoexec.be`](../../firmware/node-b/autoexec.be). It has one line:

```berry
load("dht20.be")
```

Tasmota runs `autoexec.be` at boot. To install the driver, upload both files through **Tools > Manage File system**. After that, the board loads `dht20.be` by itself, and the file system holds everything Node B needs.

## Results on the board

### Upload

I uploaded `dht20.be` to the board through **Tools > Manage File system**. That copy had four extra comment lines at the top. The rest of its code matches `firmware/node-b/dht20.be`. The upload succeeded, and the driver registered 14 seconds later. The `STATE` line shows an uptime of 610 s, so the board did not restart.

```text
15:49:33.646 UPL: File dht20.be (2542 bytes)
15:49:34.113 UPL: Successful 2542 bytes
15:49:35.305 UFS: File '/' download
15:49:35.935 RSL: STATE = {"Time":"2026-12-03T15:49:35","Uptime":"0T00:10:10","UptimeSec":610,"Heap":101,"SleepMode":"Dynamic","Sleep":50,"LoadAvg":31,"MqttCount":0,"Berry":{"HeapUsed":4,"Objects":53},"Wifi":{"AP":1,"SSId":"Owen","BSSId":"9A:47:9B:86:FB:DC","Channel":6,"Mode":"HT20","RSSI":100,"Signal":-41,"LinkCount":1,"Downtime":"0T00:00:03"},"Hostname":"tasmota-0DF2F8-4856","IPAddress":"172.20.10.2"}
15:49:49.458 DHT20 Berry driver registered
```

### First readings

I ran `Status 10` five times over about 35 seconds. Each reply has a `DHT20` object. The driver adds that object only after the status and CRC checks pass.

```text
15:50:44.118 CMD: Status 10
15:50:44.124 RSL: STATUS10 = {"StatusSNS":{"Time":"2026-12-03T15:50:44","DHT20":{"Temperature":30.02,"Humidity":48.34},"TempUnit":"C"}}
15:51:11.322 CMD: Status 10
15:51:11.328 RSL: STATUS10 = {"StatusSNS":{"Time":"2026-12-03T15:51:11","DHT20":{"Temperature":29.98,"Humidity":48.58},"TempUnit":"C"}}
15:51:17.072 CMD: Status 10
15:51:17.078 RSL: STATUS10 = {"StatusSNS":{"Time":"2026-12-03T15:51:17","DHT20":{"Temperature":29.96,"Humidity":49.06},"TempUnit":"C"}}
15:51:17.872 CMD: Status 10
15:51:17.878 RSL: STATUS10 = {"StatusSNS":{"Time":"2026-12-03T15:51:17","DHT20":{"Temperature":30.01,"Humidity":50.63},"TempUnit":"C"}}
15:51:18.822 CMD: Status 10
15:51:18.828 RSL: STATUS10 = {"StatusSNS":{"Time":"2026-12-03T15:51:18","DHT20":{"Temperature":30.00,"Humidity":52.38},"TempUnit":"C"}}
```

| Time | Temperature (°C) | Humidity (%) |
| --- | --- | --- |
| 15:50:44 | 30.02 | 48.34 |
| 15:51:11 | 29.98 | 48.58 |
| 15:51:17.0 | 29.96 | 49.06 |
| 15:51:17.8 | 30.01 | 50.63 |
| 15:51:18.8 | 30.00 | 52.38 |

The readings show three things:

- Temperature stayed within 0.04 °C of 30.0 °C.
- Humidity rose from 49.06 % to 52.38 % in under two seconds. Each of the last three replies had a new value, so the driver updates every second.
- I have not compared the values against a second thermometer yet.
