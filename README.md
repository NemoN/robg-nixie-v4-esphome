# ESP32 Retrofit for the RobG V4 Nixie Clock

This project started with the V4 board from [RobG’s MSP430 Nixie Clock kit on Tindie](https://www.tindie.com/products/robg/msp430-nixie-clock-kit/). An ESP32 connects through the original MSP430 socket and drives the existing four-tube display. ESPHome adds network time and Home Assistant controls.

The adapter uses a DIP-20 plug, seven GPIO signals and a 5 V buck converter powered from the clock’s original 12 V input. The V4 board still drives the tubes and generates their high voltage.

[![Retrofit schematic showing the ESP32, adapter resistors, MSP430 socket and power connections](hardware/retrofit.svg)](hardware/retrofit.svg)

**[Hardware and wiring guide](hardware/README.md)** · **[Editable Fritzing sketch](hardware/robg-v4-retrofit.fzz)** · **[ESPHome configuration](esphome/nixie-uhr.yaml)** · **[Home Assistant dashboard](home-assistant/dashboard.py)**

## Choose the display hardware

The default configuration is for the V4 in the schematic above, with four tubes and a backlight. GPIO23 is left unconfigured, and ESPHome exposes no separator control. The display, backlight and cathode cycling work independently of a separator lamp.

For a board with fitted colon lamps and a verified active-high, 3.3 V-compatible `COL` driver, enable the following line under `robg_nixie` in `esphome/nixie-uhr.yaml` and rebuild. The same firmware source then drives GPIO23 and publishes the original separator select for Home Assistant. The hardware guide shows the extra connection. [Wiring both variants](hardware/README.md#optional-separator-driver)

```yaml
  separator: !include components/robg_nixie/separator.yaml
```

## Build and install

1. Use a classic ESP32-DevKitC V4 with an ESP32-WROOM-32 or WROOM-32E and 4 MB flash. The checked-in configuration matches the direct-wired adapter shown above. Read the wiring guide before connecting the clock.
2. Install ESPHome 2026.11.0, the version used to build this project. From the repository root, copy `esphome/secrets.example.yaml` to `esphome/secrets.yaml`. Replace both placeholders. Use `openssl rand -base64 32` for the API encryption key and `openssl rand -hex 12` for the setup access point password.
3. Disconnect both the DIP adapter and the external 5 V supply from the ESP32. Connect the DevKitC to USB. Validate the configuration, compile the firmware and upload it to the serial port for your board. Replace `/dev/ttyUSB0` below with your port.

   ```sh
   esphome config esphome/nixie-uhr.yaml
   esphome compile esphome/nixie-uhr.yaml
   esphome upload esphome/nixie-uhr.yaml --device /dev/ttyUSB0
   ```

4. Unplug USB. With the clock powered down and discharged, reconnect the adapter and buck supply. Close the enclosure and power up the clock. Join **Nixie-Uhr Setup** with the setup password you generated. The captive portal lets you enter the credentials for your 2.4 GHz network. If the portal does not open automatically, visit `http://192.168.4.1` while connected to the setup network. [ESPHome captive portal](https://esphome.io/components/captive_portal/)
5. In Home Assistant, add the discovered **Nixie-Uhr** under **Settings → Devices & services** and enter your API encryption key. For manual setup, use the ESPHome integration and host `nixie-uhr.local` or the address assigned by your router. [Home Assistant ESPHome integration](https://www.home-assistant.io/integrations/esphome/)

For subsequent wireless updates, run `esphome run esphome/nixie-uhr.yaml --device nixie-uhr.local`. To use ESPHome Device Builder, copy `nixie-uhr.yaml` and the whole `components/robg_nixie/` directory into its configuration directory, merge the two secret entries into its `secrets.yaml`, then choose **Install → Wirelessly**. [ESPHome OTA updates](https://esphome.io/components/ota/esphome/)

## Using the clock

On a power-on reset, the four tubes step from `0000` through `9999`, holding each digit for about half a second. A software restart skips the test. On first installation the display is off after the test. Once the time is valid, turn on **Anzeige** (Display) in Home Assistant to show the time. The display switch retains its state and can be used in your own schedules.

| Control | Behaviour |
| --- | --- |
| Time and format | SNTP or Home Assistant supplies the time. The default zone is Europe/Berlin. Set both timezone entries in the YAML for another location. Choose 12- or 24-hour display. |
| Backlight | Adjust the LEDs under the tubes from 0 to 9. |
| Cathode protection | **Slot Machine** runs a five-second digit cycle on all four tubes every quarter hour while the display is enabled. **Interval** shows the time for two seconds out of ten. **Off** shows the time continuously while the display is on. |
| Separator | Available with the separator driver enabled. Choose off, PM, a one-second blink cycle, or a double blink for PM in 12-hour mode. |

### English and German dashboard

The optional dashboard uses built-in Home Assistant cards. With Python 3.10 or later and PyYAML installed, run this from the repository root and paste its output into the raw configuration editor of a **new, empty dashboard**.

```sh
python3 home-assistant/dashboard.py
```

Choose **DE** or **EN** under **Sprache / Language**. Labels and option text change immediately for everyone using that dashboard. The ESP32 remembers the selection. The dashboard shows the separator controls only when the device reports a separator mode. The underlying ESPHome entities keep their original German names for existing automations. If your instance assigned different entity IDs, update `ENTITIES` in the generator before running it.

## Verification

The firmware has been installed and updated over Wi-Fi on a V4 retrofit. Wi-Fi, clock synchronization, Home Assistant control states and the language selector were checked on the device. The cold-start digit sequence and its timing were also checked in emulation. Run `sh tests/run.sh` with a C99 compiler and a C++17 compiler to test display timing and GPIO writes for both hardware variants.
