# CoreIOT

CoreIOT, a ThingsBoard-based platform, is the cloud side of the greenhouse. It receives telemetry from `gh-node-a` and `gh-node-b` through the Raspberry Pi Gateway `gh-gateway`, raises alarms, runs automatic irrigation and ventilation, and hosts the operator dashboard. This folder keeps the CoreIOT exports under version control so they can be reviewed and imported again.

```mermaid
flowchart LR
    A["gh-node-a<br/>Zone 1 soil, tank, pump, fan, outdoor climate"] --> G["gh-gateway<br/>Raspberry Pi"]
    B["gh-node-b<br/>Indoor climate, Zone 2 soil ADC"] --> G
    G -->|"telemetry and connection events"| AU["GH - Automation"]
    G -->|"telemetry and connection events"| AL["GH - Alarms"]
    AU -->|"setPump / setFan RPC"| G
    AU -->|"Zone 2 soil_moisture"| D["Greenhouse dashboard"]
    AL -->|"active alarms"| D
```

## Files

| File | CoreIOT entity | Purpose |
| --- | --- | --- |
| [`rule-chains/gh-greenhouse-automation.json`](rule-chains/gh-greenhouse-automation.json) | Rule chain `GH - Automation` | Waters Zone 1, ventilates on indoor temperature, derives Zone 2 moisture, and tracks command feedback |
| [`rule-chains/gh-greenhouse-alarms.json`](rule-chains/gh-greenhouse-alarms.json) | Rule chain `GH - Alarms` | Raises and clears connectivity, soil, water and climate alarms |
| [`dashboards/gh-greenhouse-dashboard.json`](dashboards/gh-greenhouse-dashboard.json) | Dashboard `Greenhouse` | Overview and Environment views with active alarms for both nodes |

The exports contain no credentials or entity IDs. The rule chains and the dashboard find both devices by name, so they import into another tenant without remapping.

## Device attributes

Create `gh-node-a` and `gh-node-b` before importing. Their names are fixed in both rule chains and in the dashboard aliases.

| Device | Attribute | Scope | Written by | Purpose |
| --- | --- | --- | --- | --- |
| `gh-node-a` | `soil_min`, `soil_max` | Shared | Operator | Zone 1 moisture limits in %. Require `0 ≤ soil_min < soil_max ≤ 100`. |
| `gh-node-a` | `temp_max` | Shared | Operator | Indoor temperature limit in °C, from −40 to 85. Ventilation and the over-temperature alarm read it from Node A even though the temperature comes from Node B. |
| `gh-node-a` | `gh_rpc_enabled` | Server | Operator | Boolean. Only `true` allows `GH - Automation` to send RPC. |
| `gh-node-a` | `gh_control` | Server | `GH - Automation` | Controller state and the last pump and fan commands, stored as a JSON string |
| Both | `active` | Server | CoreIOT | Device activity. Irrigation requires `true` on Node A. Ventilation requires it on both nodes. |
| Both | `gh_offline`, `gh_dry`, `gh_demoDry`, `gh_low`, `gh_waterFault`, `gh_hot`, `gh_indoorFault`, `gh_air` | Server | `GH - Alarms` | Last alarm state per condition |

The offline alarm depends on CoreIOT inactivity events. Keep each device's `inactivityTimeout` server attribute above its telemetry period.

## Import

1. In **Rule chains**, choose **+ > Import rule chain** for each JSON file in `rule-chains/` and save. Both import as non-root chains.
2. Forward `gh-node-a` and `gh-node-b` messages to both chains, for example from the **Message type switch** in the root rule chain or in the `greenhouse-node` profile's rule chain. Connect `Post telemetry`, `Disconnect Event` and `Inactivity Event` to one **Rule chain** node per chain, and keep the existing step that saves telemetry. Each chain checks the device name and message type itself and drops anything else.
3. In **Dashboards**, choose **+ > Import dashboard** and select `dashboards/gh-greenhouse-dashboard.json`.
4. Set `soil_min`, `soil_max` and `temp_max` on `gh-node-a`. Leave `gh_rpc_enabled` unset or `false` until the pump and fan are ready for automatic control.

Both chains pass messages through a checkpoint on the `SequentialByOriginator` queue, which ThingsBoard creates by default. Each device's samples are therefore processed in order, and all updates to `gh_control` run in sequence on `gh-node-a`.

**Automation drives the real pump and fan on Node A.** Do not control the same output from another automatic source while `gh_rpc_enabled` is `true`.

## Accepted samples

Both chains act only on live data:

- Messages from devices other than `gh-node-a` and `gh-node-b`, messages flagged `backfill` or `replayed`, and samples with a future timestamp are dropped.
- A Node A packet must be a complete controller snapshot with `seq`, `mode`, `pump`, `fan` and `simulated`. A separate measurement such as `{"demo_soil_pct":25}` is ignored.
- A sample is stale 15 seconds after its timestamp, or 5 seconds after while Node A reports demo soil (`demo_soil_pct ≥ 0`). A sample older than the latest stored one is also ignored.

Telemetry that arrives late, for example after a cloud outage, is therefore kept as history but never triggers controls or alarms.

## GH - Automation

### Zone 2 moisture

Node B reports only the raw ADC value `soil_raw`. The chain saves three derived keys on `gh-node-b` with the sample's timestamp:

| Key | Rule |
| --- | --- |
| `soil_valid` | `soil_raw` is an integer from 1900 to 2800 |
| `soil_moisture` | `(2800 − soil_raw) / 8`, capped at 100%, saved only when `soil_valid` is true |
| `soil_in_air` | `soil_raw ≥ 3500` |

Zone 2 moisture is for monitoring only. No rule waters Zone 2.

### When commands are sent

The chain sends RPC only when all of the following hold:

- `gh_rpc_enabled` is `true` and `active` is `true` on `gh-node-a`. Both are read again immediately before each RPC.
- Node A reports physical outputs (`simulated=false`) in Auto.
- The controller is armed. It arms when, with RPC enabled, it processes a Manual sample from Node A less than 1 second old. Switch Node A to Auto afterwards. It disarms when Node A goes offline, its samples become stale or simulated, or `gh_rpc_enabled` is turned off. To re-arm, switch Node A to Manual and back to Auto.

### Irrigation in Zone 1

The soil input is `demo_soil_pct` when it is an integer from 0 to 100. When `demo_soil_pct` is `-1`, the chain uses the physical `soil_moisture`, provided `soil_valid` is `true` and `soil_in_air` is not.

| Action | Condition | RPC |
| --- | --- | --- |
| Start | Soil below `soil_min`, pump off, `water_level_valid` and `tank_water_available` true, irrigation unlocked | `setPump` with `{"on":true,"duration_s":10,"source":"rule"}` |
| Stop | Pump on, and soil at or above `soil_max`, or the soil input or water supply no longer valid | `setPump` with `{"on":false,"source":"rule"}` |

Irrigation starts locked and locks again whenever it observes the pump running in Auto. It unlocks when Zone 1 reaches `soil_max` with the pump off, or when Node A switches from Manual to Auto. Each start requests a 10-second run, and a new start waits for a full wet cycle or a mode change.

### Ventilation

Node B temperature drives the fan with 2 °C of hysteresis:

| Action | Condition | RPC |
| --- | --- | --- |
| Fan on | Temperature above `temp_max` and fan off | `setFan` with `{"on":true,"source":"rule"}` |
| Fan off | Temperature at or below `temp_max − 2` and fan on | `setFan` with `{"on":false,"source":"rule"}` |

The temperature must be from −40 to 85 °C and `active` must be `true` on `gh-node-b`. The latest Node A `mode`, `fan` and `simulated` values must be fresh, recorded within 2 seconds of each other, and show Auto with physical outputs. The first Node B sample after a gap never switches the fan.

If Node B goes offline or its samples become stale, the chain holds the fan in its current state and sends no stop command. Check the fan before leaving the greenhouse unattended.

### Command feedback

Commands are one-way RPC, not persistent and never retried. Each expires within 3 seconds and within the sample's freshness window. A start also expires 1 second (pump) or 5 seconds (fan) after the sample that triggered it. The chain records each command in `gh_control` as `pump` or `fan` with `target`, `status` and `sent`:

| Status | Meaning |
| --- | --- |
| `pending` | Sent, waiting for Node A telemetry |
| `confirmed` | Node A reported the target state within 5 seconds |
| `late` | Node A reported the target state more than 5 seconds after sending |
| `unconfirmed` | No matching Node A telemetry 5 seconds after sending |

The same target is not sent again while a start is pending or unconfirmed, or while a stop has been pending for less than 5 seconds. Unconfirmed commands and failed RPC deliveries reach a log node that writes `Greenhouse: check gh_control on gh-node-a for missing feedback or dispatch errors.`

To reset the controller, delete `gh_control` on `gh-node-a`. The chain starts again disarmed and locked. An invalid `gh_control` value stops automation until it is deleted.

## GH - Alarms

The chain raises or clears an alarm only when a condition changes, then records the result in the matching `gh_*` server attribute. A failed alarm operation leaves the attribute unchanged, so the next sample retries it. Alarm details contain the sample values and limits used, and alarms are not propagated to other entities.

| Alarm type | Device | Severity | Raised when | Cleared when |
| --- | --- | --- | --- | --- |
| `Device offline` | Both | Critical | CoreIOT reports a disconnect or inactivity event | The next accepted sample arrives |
| `Soil dry` | `gh-node-a` | Warning | Physical Zone 1 moisture falls below `soil_min` | Moisture reaches `soil_max`, or demo soil is active |
| `[DEMO] Soil dry` | `gh-node-a` | Warning | `demo_soil_pct` falls below `soil_min` | Demo soil reaches `soil_max`, or demo mode ends (`demo_soil_pct = -1`) |
| `Water sensor fault` | `gh-node-a` | Major | `water_level_valid` is not `true` | The water reading is valid again |
| `Low water level` | `gh-node-a` | Warning | `tank_refill_needed` is `true` with a valid water reading | `tank_refill_needed` is `false` |
| `Zone 2 soil probe in air` | `gh-node-b` | Warning | `soil_raw ≥ 3500` | `soil_raw < 3500` |
| `Indoor sensor fault` | `gh-node-b` | Major | `temperature` is missing or outside −40 to 85 °C | A valid temperature arrives |
| `Over temperature` | `gh-node-b` | Major | Temperature rises above `temp_max` | Temperature falls to `temp_max − 2` or below |

Soil alarms use the same soil input as irrigation. Between `soil_min` and `soil_max`, a soil alarm keeps its current state.

## Greenhouse dashboard

The dashboard resolves the aliases `gh-node-a` and `gh-node-b` by device name. Its default time window is the last 24 hours in real time without aggregation.

| View | Widgets |
| --- | --- |
| Overview | Inside (Node B), Outside (Node A SHT40), Outputs, Water tank, Zone 1, Zone 2, inside and outside temperature chart, active alarms for each node |
| Environment | Inside, Outside, RS485 Modbus errors, temperature, relative humidity and illuminance charts |

The Zone 2 card shows `soil_moisture` from `GH - Automation`. The alarm tables show alarms raised by `GH - Alarms`.

## Updating the exports

1. Export the rule chain or dashboard from CoreIOT.
2. Replace the matching file in this folder and keep its name.
3. Keep device aliases by name rather than by entity ID.
4. Review the diff for tokens, credentials and entity IDs before committing.
