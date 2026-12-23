# VP-Rego

ESPHome firmware for IVT heat pumps with the Rego 600-series controller. An ESP32 board connects directly to the pump's service port and makes the pump available in Home Assistant and on its own web page.

**Tested on:** IVT Greenline HT Plus with **Rego 637, firmware 3.04**. If your pump has other firmware, read [Other firmware](#other-firmware) before you install.

[Svensk version](README.md)

## Warning

> **Use entirely at your own risk.**
>
> VP-Rego reads from and writes to the controller in your heat pump. A mistake in wiring, hardware, software or settings can cause incorrect operation, damage to the pump or other equipment, high electricity costs or a cold house. The project is provided as is, without any warranty, and the authors accept no responsibility for what happens to your pump, your house or anything else. Read the [LICENSE](LICENSE).
>
> - This project is not affiliated with IVT or Bosch.
> - Tampering with the pump may affect its warranty and insurance.
> - The settings on /rego can be changed without a login by anyone who can reach the page. Do not open it to the internet without protection of your own in front.
> - Settings are stored in the pump's flash memory. Do not change them from frequently running automations.
> - The service and factory access levels give access to settings that can damage the pump. Do not change anything you do not understand.
> - Work in the fuse box or on fixed wiring must be done by a licensed electrician. The connection described here is low voltage through the service port.

## Tested on

| Pump | Controller | Firmware | Status |
| --- | --- | --- | --- |
| IVT Greenline HT Plus | Rego 637 | 3.04 | **Verified**, in daily use |
| Other pumps with Rego 600–637 | Rego 6xx | – | Not tested. The base component supports the whole series, but menu addresses and panel control may differ between firmware versions. |

## Start by only reading

Always do this, in this order. Do not move on until the previous step works.

1. **Read for at least a day without changing anything.** Check that *Kontakt med pumpen* (contact with the pump) stays on and that temperatures, outputs (compressor, add-heat, pumps) and the display match what the pump itself shows. VP-Rego writes nothing to the pump as long as you do not change a setting or click in the panel. The exceptions are the clock sync, see [Other firmware](#other-firmware), and the [hot water peak in a time window](docs/install.en.md#hot-water-peak-in-a-time-window) if you switch it on.
2. **Write one harmless setting.** Start with the **heat curve** (menu 1.1). Note the value, change it one step in Home Assistant and check in the pump's menu 1.1 that it changed. Then change it back and check again.
3. **Take the other settings one at a time** and check every change on the pump's display.
4. **Do not touch the service and factory levels** unless you know exactly what you are doing.

## Other firmware

Everything is verified on firmware 3.04. The basic protocol is the same across the Rego 600 series, but menu addresses and panel control differ between versions. The firmware version is shown on the pump's version screen, see the pump's manual. It is also in register 0x0041 (raw 3040 = 3.04), which the register scanner can read.

If your pump has firmware other than 3.04:

- **Remove the nightly clock sync before you install.** In `vp-rego.yaml` under `time:` → `on_time:`, remove the block with `hours: 3`. It steps through the pump's menus with addresses that are only checked on 3.04.
- Do the reading step above extra carefully, and compare every value with the pump's display.
- Be careful with the panel and the access levels on /rego.
- Please report what works on your version.

## Features

- **Sensors:** all GT sensors (radiator return, outdoor, hot water, room, hot gas, heat carrier, brine), setpoints and add-heat power.
- **Operation:** operating mode in plain words (what the pump is doing and why), compressor, add-heat steps 1 and 2, pumps, diverter valve, alarm and the panel LEDs.
- **Display:** the pump's four text rows, latest alarm and alarm history.
- **Timers and running hours:** add-heat timer, restart timer, time until the immersion heater starts, next hot water peak, and running hours (menu 7).
- **Effect of the room sensor:** how much the room sensor raises or lowers the setpoint right now. Shows whether the heat curve is too high or too low.
- **Settings you can change:** heat curve, fine adjustment, coupling difference, hot water difference, curve adjustment at −35 to +20 °C, room setpoint, room sensor influence, summer disconnect, add-heat timer and add-heat block temperature. Also extra hot water, holiday mode, hot water stop temperature, electric heater allowed and external control.
- **Fast restart:** the same as service menu 5.6, shortens the restart timer to 20 s. It sits under the remote panel on /rego and needs the login, see the [installation guide](docs/install.en.md#fast-restart).
- **Hot water peak in a time window:** the legionella run can be kept to a part of the day, for example 19–07. Off by default, see the [installation guide](docs/install.en.md#hot-water-peak-in-a-time-window).
- **Clock sync:** the pump's clock is checked every hour and set automatically through menu 10 if it drifts.
- **Own web page** (`/rego`): overview, display, a clickable panel and the alarm log. In English or Swedish (SV | EN at the top right).
- **Register tools** on the ESPHome page: custom registers, register scanner and search in the pump's memory. The tools only read.

A complete register list is in [docs/registers.en.md](docs/registers.en.md). The entities in Home Assistant are in Swedish. The web page follows the browser language and can be switched between English and Swedish.

## Hardware in short

An ESP32, a Schottky diode, a 10 kΩ resistor and a DB9 connector.

![Wiring diagram](docs/wiring.png)

Details on which ESP32 boards and diodes work, the connector, cable length and a parts list are in [docs/hardware.en.md](docs/hardware.en.md).

## Getting started

1. Build the hardware according to [docs/hardware.en.md](docs/hardware.en.md).
2. Follow [docs/install.en.md](docs/install.en.md): put the files in ESPHome, create `vp-rego/secrets.yaml`, install over USB and add the device to Home Assistant.
3. Read first, then write carefully, as in [Start by only reading](#start-by-only-reading).

## Files

| File / folder | Content |
| --- | --- |
| `vp-rego.yaml` | The ESPHome configuration |
| `vp-rego/security.yaml` | API, OTA, Wi-Fi and login (reads `vp-rego/secrets.yaml`) |
| `vp-rego/secrets.yaml.example` | Template for your own passwords and keys |
| `rego6xx/` | The ESPHome component and the protocol library |
| `docs/` | Hardware, installation, register reference and wiring diagram |

## Thanks to

- **[BlueAndi/IVTRego6xxControl](https://github.com/BlueAndi/IVTRego6xxControl)** (Andreas Merkle, MIT licence): the ESPHome component and the protocol library in `rego6xx/` are based on that project.
- **[manicken/rego600_reverseEngineer](https://github.com/manicken/rego600_reverseEngineer)**: menu dump and register addresses.
- **The openHAB forum thread on the Rego 6xx binding**: the running-hours registers.
- **[rago600](https://rago600.sourceforge.io/)**: the pinout of the service port.

IVT and Rego are trademarks of their respective owners and are mentioned only to describe compatibility.

## Licence

MIT, see [LICENSE](LICENSE). The code in `rego6xx/` has its own MIT licence from Andreas Merkle in [rego6xx/LICENSE](rego6xx/LICENSE), which must be kept with it.
