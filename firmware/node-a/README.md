# Node A · Zone 1 soil demo

Set `GH_DEMO_MODE` in [include/config.h](include/config.h) to `1` for a single watering demonstration (current default) or `0` for normal operation. Reflash from the repository root after changing the flag.

```sh
pio run -d firmware/node-a -t upload
```

**Both builds drive real pump and fan pins.** The outputs start OFF in Manual. Disconnect the loads for a dry run. Before a live demonstration, check the pump's water supply and pause local pump schedules. Schedules and CoreIOT both send `source: "rule"`, so Node A cannot distinguish them.

## What changes in demo mode

| Behavior | Normal | Demo |
| --- | --- | --- |
| `demo_soil_pct` | `-1` | Starts at 25% |
| Periodic telemetry | Configured `tele_period_s` | About once per second |
| Pump start | Manual or a rule in Auto | One rule start per boot, in Auto only |
| Maximum run | 300 seconds | 10 seconds |

While the pump output is ON, the model gains five percentage points per second. It measures output time, so it cannot verify water flow. After OFF, values above 60% fall one point every five seconds until reaching 60%. An earlier stop at or below 60% holds the last value. The model never starts or stops the pump at a soil threshold.

The real probe still supplies `soil_raw`, `soil_in_air`, `soil_valid` and, when valid, `soil_moisture`. The water sensor, light sensor and SHT40 stay live. The MQTT field `simulated=false` describes the physical outputs. Use `demo_soil_pct` to label simulated soil data and alarms separately.

## CoreIOT setup

Map `demo_soil_pct` as an Integer using `${demo_soil_pct}` on `gh/node-a/telemetry`. Use only fresh, live packets from `gh-node-a`. Ignore backfill. During the demo use the value from the current packet (0–100). For `-1`, require `soil_valid=true` and a valid physical `soil_moisture`. Skip irrigation if the selected input is missing or invalid.

1. Select Auto. With `soil_min=35`, the RuleChain should send one `setPump` RPC with `{"on":true,"duration_s":10,"source":"rule"}` when dry, provided `pump=0`, `water_level_valid=true` and `tank_water_available=true`.
2. With `soil_max=60`, send `setPump` with `{"on":false,"source":"rule"}` when the demo value reaches 60% and `pump=1`. Expect the threshold about seven seconds after ON. Check both the OFF command on `gh/node-a/cmd` and the subsequent `pump=0` telemetry to distinguish a cloud stop from a local timeout.
3. Reset the board and select Auto for another run. A stopped demo stays locked even after a reconnect or mode change. Restore `GH_DEMO_MODE=0` and reflash after the demonstration.

The local controller stops the pump on low, invalid or stale water readings, or when the command duration expires, even without MQTT. Manual OFF remains available.

In Auto, an accepted manual fan command stops the pump and switches to Manual. An accepted manual pump command turns off the fan and switches to Manual. A rejected command leaves the mode and both outputs unchanged. In particular, demo mode rejects manual pump starts. Once in Manual, the two outputs operate independently. Stopping an active demo run consumes the single run for that boot.
