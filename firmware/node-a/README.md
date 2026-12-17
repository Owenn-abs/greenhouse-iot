# Node A · Zone 1 soil

Node A targets Yolo UNO using the [lab board definition](boards/yolo_uno.json) for 8 MB flash. Check the flash size before uploading.

Set `GH_DEMO_MODE` in [include/config.h](include/config.h) to `1` for simulated soil moisture (current default) or `0` for normal operation. Reflash from the repository root after changing the flag.

```sh
pio run -d firmware/node-a -t upload
```

**Both builds drive real pump and fan pins.** The outputs start OFF in Manual. Disconnect the loads for a dry run. Before a live demonstration, check the pump's water supply and pause local pump schedules. Schedules and CoreIOT both send `source: "rule"`, so Node A cannot distinguish them.

## What changes in demo mode

| Behavior | Normal | Demo |
| --- | --- | --- |
| `demo_soil_pct` | `-1` | Starts at 25% |
| Periodic telemetry | Configured `tele_period_s` | About once per second |
| Manual pump control | Start and stop repeatedly | Start and stop repeatedly |
| Rule starts in Auto | Repeatable | One accepted start per boot |
| Maximum run | 300 seconds | 10 seconds |

Each run starts at the current demo moisture and adds five percentage points per second of pump output, up to 100%. The model cannot verify water flow. After OFF, values above 60% fall one point every five seconds until reaching 60%. An earlier stop at or below 60% holds the last value. The model never starts or stops the pump at a soil threshold.

Manual runs leave the automatic allowance unchanged. They can raise moisture above the dry threshold, so run the automatic demo first if you want to start at 25%. Requests for 11–300 seconds are capped at 10 seconds in demo mode. Repeating ON cannot extend an active run.

The real probe still supplies `soil_raw`, `soil_in_air`, `soil_valid` and, when valid, `soil_moisture`. The water sensor, light sensor and SHT40 stay live. The MQTT field `simulated=false` describes the physical outputs. Use `demo_soil_pct` to label simulated soil data and alarms separately.

## CoreIOT setup

Map `demo_soil_pct` as an Integer using `${demo_soil_pct}` on `gh/node-a/telemetry`. Use only fresh, live packets from `gh-node-a`. Ignore backfill. During the demo use the value from the current packet (0–100). For `-1`, require `soil_valid=true` and a valid physical `soil_moisture`. Skip irrigation if the selected input is missing or invalid.

1. Select Auto. With `soil_min=35`, the RuleChain should send one `setPump` RPC with `{"on":true,"duration_s":10,"source":"rule"}` when dry, provided `pump=0`, `water_level_valid=true` and `tank_water_available=true`.
2. With `soil_max=60`, send `setPump` with `{"on":false,"source":"rule"}` when the demo value reaches 60% and `pump=1`. Expect the threshold about seven seconds after ON. Check both the OFF command on `gh/node-a/cmd` and the subsequent `pump=0` telemetry to distinguish a cloud stop from a local timeout.
3. To repeat the automatic demo, reset the board, wait for a fresh Manual reading and select Auto. Reconnecting or changing modes does not restore a used rule start. Restore `GH_DEMO_MODE=0` and reflash after the demonstration.

The local controller stops the pump on low, invalid or stale water readings, or when the command duration expires, even without MQTT. Manual OFF remains available.

In Auto, an accepted manual fan command stops the pump and switches to Manual. An accepted manual pump command turns off the fan and switches to Manual. A rejected command leaves the mode and both outputs unchanged. Once in Manual, the two outputs operate independently.

## Local Web UI

Node A serves an embedded monitoring and control page on port `80` when Wi-Fi and web credentials are configured in [include/secrets.h](include/secrets.h):

```c
#define GH_WEB_USERNAME "admin"
#define GH_WEB_PASSWORD "change-me"
```

Leave either `GH_WEB_USERNAME` or `GH_WEB_PASSWORD` empty to disable the local web server. An existing `secrets.h` without these macros also compiles and keeps the web server disabled.

