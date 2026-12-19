# BRUNOsys – PS3Waker

PS3Waker provides local and network-based power control for the PlayStation 3
using an ESP32 with Bluetooth Classic. It operates as a Bluetooth BD remote
and requires no modifications to the console, USB connection to the PS3 or
external switching hardware.

## Features

- Power On and Power Off using the PS3's native Bluetooth remote interface.
- ICMP-based console power monitoring without opening a Bluetooth connection.
- Local web interface with pairing, remote controls and network settings.
- HTTP API, MQTT and automatic Home Assistant discovery.
- Persistent Bluetooth registration and network configuration.
- Browser-based installation and firmware updates.

## Hardware requirements

- Original ESP32-WROOM-32 or ESP32-WROVER with at least 4 MB flash.
  ESP32-C3, S2, S3, C6 and other devices without Bluetooth Classic are not supported.
- Independent USB power supply for the ESP32.
- PlayStation 3 connected to mains power.
- Local Wi-Fi network for MQTT, Home Assistant and console power monitoring.

## Installation

Use the GitHub release downloads or the project's browser-based firmware
installer. The factory image is intended for first-time installation; an
app-only update preserves settings with the compatible partition layout.

To build from source, activate ESP-IDF 6.1.1. Arduino-ESP32 4.0.0 and
ESP-MQTT 1.1.0 are provided as pinned components.

```bash
./build.sh
./flash.sh --port /dev/cu.usbserial-XXXX --monitor
```

The port can be omitted if exactly one supported USB serial port is detected.
Use `./build.sh --reset-config` to regenerate incompatible SDK settings.
Erasing the flash removes all saved configuration and registration data.

## Setup

1. Join the **PS3Waker** Wi-Fi access point (password: `ps3power`).
   Open the captive portal or http://192.168.4.1/.
2. Switch on the PS3. In XMB open **Settings → Accessory Settings →
   Register BD Remote Control**.
3. Select **Pairing & reset → Start pairing** in the web interface. Complete
   registration on the PS3 within the 60-second pairing window.
4. Under **Network & MQTT**, select Station mode and configure your Wi-Fi
   network. After the ESP32 restarts, open http://ps3waker.local/ or its DHCP address.
5. Under **Power state monitoring**, configure the PS3's IPv4 address.
   Use a DHCP reservation to keep the address stable.

The setup access point is available independently of Bluetooth. In station
mode the access point is disabled; if Wi-Fi connection fails, the setup
access point returns after 30 seconds.

## Console controls

| Control | Function |
| --- | --- |
| Power On | Wake the PS3 from standby with the PS button |
| Power Off | Shut down through the native power menu |
| Power menu | Open the native power menu for manual navigation |
| Controller controls | PS, directional keys, Enter, Cross, Back and media controls |
| End remote session | Disconnect the active manual remote session |

Power Off uses a single Bluetooth HID session for the long PS press and two
Enter presses. The connection is released after the command sequence or when
the console disconnects. The sequence assumes the standard PS3 shutdown menu
and default selection.

When power monitoring is enabled, Power Off requires a successful latest
ICMP reply. Without monitoring, use Power Off only while the console is on:
a Bluetooth connection may otherwise wake the PS3.

The manual power menu retains its connection while navigating and closes
after 30 seconds of inactivity, 90 seconds maximum, explicit disconnect or
host disconnect. The emulated remote reports a full battery level.

**Remove pairing** clears saved registration without affecting network settings.
**Factory reset** resets all local settings.

## Power state monitoring

PS3Waker checks the configured console IP every five seconds. Monitoring
uses the network rather than Bluetooth and does not occupy a controller slot.

| State | Meaning |
| --- | --- |
| `on` | Console responds to ICMP |
| `off` | Three consecutive missed replies after the IP has been verified |
| `unknown` | Monitoring disabled, IP not yet verified, Wi-Fi unavailable or local probe error |

Standby is inferred from network reachability. A network interruption or
reassigned IP can affect the reported state. Command delivery and console
power state are reported separately.

## HTTP API

| HTTP request | Function |
| --- | --- |
| GET /status or /power/status | Device and console status |
| POST /power | Power On |
| POST /power/off | Power Off |
| POST /power/menu | Open power menu |
| POST /remote | Form field `key` using an MQTT command below |
| POST /power/settings | Save PS3 IPv4 address (field `ps3_ip`; empty disables monitoring) |
| POST /power/probe | Manual Bluetooth connection diagnostic; may wake PS3 |
| POST /pair | Open BD remote registration |
| POST /repair | Remove local registration; requires `confirm=yes` |
| POST /factory-reset | Reset local settings; requires `confirm=yes` |

## MQTT and Home Assistant

Enable MQTT and optionally **Home Assistant discovery** under **Network & MQTT**.
The base topic is `ps3waker/ps3waker_<bluetooth-mac>`.

| Topic suffix | Payload or content |
| --- | --- |
| /command | One of the commands below (non-retained only) |
| /result | Command acceptance or rejection |
| /status | Bluetooth and ICMP power-monitor status JSON |
| /availability | online / offline |

Home Assistant discovers the following buttons, together with a separate
**Console power** sensor.

| Button | MQTT command |
| --- | --- |
| Power On | power |
| Power Off | power_off |
| Power menu | power_menu |
| PS button | ps |
| Enter / Cross / Back | enter / cross / back |
| Up / Down / Left / Right | up / down / left / right |
| Play / Pause / Stop | play / pause / stop |
| End remote session | end_remote |

The console power sensor uses the `consolePower` field of the status payload.

## Network security

PS3Waker is designed for a trusted local network. HTTP and MQTT are
unencrypted, the local portal is unauthenticated, and the setup access point
uses a documented password. Do not expose the device directly to the internet.
Wi-Fi and MQTT credentials and Bluetooth registration are stored in the
ESP32's local non-volatile storage. Pair only with trusted devices.

## Development and license

See [Development](docs/DEVELOPMENT.md) and [Build and release](docs/RELEASING.md).

GPL-3.0-only. Copyright and attribution: Benedikt Hübschen (BRUNOsys).
See [LICENSE](LICENSE), [NOTICE](NOTICE) and
[third-party notices](THIRD_PARTY_NOTICES.txt).

Independent project. Not affiliated with or endorsed by Sony Interactive
Entertainment. PlayStation is a trademark of its respective owner.
