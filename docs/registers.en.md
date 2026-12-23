# Rego 600/637 – register reference

Confirmed on a Rego 637 with firmware 3.04 (IVT Greenline HT Plus). Rows without ✓ come from other sources and have not been checked. Other firmware versions may use other addresses, especially for menus and panel control.

Every value is read with 3×7-bit encoding and, unless noted, is the value × 10 (for example 215 = 21.5 °C).

## Sensors, status and display

| Command | Register | Name | Type | ✓ |
| --- | --- | --- | --- | --- |
| 0x02 | 0x0209 | GT1 radiator return | Temp | ✓ |
| 0x02 | 0x020A | GT2 outdoor | Temp | ✓ |
| 0x02 | 0x020B | GT3 hot water | Temp | ✓ |
| 0x02 | 0x020C | GT4 flow after the shunt. Only with a shunt group (for example underfloor heating or an external heat source); without a sensor it shows an unreasonable fixed value. Not tested | Temp |  |
| 0x02 | 0x020D | GT5 room | Temp | ✓ |
| 0x02 | 0x020E | GT6 hot gas | Temp | ✓ |
| 0x02 | 0x020F | GT8 heat carrier out | Temp | ✓ |
| 0x02 | 0x0210 | GT9 heat carrier return | Temp | ✓ |
| 0x02 | 0x0211 | GT10 brine in | Temp | ✓ |
| 0x02 | 0x0212 | GT11 brine out | Temp | ✓ |
| 0x02 | 0x0213 | External hot water sensor. On pumps with a separate hot water tank instead of a built-in one; without a sensor it shows an unreasonable fixed value. Not tested | Temp |  |
| 0x02 | 0x0214 | The hot water temperature the control logic uses: GT3, or according to firmware 3.06 the external sensor if there is one | Temp | ✓ |
| 0x02 | 0x01FD | Brine pump | Status | ✓ |
| 0x02 | 0x01FE | Compressor | Status | ✓ |
| 0x02 | 0x01FF | Add-heat step 1 | Status | ✓ |
| 0x02 | 0x0200 | Add-heat step 2 | Status | ✓ |
| 0x02 | 0x0203 | Radiator pump, output P1 (extra external pump). Switched on in heating even with no pump connected; hidden in VP-Rego by default | Status | ✓ |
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
| 0x0024 | Summer disconnect (menu 1.14) | Temp | 10–30 | ✓ |
| 0x0028 | Minimum heating time (menu 1.18) when hot water is needed too. Factory value 20 min | s | 5–60 min |  |
| 0x0029 | Extra hot water, setting from the panel (menu 2), minutes. Does not start on its own: the panel also sets timer 0x000F | Number | 0–48 h in the menu | ✓ |
| 0x002A | Hot water peak, interval (menu 2.2), 0 = off | min, unsigned | 0–30 days | ✓ |
| 0x002B | Hot water stop temperature, °C × 10 | Temp | 35–54 | ✓ |
| 0x002C | Hot water difference | Temp | 2–15 | ✓ |
| 0x002D | Hot water start temperature | Temp | 25–48 |  |
| 0x002E | Hot water peak stop (menu 2.6). Factory value 65 | Temp | 50–70 |  |
| 0x002F | Hot water peak maximum time (menu 2.7). Factory value 180 min | s | 60–300 min |  |
| 0x0030 | Maximum hot water time (menu 2.8) when heating is needed too. Factory value 30 min | s | 5–120 min | ✓ |
| 0x0032 | Heat pump +/− | Temp | −20–20 |  |
| 0x003A | Add-heat only (menu 5.4) | Number | 0/1 |  |
| 0x003B | Electric heater allowed = menu 5.5 "Val av funktion tillskott" (0 = additional heat no, 1 = yes, matches the pump menu). According to 3.06, 0 only stops add-heat that would help the heat pump, see [How the pump calculates](#how-the-pump-calculates) | Number | 1 = allowed, 0 = off | ✓ |
| 0x003C | External control mode, menu 5.7: what stops when the EXT input is short-circuited. 0 = no effect (factory setting), 1 = heat pump, add-heat and hot water stop, 2 = add-heat and hot water stop, 3 = add-heat stops (load monitor), 4 = hot water stops. Modes from the Greenline HT Plus installation manual; they match the pump's menu 5.7. That the register follows the menu is not checked | Number | 0–4 |  |
| 0x0041 | Firmware version, 3040 = 3.04 | Number |  | ✓ |
| 0x0042 | Ramp time open, add-heat 0→100 % (menu 8.3.4), seconds | Number |  | ✓ |
| 0x0043 | Ramp time close, add-heat 100→0 % (menu 8.3.5), seconds | Number |  | ✓ |
| 0x0046 | Total time the controller has been running (menu 7.6). Counts up 1 per hour, tenths in 0x0047 | Hours, unsigned | 0–65535 | ✓ |
| 0x0048 | Running hours heat pump, heating | Hours, unsigned | 0–65535 | ✓ |
| 0x0049 | Running hours heat pump, heating: tenths for 0x0048. Counts up every 6 minutes in heating; at 9 → 0, 0x0048 increases by 1 h | 0.1 h | 0–9 | ✓ |
| 0x004A | Running hours heat pump, hot water | Hours, unsigned | 0–65535 | ✓ |
| 0x004B | Running hours heat pump, hot water: tenths for 0x004A (according to 3.06, same pattern as 0x0049) | 0.1 h | 0–9 |  |
| 0x004C | Running hours add-heat, heating | Hours, unsigned | 0–65535 | ✓ |
| 0x004D | Running hours add-heat, heating: tenths for 0x004C (according to 3.06, same pattern as 0x0049) | 0.1 h | 0–9 |  |
| 0x004E | Running hours add-heat, hot water | Hours, unsigned | 0–65535 | ✓ |
| 0x004F | Running hours add-heat, hot water: tenths for 0x004E (according to 3.06, same pattern as 0x0049) | 0.1 h | 0–9 |  |
| 0x0052 | Add-heat timer, setting in seconds (menu 8.1) | Number |  | ✓ |
| 0x0053 | Add-heat block temperature (menu 8.2): add-heat may only heat the house when it is colder outside than this. 20.1 = no block (factory value in 3.06) | Temp | −10–20.1 | ✓ |
| 0x0058 | Add-heat off at GT9 (menu 8.4). Factory value 55 | Temp | 30–60 |  |
| 0x0059 | Block heat pump at outdoor temperature (menu 9.1): the compressor is blocked when it is colder outside than this. −20.1 = no block (factory value) | Temp | −20.1–10 |  |
| 0x005A | Heat carrier in, high return GT9, alarm limit (menu 9.2). Factory value 57 | Temp | 30–60 |  |
| 0x005B | Heat carrier out max GT8, alarm limit (menu 9.3). Factory value 70 | Temp | 40–75 |  |
| 0x005C | Brine in min GT10, alarm limit (menu 9.4). Factory value −10 | Temp | −10–35 |  |
| 0x005D | Brine out min GT11, alarm limit (menu 9.5). Factory value −10 | Temp | −10–35 |  |
| 0x005E | Compressor max GT6, alarm limit (menu 9.6). Factory value 125 | Temp | 100–140 |  |
| 0x005F | Low-pressure delay (menu 9.7): the low-pressure switch is ignored for this long after a start. Factory value 150 | s | 0–300 |  |
| 0x0060 | Alarm timer (menu 9.8): how long an alarm must have stopped the compressor before add-heat takes over. Factory value 3600 s | s | 5–120 min | ✓ |
| 0x0061 | Restart time (menu 9.9, for heating): how long the compressor is locked after a stop or power-on. Factory value 900 s. The compressor's protection against frequent starts, do not change | s | 0–30 min | ✓ |
| 0x0062 | Restart time for hot water (menu 9.10), like 0x0061. Factory value 300 s, read on the pump. The meaning is from 3.06 | s | 0–30 min |  |
| 0x006A | Operating mode: what the pump is doing and why, the same as the text under Info on the start screen. The codes are listed under [Operating mode](#operating-mode) | Code | 0–25 | ✓ |
| 0x006B | Connected electric heater power (menu 5.2) | Number | 0–3 |  |
| 0x006C | Electric power in use, % (menu 8.5). Requested level that ramps per 0x0042; with connected power 2/3, step 1 switches on at 50 %. Rests at 0.1 % while the compressor is off, so count it as ramping only from 1 % | Number |  | ✓ |
| 0x006D | Flow setpoint | Temp |  | ✓ |
| 0x006E | GT1 setpoint | Temp |  | ✓ |
| 0x006F | GT1 on | Temp |  | ✓ |
| 0x0070 | GT1 off | Temp |  | ✓ |
| 0x0073 | GT3 on | Temp |  | ✓ |
| 0x0074 | GT3 off | Temp |  | ✓ |
| 0x0075 | Fast restart (menu 5.6): a flag that shortens the restart lock in 3.06, but only while the pump has a demand. On 3.04 the write was acknowledged with no visible effect. VP-Rego does not use it | Number | 0/1 |  |
| 0x0077 | Remote control heating (menu 1.13). 20.1 = off (factory value) | Temp | 10–20.1 |  |
| 0x0083 | Max heat carrier delta GT8 − GT9, alarm limit (menu 9.12). Factory value 13 | Temp | 0–30 |  |

## Timer registers

| Register (0x04) | Name | Unit | ✓ |
| --- | --- | --- | --- |
| 0x0000 | Add-heat timer, time left before add-heat may start (menu 6.2) | s, counts down from the setting 0x0052 | ✓ |
| 0x0001 | Alarm timer, time left before add-heat takes over when an alarm has stopped the compressor (menu 6.3). Held at 0x0060 while there is no such alarm | s | ✓ |
| 0x0002 | Restart timer, time left before the compressor may start. Only filled in while the pump has a demand, otherwise 0 even though the lock is running. Writes are acknowledged but ignored; service menu 5.6 shortens the lock to 20 s | s | ✓ |
| 0x000A | Time since compressor stop: held at 3600 while the compressor runs (and set to 3600 at power-on), then counts down 1 per second after a stop. Lock left = 0x0061 − (3600 − 0x000A). Writable with cmd 0x05 (volatile, sticks and keeps counting); moving it forward shortens the lock, verified on 3.04 | s | ✓ |
| 0x000E | Hot water peak, time left until the next one (menu 6.1). Same as 0x06:0x0000. VP-Rego sets it with 0x07:0x0000 when the peak is done in a time window (the write has not been tested on 3.04 yet) | min, unsigned, counts down 1 per minute | ✓ |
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

## Operating mode

The codes in register 0x006A, from firmware 3.06. On 3.04 the register has been read while heating and showed the right code (3); the other codes have not been checked there. The pump's start screen shows the same mode in words under Info.

| Code | Mode |
| --- | --- |
| 0 / 18 | Idle, no demand |
| 1 / 2 | Heating demand / hot water demand, waiting for restart |
| 3 / 4 / 7 | Heating: heat pump / heat pump + add-heat / add-heat only |
| 5 / 6 / 8 | Hot water: heat pump / heat pump + add-heat / add-heat only |
| 9 / 10 / 11 | Hot water peak: heat pump / heat pump + add-heat / add-heat only |
| 12 / 13 / 14 | Extra hot water: heat pump / heat pump + add-heat / add-heat only |
| 15 / 16 | Holiday: heat pump / add-heat |
| 17 / 21 | Summer, no demand |
| 19 / 20 / 22 | Like 3 / 4 / 7, when heating is controlled by GT9 |
| 24 / 25 | Remote controlled heating: heat pump / add-heat |

## How the pump calculates

Read out of firmware 3.06. The setpoint formula has been checked against three sets of readings on 3.04 (at most 0.1 °C off). The rest has not been tried on 3.04, but the settings and timers it uses are in the same registers there. The alarm limits 0x005A–0x005E and 0x0083 have also been read on 3.04 and had the factory values.

- **The radiator return setpoint (0x006E)** = the curve at the current outdoor temperature + the effect of the room sensor, never below 10 °C. The start and stop limits lie half the switching difference below and above it.
- **The curve** = 20 + 0.16 × heat curve × (20 − outdoor) + fine adjustment + curve adjustment. The curve adjustments sit at every 5 degrees, with a straight line in between. The pump calculates with integers, so a few tenths may differ.
- **Effect of the room sensor** = influence × (room setpoint − indoor). Not used in holiday mode or while a time program (menu 4.1) shifts the curve. If it stays below 0, the curve is too high at that outdoor temperature.
- **Restart:** after a stop the compressor waits 0x0061 (15 min) for heating and 0x0062 (5 min) for hot water. If both are needed, the shorter time counts.
- **Heating and hot water at the same time** take turns: hot water for at most 0x0030 (30 min), then heating for at least 0x0028 (20 min).
- **Add-heat:** the add-heat timer starts over while the compressor is stopped, and each time the return rises while it is above the start limit. Once it has reached 0, add-heat ramps up while the return is more than a quarter of the switching difference below the setpoint, and down when it is more than an eighth above.
- **Add-heat no (menu 5.5)** only stops what would help the heat pump. The heater is still used for extra hot water and the hot water peak, and as a backup when an alarm has stopped the compressor for 0x0060 (60 min).
- **The add-heat block temperature (menu 8.2)** also applies to that backup: if it is warmer outside than the limit, add-heat does not heat the house. Extra hot water and the hot water peak are not affected.
- **Holiday mode** keeps about 15 °C indoors using the room sensor and does not use the curve.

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
| 0x00 (read only) | 0x001D | EXT input: 1 when the pump's EXT terminals are short-circuited. The pump rewrites it from the physical input on every input scan, so a write via 0x01:0x201D is acknowledged but overwritten at once (verified on 3.04) | 0/1 | ✓ |

- KUND2, Service and Factory only stick if DisplayTimeout is set to 0x0708 first; otherwise the level drops back to KUND1 after about 1 s.
- The factory level is only accepted while the display shows the version screen.
- A key cannot be held down through the serial port; repeated writes become short presses.
- Writes to the clock registers (front panel 0x0001–0x0007) are acknowledged but immediately overwritten from the clock chip.
- The clock is set in menu 10 (needs KUND2): select, change, then the fields year, month, day, hour, minute and second with the knob and ->, and finally Save. The clock stands still while editing and runs from the saved time when Save is pressed.
- The pump does not answer for about 9 s around every full hour on its own clock.
- The LEDs from the left on the panel: alarm (0x0016), hot water (0x0015), add-heat (0x0014), heat (0x0013), ON/OFF (0x0012).

Sources for the addresses: [rego600\_reverseEngineer](https://github.com/manicken/rego600_reverseEngineer), checked against a real pump. The running hours 0x0048–0x004E come from the openHAB thread on Rego 6xx.
