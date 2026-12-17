# Node B: DHT20 does not report under Tasmota 16.0.0

Status: the root cause is known. The workaround is in [solution_implemented.md](solution_implemented.md).

## Summary

I wired a DHT20 to my NodeMCU ESP32-S running Tasmota. The sensor answers on the I2C bus at `0x38`, but Tasmota never shows temperature or humidity. The firmware I flashed, `release-tasmota32` 16.0.0, does not contain the AHT2x driver (I2C driver 43) that reads the DHT20. `I2CDriver43 1` cannot enable a driver that is not in the binary.

## Setup

| Item | Value |
| --- | --- |
| Board | NodeMCU ESP32-S, chip `ESP32-D0WD-V3 v3.0` |
| Sensor | MKE-S11 DHT20 I2C temperature and humidity module, address `0x38` |
| Wiring | GPIO21 to SDA, GPIO22 to SCL |
| Firmware | Tasmota `16.0.0(release-tasmota32)`, core `3.3.12` |
| Tasmota module | `ESP32-DevKit` |

## What I observed

### E1. The I2C bus starts, but no sensor is detected

I set GPIO21 to `I2C SDA` and GPIO22 to `I2C SCL` in **Configuration > Module**. After the restart, the main page showed no temperature and no humidity. The console log:

```text
00:00:00.002 HDW: ESP32-D0WD-V3 v3.0
00:00:00.009 UFS: FlashFS mounted with 304 kB free
00:00:00.014 CFG: Loaded from File, Count 14
00:00:00.022 QPC: Count 1
00:00:00.026 I2C: Bus1 using GPIO22(SCL) and GPIO21(SDA)
00:00:00.059 BRY: Berry initialized, RAM used 3802 bytes
00:00:00.070 Project tasmota - Tasmota Version 16.0.0(release-tasmota32)-3.3.12(2026-10-16T07:43:58)
00:00:01.001 WIF: Connecting to AP1 Owen Channel 6 BSSId 9A:47:9B:86:FB:DC (LastUsed) in mode HT20 as tasmota-0DF2F8-4856...
00:00:03.527 WIF: Connected
00:00:03.787 HTP: Web server active on tasmota-0DF2F8-4856 with IP address 172.20.10.2
15:34:35.751 RSL: INFO1 = {"Info1":{"Module":"ESP32-DevKit","Version":"16.0.0(release-tasmota32)","FallbackTopic":"cmnd/DVES_0DF2F8_fb/","GroupTopic":"cmnd/tasmotas/"}}
15:34:35.764 RSL: INFO2 = {"Info2":{"WebServerMode":"Admin","Hostname":"tasmota-0DF2F8-4856","IPAddress":"172.20.10.2","IP6Global":"","IP6Local":"fe80::96e6:86ff:fe0d:f2f8%st2"}}
15:34:35.777 RSL: INFO3 = {"Info3":{"RestartReason":"Software reset CPU","BootCount":6}}
15:34:37.969 QPC: Reset
15:34:39.970 RSL: STATE = {"Time":"2026-12-03T15:34:39","Uptime":"0T00:00:09","UptimeSec":9,"Heap":112,"SleepMode":"Dynamic","Sleep":50,"LoadAvg":19,"MqttCount":0,"Berry":{"HeapUsed":4,"Objects":51},"Wifi":{"AP":1,"SSId":"Owen","BSSId":"9A:47:9B:86:FB:DC","Channel":6,"Mode":"HT20","RSSI":100,"Signal":-33,"LinkCount":1,"Downtime":"0T00:00:04"},"Hostname":"tasmota-0DF2F8-4856","IPAddress":"172.20.10.2"}
```

The line `I2C: Bus1 using GPIO22(SCL) and GPIO21(SDA)` shows that the pin assignment was saved. No line of the form `I2C: <type> found at 0x38 on bus1` appears. A Tasmota driver prints that line when it claims a device.

### E2. An I2C scan finds the sensor at 0x38

```text
15:34:46.665 CMD: I2CScan
15:34:46.688 RSL: RESULT = {"I2CScan":"Device(s) found on bus1 at 0x38"}
```

`0x38` is the DHT20 address. The sensor acknowledges, so the wiring, the power, and the pull-up resistors work. The problem is in the firmware.

### E3. `I2CDriver43 1` does not enable driver 43

The [Tasmota AHT2x page](https://tasmota.github.io/docs/AHT2x/) says the sensor uses `I2CDriver43`. I ran that command:

```text
15:34:52.915 CMD: I2CDriver43 1
15:34:52.918 RSL: RESULT = {"I2CDriver":"7,8,9,10,11,12,13,14,15,17,18,20,24,29,31,36,41,42,44,46,48,58,62,65,69,76,77,82,89,97"}
```

The list jumps from `42` to `44`. Driver 43 is not there, and the sensor still did not appear.

## Why driver 43 is missing

I checked the Tasmota source at tag `v16.0.0`.

### E4. The `I2CDriver` reply lists only compiled drivers

The reply comes from `I2cDriverState()` in `tasmota/tasmota_xx2c_global/xx2c_interface.ino`. It walks `kI2cList`, and that list holds only drivers compiled into the firmware:

```c
#ifdef XI2C_43
	XI2C_43,
#endif
```

A compiled but disabled driver shows as `!43`. A driver that is not compiled does not show at all. `XI2C_43` is defined only in `tasmota/tasmota_xsns_sensor/xsns_63_aht1x.ino`, and that file is compiled only under this guard:

```c
#if defined(USE_AHT1x) || defined(USE_AHT2x) || defined(USE_AHT3x)
```

### E5. The `tasmota32` build leaves the AHT driver out

In `tasmota/include/tasmota_configurations_ESP32.h`, lines 671 and 672 sit inside the `FIRMWARE_TASMOTA32` block, and both are commented out:

```c
//#define USE_AHT1x    // [I2cDriver43] Enable AHT10/15 humidity and temperature sensor (I2C address 0x38, 0x39) (+0k8 code)
//#define USE_AHT2x    // [I2cDriver43] Enable AHT20 instead of AHT1x humidity and temperature sensor (I2C address 0x38) (+0k8 code)
```

To repeat E4 and E5:

```sh
curl -sfL https://codeload.github.com/arendst/Tasmota/tar.gz/refs/tags/v16.0.0 -o t16.tgz
mkdir t16 && tar xzf t16.tgz -C t16 --wildcards '*/tasmota/*.ino' '*/tasmota/*.h'
grep -rn "void I2cDriverState" -A20 t16
grep -n "USE_AHT" t16/*/tasmota/include/tasmota_configurations_ESP32.h
```

## Root cause

The `release-tasmota32` 16.0.0 binary does not include the AHT1x and AHT2x driver (`xsns_63_aht1x.ino`, I2C driver 43). The DHT20 answers on the bus, but no driver in the firmware claims address `0x38`, so Tasmota reads nothing and shows nothing.
