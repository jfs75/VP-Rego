# Hardware

[Svensk version](hardware.sv.md)

Each item is marked **Verified** (built and running on a pump) or **Not tested** (should work according to datasheets and electronics, but nobody in this project has tried it). If you find something that works, or does not, please send a report.

The test installation: IVT Greenline HT Plus with a Rego 637, firmware 3.04.

## Wiring

![Wiring diagram](wiring.png)

([SVG](wiring.svg))

| Pump DB9 | Signal | To ESP32 |
| --- | --- | --- |
| Pin 2 | RxD (pump receives) | GPIO33 (TX), direct |
| Pin 3 | TxD (pump sends) | Schottky diode, cathode (band) towards the pump, then GPIO32 (RX) |
| – | – | 10 kΩ between GPIO32 and 3V3 |
| Pin 4 | +5 V from the pump | **Not connected** |
| Pin 5 | GND | GND |

**How it works:** The pump's TxD is a 5 V signal that idles low. The diode only lets the low level through, and the 10 kΩ resistor pulls GPIO32 up to 3.3 V when the pump releases the line, so the ESP never sees 5 V. The signal is inverted, which is why the YAML file has `inverted: true` on RX. The ESP's 3.3 V TX goes straight to the pump's RxD, and the pump reads it without problems. **Verified.**

## ESP32

| Board / module | Status |
| --- | --- |
| ESP32-WROOM-32U on a development board (chip revision v3.1, 4 MB flash) | **Verified** |
| Other boards with the original ESP32 chip (ESP32-D0WD), for example ESP32-WROOM-32, -32D, -32E, -32UE, ESP32 DevKitC, NodeMCU-32S | Not tested. Same chip and same pins, so it should work without changes. |
| ESP32-WROVER (with PSRAM) | Not tested. GPIO32/33 are free there too. |
| ESP32-S2, -S3, -C3, -C6 | Not tested. Needs `board:` and the pins changed in the YAML file, because GPIO32/33 do not exist or are used for other things. |
| ESP8266 | **Does not work.** The /rego web page is ESP32 only. |

Requirements and advice:

- At least 4 MB flash.
- **Antenna:** modules ending in **U** (for example WROOM-32U) have no built-in antenna and need an external antenna on the U.FL connector. Without it the Wi-Fi range is very short. Ordinary WROOM-32/32E have a PCB antenna. The boiler room is often far from the router, so think about range.
- **Other pins:** GPIO32 and GPIO33 were chosen because they are free on most boards. If you change pins, avoid the strapping pins (GPIO0, 2, 5, 12 and 15) and do not use GPIO34–39 for TX, because they are input only. Change `tx_pin` and `rx_pin` under `uart:`.

## Diode

The diode must be a **Schottky diode**. Its low forward voltage (about 0.3 V) keeps the ESP's low level safely below the logic-zero threshold.

| Diode | Type | Status |
| --- | --- | --- |
| SB150 (1 A, 50 V) | Schottky, through-hole | **Verified** |
| 1N5817, 1N5818, 1N5819 | Schottky, through-hole | Not tested, equivalent |
| SB140, SB160 | Schottky, through-hole | Not tested, equivalent |
| BAT85, BAT43, BAT46 | Small-signal Schottky, through-hole | Not tested, should work |
| BAT54 (SOT-23) | Schottky, surface mount | Not tested, should work |
| 1N4148 and other ordinary silicon diodes | Silicon | **Not recommended.** The forward voltage (about 0.6–0.7 V) puts the low level close to the ESP32's limit, so it may work sometimes and fail sometimes. |

The current through the diode is only about 0.3 mA, so its size does not matter. What matters is that it is a Schottky and that the band (cathode) faces the pump.

## Pull-up resistor

| Value | Status |
| --- | --- |
| 10 kΩ to 3V3 | **Verified** |
| 4.7 kΩ to 3V3 | Not tested, should work and give slightly sharper edges |

Connect the resistor to **3V3**, never to 5 V.

## Connector

The pump's service port is a 9-pin D-sub (DB9), the same port other Rego interfaces plug into. Only pins 2, 3, 4 and 5 are used, see the table above. Other Rego 600 projects use the same pinout.

- **Verified:** the test installation uses a DB9 plug in the pump's port with the pins above.
- If you build your own cable: check the gender of the port on your pump and buy a DB9 of the opposite gender with a hood. The pin numbers are moulded into the plastic next to the pins.

## Cable and length

| Length | Status |
| --- | --- |
| About 1.5 m ordinary 4-core cable | **Verified** |
| Up to about 3 m | Not tested. Should work at 19200 baud. |
| Longer than that | Not tested and not recommended. The signals are plain 3.3/5 V levels without differential transmission, so noise and capacitance grow with length. |

Put the ESP close to the pump and let Wi-Fi cover the distance instead. Twisted-pair or shielded cable is a good idea, with GND in the same cable.

## Power

- **Verified:** the ESP is powered from its own 5 V USB charger, rated at least 500 mA.
- The pump's +5 V (pin 4) is **not** used. Nobody knows how much current the pump can deliver there, and an ESP32 can draw more than 300 mA while transmitting. Not tested, and therefore not recommended.
- The ESP's GND and the pump's GND are joined through pin 5. This is needed for the signals to work.

## Parts list

| Qty | Part |
| --- | --- |
| 1 | ESP32 development board (see above), plus an external antenna for U modules |
| 1 | Schottky diode, for example SB150 or 1N5819 |
| 1 | Resistor 10 kΩ, 1/4 W |
| 1 | DB9 connector that fits the pump's port, with hood |
| 1 | 4-core cable, shorter than about 3 m |
| 1 | USB charger 5 V, at least 500 mA, and a USB cable |
| 1 | Enclosure, ideally a screw-terminal breakout board for the ESP32 so there is no soldering on the board |
