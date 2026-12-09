# SENG3030 Control Panel

A desktop app that tells our M5StickC devices which MQTT topics to subscribe to.

## Requirements
- Python 3.10 or newer (tkinter is included with the standard Windows installer)
- `pip install -r requirements.txt`

## Run
```
python control_panel.py              # uses config.json next to the script
python control_panel.py other.json   # uses a different config file
```

## Using the panel
1. The panel connects and listens to `SENG3030/#`; every topic seen appears in the tree on the left
   with its message count and last value (binary payloads show as `<N bytes>`).
2. Click a row: a branch selects `branch/#` (everything below it), a leaf selects that exact topic.
   The selected topic can also be edited by hand.
3. Pick a device on the right and press **Subscribe** or **Unsubscribe**.
   Topics must start with `SENG3030/` and `#` may only be the last level.
4. The list shows the device's own report if it sent one, otherwise what this panel has sent.
5. **Send defaults** subscribes the device to its defaults from `config.json`;
   **Save current list as defaults** writes the current list back to `config.json`.

## Configuration (`config.json`)
| Key | Meaning |
|-----|---------|
| `broker.host`, `broker.port`, `broker.use_tls` | MQTT server address and TLS setting |
| `broker.username`, `broker.password` | MQTT login used by the panel |
| `root_topic` | Class root; the panel listens to `<root_topic>/#` to discover topics |
| `day` | Class section, part of every topic (`SENG3030/<day>/...`) |
| `controller` | Username the control messages are sent under |
| `devices` | Device usernames that can be controlled |
| `default_subscriptions` | Topics each device should subscribe to when "Send defaults" is pressed |

## Control message format
| Topic | Payload |
|-------|---------|
| `SENG3030/<day>/<controller>/<device>/subscribe` | the topic the device should subscribe to |
| `SENG3030/<day>/<controller>/<device>/unsubscribe` | the topic the device should unsubscribe from |
| `SENG3030/<day>/<device>/subscriptions` (sent by the device, retained) | the device's current subscriptions, one per line |
