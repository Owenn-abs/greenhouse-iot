# Greenhouse Dashboard

The dashboard runs on the Raspberry Pi and connects to both greenhouse nodes through the local MQTT broker. Monitoring and control remain available over the local network when the internet connection drops.

## Features

- Compare indoor and outdoor temperature and humidity.
- Track light, tank level and soil moisture in both zones. Zone 2 estimates moisture from its raw ADC reading using the same reference points as Zone 1. Compare both percentages in History or inspect Zone 2 ADC separately.
- Open the greenhouse map to compare the two growing zones and check the tank, pump, and fan.
- Inspect each node’s sensors, connection, last update, and reporting interval.
- Monitor Pi resources, local services, the CoreIOT connection, and the gateway queue.
- Browse sensor charts for the last hour, 6 hours, 24 hours, 7 days, or 30 days. Export every recorded sample in the selected window as CSV with UTC+7 timestamps.
- Review watering history. Totals use only live runs where the Pi observed both pump transitions. The log labels simulated runs and gaps in coverage.
- Check active and past alerts for connection loss, sensor faults, low water, indoor temperatures above 32 °C, and Zone 1 moisture below 35%. Alerts never trigger controls.
- Schedule one-time, daily, or weekly runs in Vietnam time (UTC+7). Each schedule targets either bench or live outputs and requires Auto mode. Missed starts appear in alert history and are never replayed.
- Switch between English and Vietnamese and choose a light, dark, or system theme.

## Access and controls

**Viewers** can inspect the dashboard, review history, and export CSV files. **Operators** can also switch Node A between manual and automatic modes, control the fan, run the pump for 1–300 seconds, and manage schedules.

Node A times pump runs locally. The Pi sends a separate stop command for scheduled fan runs (1–1,440 minutes). If the Pi, MQTT link, or telemetry fails, the fan may stay on. Check its state before leaving it unattended.

Schedules skip busy outputs and report observed state changes. Avoid assigning the same output to a local schedule and a CoreIOT rule at the same time. Both use the same MQTT rule source, so the dashboard cannot distinguish their commands from telemetry alone.

The dashboard blocks pump starts when water readings are stale, invalid, or too low. It displays the pump and fan states reported by Node A.
