# Greenhouse Dashboard

The dashboard runs on the Raspberry Pi and connects to both greenhouse nodes through the local MQTT broker. Monitoring and control remain available over the local network when the internet connection drops.

## Features

- Compare indoor and outdoor temperature and humidity.
- Track light intensity, tank water level, and soil moisture in Zone 1. Zone 2 shows the raw soil sensor reading.
- Review up to 60 minutes of sensor history and recent events.
- Check device status, spot stale readings, and monitor the CoreIOT connection and gateway queue.
- Switch between English and Vietnamese and choose a light, dark, or system theme.

## Access and controls

**Viewers** can see live readings, charts, and events. **Operators** can also switch Node A between manual and automatic modes, control the fan, and run the pump for 1–300 seconds.

The dashboard blocks pump starts when water readings are stale, invalid, or too low. It displays the pump and fan states reported by Node A.
