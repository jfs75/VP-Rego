# Installation

[Svensk version](install.sv.md)

This guide takes you from a blank ESP32 board to a heat pump in Home Assistant. Read the [warning in the README](../README.en.md#warning) before you start.

## 1. What you need

- The hardware in [hardware.en.md](hardware.en.md), wired according to the diagram.
- **ESPHome 2026.10 or newer** (tested with 2026.11). Either the *ESPHome Device Builder* add-on in Home Assistant or ESPHome on your computer (`pip install esphome`).
- A USB cable to the ESP32 board for the first install.
- A 2.4 GHz Wi-Fi network that reaches the boiler room.
- Your pump's firmware version. VP-Rego is tested on **Rego 637, firmware 3.04**. If yours is different: remove the nightly clock sync before installing, see [Other firmware](../README.en.md#other-firmware).

## 2. Put the files in the ESPHome folder

Download the repository and put the following in your ESPHome folder (in Home Assistant it is `/config/esphome/`):

```
esphome/
├── vp-rego.yaml
├── rego6xx/                 (the whole folder)
└── vp-rego/
    ├── security.yaml
    └── secrets.yaml.example
```

The `docs/` folder and the other files are not needed on the device.

## 3. Create secrets.yaml

All passwords and keys for VP-Rego live in `vp-rego/secrets.yaml`, separate from ESPHome's shared `secrets.yaml`.

1. Copy `vp-rego/secrets.yaml.example` to `vp-rego/secrets.yaml` in the same folder.
2. Fill in your own values:

| Key | What |
| --- | --- |
| `rego_wifi_ssid` | Your Wi-Fi name |
| `rego_wifi_password` | Your Wi-Fi password |
| `rego_api_key` | Encryption key for Home Assistant, see below |
| `rego_ap_password` | Password for the fallback network "VP-Rego fallback", at least 8 characters |
| `rego_web_user` | User name for the ESPHome page and for controlling the panel on /rego |
| `rego_web_password` | Password for the same login |

**The API key** is 32 random bytes in base64: 44 characters ending in `=`. Make your own with the *Generate* button on [esphome.io/components/api](https://esphome.io/components/api.html), or with:

```
python3 -c "import os,base64;print(base64.b64encode(os.urandom(32)).decode())"
```

Never use a key you have seen in someone else's file. Never publish `secrets.yaml`. It is listed in `.gitignore`.

## 4. Optional changes in vp-rego.yaml

At the top of the file under `substitutions:`:

- `device_name: vp-rego` is the network name (`vp-rego.local`). Change it if you have more than one.
- `friendly_name: Värmepump` is the name in Home Assistant.

Further down:

- `time:` uses the time zone `Europe/Stockholm` and Swedish NTP servers. Change them if you live elsewhere. The time is used to keep the pump's clock right.
- `p1_pump_internal: "true"` hides **Radiatorpump** (output P1, an extra external pump most people do not have). The controller switches the output on in heating even with no pump connected. If you have a pump on P1, set `"false"`.
- The pins are under `uart:`. Only change them if you wired other pins than GPIO32/33.

## 5. First install (over USB)

The first time, the firmware has to go in over a USB cable. After that, updates are wireless.

**With ESPHome Device Builder in Home Assistant:**

1. Open ESPHome. VP-Rego shows up as a device once the files are in the folder.
2. Click **Install** → **Manual download** → **Factory format**. The first build takes a few minutes.
3. Connect the ESP32 board to your computer with USB and open [web.esphome.io](https://web.esphome.io) in Chrome or Edge.
4. Click **Connect**, pick the board's port, then **Install**, and choose the file you downloaded.

If you use Home Assistant in the browser on the same computer the board is plugged into, you can choose **Install** → **Plug into this computer** instead.

**With ESPHome on your computer:**

```
esphome run vp-rego.yaml
```

Pick the USB port when asked.

If the computer does not find the board, you need a driver for the board's USB chip (usually CP210x or CH340). Some boards also need the **BOOT** button held down while the install starts.

## 6. Wi-Fi

After the install the ESP restarts and connects to your Wi-Fi.

If it cannot find your Wi-Fi, for example because the password is wrong, it starts its own network called **VP-Rego fallback** after about a minute:

1. Connect to it with your phone. The password is `rego_ap_password`.
2. A page opens automatically. If not, go to `http://192.168.4.1`.
3. Pick your Wi-Fi and enter the password. The ESP restarts and connects.

To change Wi-Fi permanently: edit `vp-rego/secrets.yaml` and install again.

## 7. Add it to Home Assistant

1. Go to **Settings → Devices & services**. VP-Rego should show up as a newly discovered ESPHome device.
2. Click **Configure** and enter your API key (`rego_api_key`).

If it does not show up: **Add integration → ESPHome** and enter `vp-rego.local` or the ESP's IP address.

The entities have Swedish names. You can rename them in Home Assistant.

## 8. Connect to the pump

1. Unplug any other interface from the service port. **Only one device may be on the port at a time.**
2. Preferably switch the heat pump off at its isolator while you connect the cable.
3. Plug in the DB9 connector and switch the pump back on.
4. Check that the sensor **Kontakt med pumpen** (contact with the pump) turns *on* and that the temperatures appear.

## 9. Read first, write later

1. **Let it only read for at least a day.** Change nothing. Compare temperatures, outputs and the display with what the pump itself shows.
2. **Try writing the heat curve** (menu 1.1): note the value, change it one step, check in the pump's menu that it changed, then change it back.
3. **Take the other settings one at a time** and check every change on the pump's display.

## 10. The web pages

| Address | What |
| --- | --- |
| `http://vp-rego.local/rego` | The heat pump's own page: overview, display and panel, alarms, temperatures, outputs and settings. Open without login. The start page sends you here. |
| `http://vp-rego.local/?esphome=1` | The ESPHome page with logs and **Registerverktyg** (custom registers, register scanner, search in the pump's memory). Needs the login. |

The panel on /rego controls the pump as if you pressed its keys. Controlling the panel remotely (keys, knob and access level) needs the login. It is asked for when you tick Remote control the panel (Fjärrstyr panelen). The factory level only works while the display shows the version screen.

The settings on /rego (heat curve, room setpoint, time for the hot water peak and so on) can be changed **without a login** by anyone who can reach the page. So do not open it to the internet without protection of your own in front, for example a VPN or Cloudflare Access.

The page follows the browser language the first time. Switch with **SV | EN** at the top right; the choice is remembered in that browser. The text on the pump display itself is always Swedish.

### Fast restart

After the compressor stops, the pump waits 15 minutes (the restart timer) before the compressor may start again. **Snabbåterstart (20 s)** does the same as service menu 5.6 and shortens the wait to 20 seconds.

- It is on /rego under **Remote control the panel** (Fjärrstyr panelen) and needs the login.
- It bypasses the compressor's protection against frequent starts once. Use it only when needed, for example when testing or servicing, never from an automation.
- Technically it moves timer 0x04:0x000A (time since compressor stop) forward so that 20 s of the lock remains. The value is computed from what the pump reported, the timer is only moved forward, and nothing is written when the lock already has 20 s or less left. The timer is in RAM, so there is no flash write. Tested on firmware 3.04. The compressor only starts once the pump has a demand, so without one nothing visible happens. The restart time (900 s) is the setting in 0x0061. It must never be changed.

**If you want the button in Home Assistant too:** add `fast_restart_internal: "false"` under `substitutions:` in your own YAML file (or change the value at the top of `vp-rego.yaml`) and install again. It then shows under Configuration on the device and on the ESPHome page. Keep in mind that it is then no longer protected by the /rego login but by Home Assistant's own access control.

### Hot water peak in a time window

The hot water peak is the pump's legionella run: at regular intervals (menu 2.2) the hot water is heated to a higher temperature (menu 2.6), the last part with the electric heater. The pump has no setting for the time of day. Once the timer has run out, the peak is done at the next ordinary hot water heating, whatever the time.

With a time window, for example 19:00–07:00, the ESP does the run instead:

- Set the times on /rego under **Time for hot water peak**, or with *Varmvattenspets i tidsfönster* (on/off), *Varmvattenspets tidigast* (earliest) and *Varmvattenspets senast* (latest) in Home Assistant. The function is off by default.
- The run starts when the window opens, the last time before the pump's timer would run out. It is over once the hot water has passed the peak temperature, usually within an hour or two, and stays inside the window if that is at least 2 hours long.
- The ESP starts **extra hot water**, which heats to the same temperature, stops it when the temperature is reached and sets the pump's timer to the full interval. These are timers in the pump's RAM, so VP-Rego makes no flash write.
- **The pump's own timer is the backup.** If the ESP is not there, or the run does not reach the temperature, the timer is left alone and the pump does the peak itself as usual. So the time between two runs does not get longer than what is set in the pump. After two failed tries in a row it is left to the pump. If the ESP restarts during a run, extra hot water stays on until its time is up, at most three hours.
- The heater is used even if *Elpatron tillåten* (heater allowed) is off or add-heat is blocked, just as when the pump does the peak itself.
- The peak must be switched on in the pump. If the interval in menu 2.2 is 0, nothing happens.
- The button *Kör varmvattenspets nu* (run the peak now) in Home Assistant and on the ESPHome page starts a run right away, also outside the window.

How the pump does the peak was read out of firmware 3.06. Starting and stopping extra hot water has been tested on 3.04, but not setting the timer.

## 11. Updating

1. Download the new version.
2. Replace `vp-rego.yaml`, `rego6xx/` and `vp-rego/security.yaml`. **Keep your `vp-rego/secrets.yaml`.**
3. Install wirelessly: **Install → Wirelessly** in ESPHome, or `esphome run vp-rego.yaml`.

## Troubleshooting

| Problem | Check |
| --- | --- |
| *Kontakt med pumpen* is off, no values | The diode's direction (band towards the pump), that TX and RX are not swapped, that GND is connected, and that no other interface is plugged in at the same time. |
| Values come and go | Cable length and connectors. The pump does not answer for about 9 seconds around every full hour on its own clock; that is normal. |
| The ESP does not reach Wi-Fi | Antenna (U modules need an external antenna) and distance. See section 6. |
| Home Assistant says the key is wrong | `rego_api_key` in `vp-rego/secrets.yaml` must match what you entered in Home Assistant. |
| The display on /rego freezes for a while after you save a setting | Known pump behaviour. It catches up by itself after 1–3 minutes, and control keeps working meanwhile. |

The log on the ESPHome page shows the traffic to and from the pump.
