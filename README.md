# ESP32-C3 Home Automation Remote

Battery-powered 3-button remote for Home Assistant, using two ESP32-C3 SuperMini boards.

## Architecture

```
[Remote]  ──ESP-NOW──▶  [Base Station]  ──MQTT──▶  [Home Assistant]
 battery                  mains/USB
 deep sleep               always on
 PlatformIO               ESPHome
```

The remote never connects to WiFi. It wakes on button press, fires an ESP-NOW packet (~100ms total), and goes back to deep sleep (~43µA). The base station receives the packet and forwards it to MQTT.

## Hardware

Both devices use an **ESP32-C3 SuperMini**.

### Remote — buttons
Each switch connects one leg to the GPIO, the other to GND. Internal pull-ups are enabled.

| Button | GPIO |
|--------|------|
| 1      | 3    |
| 2      | 4    |
| 3      | 5    |

### Remote — battery voltage divider
Measures single-cell LiPo (3.0–4.2V). Voltage is included in every packet.

```
BAT+ ── R1 (1MΩ) ── GPIO1 (ADC) ── R2 (1MΩ) ── GND
                                 └── 100nF (optional, improves ADC accuracy)
```

Draw: ~2µA continuous.

## MQTT Topics

Published by the base station on every button press:

| Topic                      | Payload | Description              |
|---------------------------|---------|--------------------------|
| `home/remote/{id}/button1` | `ON`    | Button 1 pressed         |
| `home/remote/{id}/button2` | `ON`    | Button 2 pressed         |
| `home/remote/{id}/button3` | `ON`    | Button 3 pressed         |
| `home/remote/{id}/battery` | mV      | Battery voltage in mV    |

`{id}` is `REMOTE_ID` from `remote/include/board.h` (default: `1`). Multiple remotes are supported — give each a unique ID.

## Setup

### 1. Flash the base station
```
cd base
esphome run base_station.yaml
```
Fill in `base/secrets.yaml` with your WiFi credentials and MQTT broker IP first.

### 2. Get the base station MAC and WiFi channel
From the boot logs:
```
[espnow_base] WiFi channel: 13
[W][wifi:...] Local MAC: F0:F5:BD:FB:A1:D8
```

### 3. Configure the remote
Edit `remote/include/board.h`:
```cpp
const uint8_t BASE_MAC[]    = {0xF0, 0xF5, 0xBD, 0xFB, 0xA1, 0xD8};
const uint8_t WIFI_CHANNEL  = 13;
const uint8_t REMOTE_ID     = 1;
```

### 4. Flash the remote
```
cd remote
pio run -t upload
```

## Home Assistant sensor example

```yaml
mqtt:
  sensor:
    - name: "Remote 1 Battery"
      state_topic: "home/remote/1/battery"
      unit_of_measurement: "%"
      value_template: "{{ [[(((value | int) - 3000) / 12) | round(0), 0] | max, 100] | min }}"
```
