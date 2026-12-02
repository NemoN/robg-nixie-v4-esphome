# Wiring the V4 socket adapter

The main circuit in the diagram and the pin table cover the direct-wired V4 with backlighting only. The inset shows the extra branch for a board with separator lamps. The original MSP430 is removed, and a DIP-20 plug takes its place. The CD4017, tube drivers and high-voltage converter stay on the clock board. [Retrofit schematic](retrofit.svg)

Open the editable sketch in Fritzing 1.0.8 or later and choose the **Schematic** tab. Both Schematic and Breadboard show the tested adapter and its low-voltage power wiring, with GPIO23 and socket pin 12 open. The sketch includes simplified ESP32, V4 socket and buck converter symbols. For the optional separator circuit, see the inset in the SVG. [Download the Fritzing sketch](robg-v4-retrofit.fzz)

**High voltage.** The original converter produces approximately 180 V and remains powered when Home Assistant turns off the display. Disconnect the 12 V adapter before opening the case. Before touching the circuitry, soldering or moving the DIP adapter, verify with a suitably rated meter that the high-voltage capacitor has discharged. High-voltage measurements require appropriate equipment and experience.

## Parts

- RobG MSP430 Nixie Clock kit, board revision V4, with its 12 V supply.
- ESP32-DevKitC V4 with a classic WROOM-32 or WROOM-32E module and 4 MB flash.
- DIP-20 male plug for the MSP430 socket, insulated hookup wire and mounting hardware.
- Buck converter rated for the 12 V input and the ESP32’s Wi-Fi current peaks, adjusted to 5.0 V.
- Five 1 kΩ resistors, two 4.7 kΩ resistors, seven 47 kΩ resistors and one 10 kΩ resistor.

## Socket and signal wiring

Use the notch and pin-1 mark on the actual socket. DIP numbering runs counterclockwise viewed from the top. The solder side is a mirror image. Each row names the **socket pin** and the net it connects to on the clock board.

| ESP32 | DIP-20 pin | V4 signal | Series resistor | Bias at the DIP side of that resistor |
| --- | ---: | --- | ---: | --- |
| GPIO16 | 8 | A1B, tube anode select | 1 kΩ | 47 kΩ to GND |
| GPIO17 | 9 | A2B, tube anode select | 1 kΩ | 47 kΩ to GND |
| GPIO18 | 10 | A3B, tube anode select | 1 kΩ | 47 kΩ to GND |
| GPIO19 | 11 | A4B, tube anode select | 1 kΩ | 47 kΩ to GND |
| GPIO21 | 5 | RES, CD4017 reset | 4.7 kΩ | 47 kΩ to GND |
| GPIO22 | 6 | CLK, CD4017 clock | 4.7 kΩ | 47 kΩ to GND |
| GPIO25 | 13 | LED_PWM, active-low backlight | 1 kΩ | 47 kΩ to ESP32 3V3 |
| — | 7 | ENA, CD4017 clock inhibit | — | 10 kΩ to GND |
| GND | 20 | Signal ground | Wire | Common ground |

Leave DIP pins 1–4, 12 and 14–19 open on the adapter. This includes pin 1, the original MSP430 supply. GPIO26, GPIO32 and GPIO33 are unused. The original push buttons have no connection to this build. The supplied firmware sets `use_buffer: false` and `reverse_tubes: true`.

The board marked **v4** used here has one backlight LED per tube. No separate colon lamp is visible between the two middle tubes. RobG lists the hour/minute separator among the additions to a later kit. The V5 reference schematic labels socket pin 12 `COL`. Leave GPIO23 unwired on this V4 adapter. The default firmware leaves the pin unconfigured. The backlight uses GPIO25 independently. [Original kit description](https://www.tindie.com/products/robg/msp430-nixie-clock-kit/)

## Blue backlight on the tested V4

GPIO25 connects through **1 kΩ** to MSP430 socket pin **13**. The **47 kΩ** pull-up goes from that same socket pin to the DevKitC **3V3** pin. It holds the backlight off when the 3V3 rail is powered and GPIO25 is high impedance. The two resistors are on the adapter.

On the tested V4, socket pin 13 connects to the PNP driver’s base through the original on-board resistor, measured at **3.26 kΩ**. The transistor switches power to the blue LEDs when pin 13 is driven low. The retrofit was tested on the assembled clock using the Home Assistant backlight control and its brightness levels from **0** (off) to **9** (full brightness).

## Optional separator driver

| Hardware | GPIO23 on the adapter | ESPHome configuration |
| --- | --- | --- |
| Four tubes with backlighting only | Leave GPIO23 and DIP pin 12 open. | Leave the `separator:` line commented out. |
| Fitted separator lamps with a verified compatible driver | Connect GPIO23 through **1 kΩ** to the driver’s logic input. Add **47 kΩ** from the input side of that resistor to common GND. | Uncomment the `separator: !include …` line and rebuild. |

On the V5 reference schematic the driver input is **COL at MSP430 socket pin 12**. Verify that mapping, pin orientation, logic levels and the rest of the pinout on the actual revision before using this variant. Connect GPIO23 only to the low-voltage driver input. The existing board driver supplies the lamp current. The seven other GPIO connections, including the backlight on GPIO25, are the same on an otherwise compatible board. The separator-equipped configuration has been compiled and its GPIO switching tested in software. Physical verification is on the V4 backlight-only build.

## Power and first start

1. Identify J2’s positive and ground terminals by continuity to the center and sleeve of an unpowered barrel plug. Check polarity against your own supply. Wire the confirmed 12 V and GND terminals to the buck input. The original board keeps its existing power connection.
2. Set the buck output to **5.0 V** with the ESP32 disconnected. After removing power and checking discharge, connect OUT+ to the DevKitC **5V** pin and OUT− to **GND**. DIP pin 20, the buck return and ESP32 GND share a common ground. The ESP32 **3V3** pin supplies the LED pull-up only. Use one DevKitC supply at a time. Disconnect the buck output and socket adapter before USB programming. [Espressif DevKitC power supply options](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html#power-supply-options)
3. Confirm that the clock uses approximately **3.3 V logic** before attaching ESP32 GPIOs directly. The reference points are CD4017 pin 16 (supply) and pin 8 (GND). Attach insulated test leads with the V4 unplugged and discharged. A board with different logic levels needs a different interface. The signal map was cross-checked against the V5 circuit as a reference for the V4 retrofit. Verify pin orientation, signal continuity and the logic rail on your board. [TI CD4017B pinout](https://www.ti.com/product/CD4017B)
4. With power removed and the capacitor discharged, check for shorts, connect the adapter in the marked orientation and close the enclosure. At the next cold start, each tube should show all ten digits in sequence. After the test, check for valid time in Home Assistant and enable the display.
