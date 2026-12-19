# PS3Waker development

The controller runs in VHCI Classic-only mode on the original ESP32; only the
foreground Arduino loop operates the controller. HCI and ACL packets, SDP
search/attributes and the two HID channels are served by a small protocol
engine. See NOTICE for the documented BD remote layout and identity.
The ESP32 does not clone a controller address.

The first-generation BD remote is identified by Sony VID 0x054c, PID 0x0306,
Bluetooth name BD Remote Control, and observed peripheral class 0x00250c.
The report is HIDP input with report ID 1, three button bitmap bytes, one remote
key, five constant bytes, press indicator and battery byte. The generated
descriptor describes ten vendor payload bytes and one standard Battery Strength
byte after the report ID.

The pairing window is explicit and bounded to 60 seconds. Only the first
candidate can complete registration within it. SDP-only disconnects do not
erase the candidate; local registration is saved after both HID channels
configure, neutral report delivery and a short dwell. Any received link key
is saved; a remote without a key may register by observing the HID session.
Outside the window the address is restricted to that saved PS3. The host can
still reject registration; verify the XMB result. No automatic PIN guessing.

A remote action connects to the saved BD address, authenticates if a key was
saved, configures HID control and interrupt channels and sends one button
report followed by release. Ordinary successful actions use normal disconnect
reason 0x13 after delivery. Every HID input report uses full emulated battery
level 5/5; an initial neutral report precedes the first action.
The long PS action holds for 2 seconds, then retains the same HID connection
for explicit navigation/confirmation keys (including over MQTT). It closes
normally after 30 seconds idle, after 90 seconds total, on explicit End remote
session or if the host disconnects. Other operations remain blocked during
this session. The automatic Power Off action uses the same long-PS HID session
but hides manual navigation; it sends two separate 180 ms Enter presses,
each after an elapsed 1000 ms from the preceding neutral release, then closes
after another 1000 ms. No blocking delays, reconnect or optimistic state
change. A configured ICMP monitor must have a latest successful reply;
without monitoring the explicit command assumes the user has verified On.
No radio activity is scheduled on boot or by HTTP/MQTT status polling.

The optional manual Bluetooth probe uses ACL signaling echo only and can wake
the PS3 even when the echo times out. It never classifies power state and is
never scheduled automatically. The independent ICMP monitor uses the ESP-IDF
socket-based ping task on STA Wi-Fi, one echo per five seconds; callbacks publish
only atomic results. The loop drains completed sessions and discards results
from stale Wi-Fi or IP configurations. Its separate NVS key preserves the
existing network/bond record layouts; the first successful reply persists
validation once per configured address. Three missed replies infer standby,
never guaranteed power state. The MQTT sensor publishes the inferred console power state.

## Regression tests

```bash
bash tests/run.sh
python3 tests/test-release.py
python3 tests/test-promotion.py
```

The host-side suite exercises protocol handling, networking, state monitoring,
the portal and release packaging.
Optional installer test: Python Playwright and Chromium, then
`python3 tests/test-web-installer.py`.

## Hardware regression tests

- Build with pinned SDK and flash original ESP32. Verify HCI initialization.
- Record PS3 CECH model and firmware; register the BD remote in XMB.
- Confirm saved registration after ESP32 reboot, verify no spontaneous wake.
- Test short PS and directional keys while on; verify report interpretation.
- Power the PS3 off normally and test Power On from red standby.
- Confirm normal disconnect and continued availability of real controllers.
- With console on, test long PS, visually select shutdown, confirm with
  Enter/Cross, verifying menu navigation.
- Test automated Power Off from XMB on the same connection. Verify two Enter
  presses, actual standby, monitor status, no further reconnect, and refusal
  when monitoring is configured but has no current echo reply.
- Configure PS3 IPv4, validate the first ICMP reply while on, then shut down.
  Confirm inferred standby after three timeouts without waking the PS3.
  Reboot ESP32 in standby; confirm persisted verification. Disconnect STA and
  check unknown, reconnect, change/clear IP and verify old results are ignored.
- Test Wi-Fi STA/fallback, MQTT discovery/action/availability and factory reset.
