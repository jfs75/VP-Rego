# Rego 600/637 – register reference

Confirmed on a Rego 637 with firmware 3.04 (IVT Greenline HT Plus). Rows without ✓ come from other sources and have not been checked. Other firmware versions may use other addresses, especially for menus and panel control.

Every value is read with 3×7-bit encoding and, unless noted, is the value × 10 (for example 215 = 21.5 °C).

## Sensors, status and display

| Command | Register | Name | Type | ✓ |
| --- | --- | --- | --- | --- |
| 0x02 | 0x0209 | GT1 radiator return | Temp | ✓ |
| 0x02 | 0x020A | GT2 outdoor | Temp | ✓ |
| 0x02 | 0x020B | GT3 hot water | Temp | ✓ |
| 0x02 | 0x020D | GT5 room | Temp | ✓ |
| 0x02 | 0x020E | GT6 hot gas | Temp | ✓ |
| 0x02 | 0x020F | GT8 heat carrier out | Temp | ✓ |
| 0x02 | 0x0210 | GT9 heat carrier return | Temp | ✓ |
| 0x02 | 0x0211 | GT10 brine in | Temp | ✓ |
| 0x02 | 0x0212 | GT11 brine out | Temp | ✓ |
| 0x02 | 0x01FD | Brine pump | Status | ✓ |
| 0x02 | 0x01FE | Compressor | Status | ✓ |
| 0x02 | 0x01FF | Add-heat step 1 | Status | ✓ |
| 0x02 | 0x0200 | Add-heat step 2 | Status | ✓ |
| 0x02 | 0x0203 | Radiator pump | Status | ✓ |
| 0x02 | 0x0204 | Heat carrier pump | Status | ✓ |
| 0x02 | 0x0205 | Diverter valve hot water | Status | ✓ |
| 0x02 | 0x0206 | Alarm | Status | ✓ |
| 0x00 | 0x0012 | LED ON/OFF | Status | ✓ |
| 0x00 | 0x0013 | LED heat | Status | ✓ |
| 0x00 | 0x0014 | LED add-heat | Status | ✓ |
| 0x00 | 0x0015 | LED hot water | Status | ✓ |
| 0x00 | 0x0016 | LED alarm | Status | ✓ |
| 0x20 | 0x0000–0x0003 | Display rows 1–4 (20 characters, ISO 8859-1) | Text | ✓ |
| 0x40 / 0x42 | – | Latest / previous alarm | Text | ✓ |

## Settings and control data

✓ = verified in the pump

| Register (0x02/0x03) | Name | Type | Range | ✓ |
| --- | --- | --- | --- | --- |
| 0x0000 | Heat curve | Temp | 0–10 | ✓ |
| 0x0001 | Heat curve fine adjustment | Temp | −10–10 | ✓ |
| 0x0002 | Switching difference | Temp | 2–15 | ✓ |
| 0x0003 | Shunt curve | Temp | 0–10 |  |
| 0x0004 | Shunt curve fine adjustment | Temp | −10–10 |  |
| 0x0006 | Shunt curve max temperature | Temp | 30–70 |  |
| 0x0007 | Shunt curve neutral zone | Temp | 0–9 |  |
| 0x0008 | Curve adjustment −35 °C | Temp |  |  |
| 0x000A | Curve adjustment −30 °C | Temp |  |  |
| 0x000C | Curve adjustment −25 °C | Temp |  |  |
| 0x000E | Curve adjustment −20 °C | Temp |  |  |
| 0x0010 | Curve adjustment −15 °C | Temp |  | ✓ |
| 0x0012 | Curve adjustment −10 °C | Temp |  | ✓ |
| 0x0014 | Curve adjustment −5 °C | Temp |  | ✓ |
| 0x0016 | Curve adjustment 0 °C | Temp |  | ✓ |
| 0x0018 | Curve adjustment +5 °C | Temp |  |  |
| 0x001A | Curve adjustment +10 °C | Temp |  |  |
| 0x001C | Curve adjustment +15 °C | Temp |  |  |
| 0x001E | Curve adjustment +20 °C | Temp |  |  |
| 0x0021 | Room setpoint | Temp | 10–30 | ✓ |
| 0x0022 | Room sensor influence | Temp | 0–10 (integer) | ✓ |
| 0x0023 | Holiday mode, minutes left, counts down about 1 per minute; 1 day = 1440, 0 = off | Number | 0–65535 (unsigned) | ✓ |
| 0x0024 | Summer disconnect | Temp | 0–30 | ✓ |
| 0x0029 | Extra hot water, setting from the panel (menu 2), minutes. Does not start on its own: the panel also sets timer 0x000F | Number | 0–48 h in the menu | ✓ |
| 0x002B | Hot water stop temperature, °C × 10 | Temp | 35–54 | ✓ |
| 0x002C | Hot water difference | Temp | 2–15 | ✓ |
| 0x002D | Hot water start temperature | Temp | 25–48 |  |
| 0x002E | Hot water peak stop | Temp | 50–70 |  |
| 0x0032 | Heat pump +/− | Temp | −20–20 |  |
| 0x003B | Electric heater allowed | Number | 1 = allowed, 0 = off | ✓ |
| 0x003C | External control mode (0–4) | Number | 0–4 |  |
| 0x0042 | Ramp time open, add-heat 0→100 % (menu 8.3.4), seconds | Number |  | ✓ |
| 0x0043 | Ramp time close, add-heat 100→0 % (menu 8.3.5), seconds | Number |  | ✓ |
| 0x0048 | Running hours heat pump, heating | Hours, unsigned | 0–65535 | ✓ |
| 0x004A | Running hours heat pump, hot water | Hours, unsigned | 0–65535 | ✓ |
| 0x004C | Running hours add-heat, heating | Hours, unsigned | 0–65535 | ✓ |
| 0x004E | Running hours add-heat, hot water | Hours, unsigned | 0–65535 | ✓ |
| 0x0052 | Add-heat timer, setting in seconds (menu 8.1) | Number |  | ✓ |
| 0x0053 | Add-heat block temperature | Temp | −10–20 | ✓ |
| 0x0058 | Add-heat off at GT9 | Temp | 30–60 |  |
| 0x0059 | Block heat pump at outdoor temperature | Temp | −20–10 |  |
| 0x005A | Heat carrier in, high return GT9 | Temp | 30–60 |  |
| 0x005B | Heat carrier out max | Temp | 40–75 |  |
| 0x005C | Brine in min | Temp | −10–35 |  |
| 0x005D | Brine out min | Temp | −10–35 |  |
| 0x005E | Compressor max | Temp | 100–140 |  |
| 0x006B | Connected electric heater power | Number |  |  |
| 0x006C | Electric power in use, % (menu 8.5). Requested level that ramps per 0x0042; with connected power 2/3, step 1 switches on at 50 % | Number |  | ✓ |
| 0x006D | Flow setpoint | Temp |  | ✓ |
| 0x006E | GT1 setpoint | Temp |  | ✓ |
| 0x006F | GT1 on | Temp |  | ✓ |
| 0x0070 | GT1 off | Temp |  | ✓ |
| 0x0073 | GT3 on | Temp |  | ✓ |
| 0x0074 | GT3 off | Temp |  | ✓ |
| 0x0077 | Remote control heating | Temp | 10–20 |  |
| 0x0083 | Max heat carrier delta | Temp | 0–30 |  |

## Timer registers

| Register (0x04) | Name | Unit | ✓ |
| --- | --- | --- | --- |
| 0x0000 | Add-heat timer, time left before add-heat may start (menu 6.2) | s, counts down from the setting 0x0052 | ✓ |
| 0x0002 | Restart timer, time left before the compressor may start. Reloaded with 900 s when the compressor stops. Writes are acknowledged but ignored; service menu 5.6 shortens it to 20 s | s | ✓ |
| 0x000F | Extra hot water left, when started from the panel. Writing here starts extra hot water | min, counts down about 1 per minute | ✓ |

## Alarm codes (BA91)

| Code | Alarm |
| --- | --- |
| 1 | Sensor GT1 |
| 2 | Sensor GT2 |
| 3 | Sensor GT3 |
| 4 | Sensor GT4 |
| 5 | Sensor GT5 |
| 6 | Sensor GT6 |
| 7 | Sensor GT8 |
| 8 | Sensor GT9 |
| 9 | Sensor GT10 |
| 10 | Sensor GT11 |
| 11 | Compressor motor protection |
| 12 | Electric cassette |
| 13 | Pump motor protection (MB2) |
| 14 | Low pressure switch |
| 15 | High pressure switch |
| 16 | High return (GT9) |
| 17 | Heat carrier out max (GT8) |
| 18 | Brine in below limit (GT10) |
| 19 | Brine out below limit (GT11) |
| 20 | Compressor overheating (GT6) |
| 21 | Wrong phase sequence |
| 22 | Power failure |
| 23 | Temperature difference too large |

## Panel control and clock (Rego 637, firmware 3.04)

The front panel, the access level and the clock can be controlled through the serial port. The menu addresses apply to firmware 3.04; the protocol sheet for 3.06 gives other values.

| Command | Register | Content | Values | ✓ |
| --- | --- | --- | --- | --- |
| 0x01 | 0x0009 / 0x000A / 0x000B | Left / middle / right key | 1 = one press | ✓ |
| 0x01 | 0x0044 | Knob | 1 = clockwise, 0x1FFFFF = counter-clockwise | ✓ |
| 0x01 | 0x0038 | Access level | 1 KUND1, 2 KUND2, 4 Service, 8 Factory | ✓ |
| 0x07 (read 0x02: 0x0436) | 0x0028 | DisplayTimeout, counts down about 1 per second | 0x0708 (1800) ≈ 30 min | ✓ |
| 0x07 (read 0x02: 0x0447) | 0x0039 | Menu pointer | Start screen 0x1EFA, menu 1 0x1F1A, 2 0x237A, 3 0x259A, 10 Clock 0x369A | ✓ |
| 0x02 | 0x7B5E–0x7B64 | Pump clock: sec, min, hour, day, month, weekday, year | BCD, read only | ✓ |
| 0x07 (read 0x06) | 0x0001 | Extra hot water. Starts within about 10 s with step 2, diverter valve and compressor; the pump counts down and stops by itself | Minutes, 0 = off | ✓ |
| 0x01 (read 0x00) | 0x201D (read 0x001D) | External control | 1 = on, 0 = off | ✓ |

- KUND2, Service and Factory only stick if DisplayTimeout is set to 0x0708 first; otherwise the level drops back to KUND1 after about 1 s.
- The factory level is only accepted while the display shows the version screen.
- A key cannot be held down through the serial port; repeated writes become short presses.
- Writes to the clock registers (front panel 0x0001–0x0007) are acknowledged but immediately overwritten from the clock chip.
- The clock is set in menu 10 (needs KUND2): select, change, then the fields year, month, day, hour, minute and second with the knob and ->, and finally Save. The clock stands still while editing and runs from the saved time when Save is pressed.
- The pump does not answer for about 9 s around every full hour on its own clock.
- The LEDs from the left on the panel: alarm (0x0016), hot water (0x0015), add-heat (0x0014), heat (0x0013), ON/OFF (0x0012).

Sources for the addresses: [rego600\_reverseEngineer](https://github.com/manicken/rego600_reverseEngineer), checked against a real pump. The running hours 0x0048–0x004E come from the openHAB thread on Rego 6xx.
