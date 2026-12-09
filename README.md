# SENG3030-IoT-Project

IoT prototype for SENG3030: every M5StickC device sends its sensor data and
microphone clips over MQTT, and displays / plays whatever topics the Control
Panel tells it to subscribe to.

Team: Ritik Vyas, Che-Ping Chien, Ngoc Hai Nguyen, Donggyu Kim

## Layout
| Path | What it is |
|------|------------|
| `platformio.ini`, `src/`, `include/` | Device firmware (one PlatformIO project, the same firmware runs on every device) |
| `control_panel/` | Python Control Panel (see `control_panel/README.md`) |

### Firmware modules
| Module | Job |
|--------|-----|
| `main.cpp` | Sets up and runs every module |
| `mqtt_manager` | Wi-Fi, MQTT connection, Control Panel commands, subscription report, routes audio |
| `subscription_manager` | List of topics the device is subscribed to |
| `message_store` | Latest message of each received topic |
| `display_manager` | Shows the received topic and value under the status bar |
| `shake_manager` | Shake unlocks the display and beeps |
| `sensor_publisher` | Sends all sensor data every second; power button toggles it; green / blue background |
| `mic_manager` | Records the latest clip; front button sends it |
| `audio_manager` | Plays received clips and the beep; switches between microphone and speaker |

## Device setup
1. Copy `include/secrets_example.h` to `include/secrets.h` (git ignores it).
2. Fill in your Wi-Fi name and password and your MQTT username and password.
   `CONTROLLER_USERNAME` is the username the Control Panel logs in with.
3. Build and upload with PlatformIO.

## Buttons
| Button | Action |
|--------|--------|
| Power button, single click | Turn sensor sending on / off (green = sending, blue = not sending) |
| Front (M5) button | Send the latest audio clip |
| Shake | Show the next received message and beep |

## MQTT topics
`<device>` is the device's MQTT username, `<controller>` the Control Panel's.

| Topic | Sent by | Payload |
|-------|---------|---------|
| `SENG3030/Friday/<device>/sensor/battery` | device, every second | e.g. `4012 mV` |
| `SENG3030/Friday/<device>/sensor/sht_temperature`, `sht_humidity` | device | e.g. `23.10 C`, `41.20 %rH` |
| `SENG3030/Friday/<device>/sensor/qmp_temperature`, `qmp_pressure`, `qmp_altitude` | device | e.g. `23.40 C`, `101325.00 Pa`, `12.30 m` |
| `SENG3030/Friday/<device>/sensor/imu_accel`, `imu_gyro` | device | `X: 0.01 Y: 0.02 Z: 1.00` |
| `SENG3030/Friday/<device>/mic/bytes` | device, front button | raw 16-bit 44.1 kHz audio, pieces of 9600 bytes |
| `SENG3030/Friday/<device>/mic/meta` | device, after the last piece | `numbytes: nnnn` |
| `SENG3030/Friday/<controller>/<device>/subscribe` | Control Panel | topic to subscribe to |
| `SENG3030/Friday/<controller>/<device>/unsubscribe` | Control Panel | topic to unsubscribe from |
| `SENG3030/Friday/<device>/subscriptions` | device, retained | current subscriptions, one per line |

The control topics carry the `SENG3030/Friday/` root because the class broker
refuses topics outside `SENG3030/`.
