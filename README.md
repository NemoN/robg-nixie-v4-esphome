# ESP32 retrofit for the RobG V4 Nixie clock

An ESP32 replaces the MSP430 in RobG’s four-tube clock. A DIP-20 adapter connects it to the original tube drivers. The clock board still supplies the high voltage. A buck converter powers the ESP32 from the clock’s 12 V input. [Original RobG kit](https://www.tindie.com/products/robg/msp430-nixie-clock-kit/)

[![Four Nixie tubes above the SR602 motion sensor and ESP32](hardware/robg-v4-clock.jpg)](hardware/robg-v4-clock.jpg)

[Wiring guide](hardware/README.md) · [Schematic](hardware/retrofit.svg) · [ESPHome configuration](esphome/nixie-clock.yaml)

## Installation

The configuration targets an ESP32-DevKitC V4 with an ESP32-WROOM-32 or WROOM-32E and 4 MB of flash. The adapter uses seven GPIO signals for the tubes and backlight. The SR602 motion sensor connects to GPIO4.

1. Install ESPHome 2026.11.0. Copy `esphome/secrets.example.yaml` to `esphome/secrets.yaml`. Fill in the API key from `openssl rand -base64 32` and the setup Wi-Fi password from `openssl rand -hex 12`.
2. Disconnect the DIP adapter and the external 5 V supply from the ESP32 before plugging in USB. From the repository root, run these commands with your serial port in place of `/dev/ttyUSB0`.

   ```sh
   esphome config esphome/nixie-clock.yaml
   esphome compile esphome/nixie-clock.yaml
   esphome upload esphome/nixie-clock.yaml --device /dev/ttyUSB0
   ```

3. Unplug USB. With the clock powered off and its high-voltage capacitor discharged, reconnect the adapter and 5 V supply. Close the enclosure and power up. Join **Nixie Clock Setup** with the setup password and enter your 2.4 GHz Wi-Fi credentials. The setup page is at `http://192.168.4.1`. [ESPHome captive portal](https://esphome.io/components/captive_portal/)
4. In Home Assistant, open **Settings → Devices & services**, add **Nixie Clock** and enter the API key. For manual setup, use `nixie-uhr.local` or the clock’s IP address. [Home Assistant ESPHome integration](https://www.home-assistant.io/integrations/esphome/)

For later updates, run `esphome run esphome/nixie-clock.yaml --device nixie-uhr.local`. In ESPHome Device Builder, copy `nixie-clock.yaml` and `components/robg_nixie/` into the configuration directory, add the two entries to `secrets.yaml` and choose **Install → Wirelessly**. [ESPHome OTA updates](https://esphome.io/components/ota/esphome/)

## Clock settings

At power-on the tubes cycle from `0000` to `9999`, holding each digit for half a second. A software restart skips this test. The clock gets its time from SNTP or Home Assistant. For a time zone other than Europe/Berlin, change both time zone entries in the YAML.

| Home Assistant control | Setting |
| --- | --- |
| Display on motion | On by default. **Motion timeout** sets how long the display stays on after motion stops (1 to 1800 seconds, default 60). |
| Display | Turn off **Display on motion** to switch the tubes manually or on a schedule. |
| 24-hour clock | Switch between 12-hour and 24-hour time. |
| Backlight | Set the LEDs under the tubes from 0 to 9. |
| Cathode protection | **Slot machine** cycles digits for five seconds every quarter hour. **Interval** shows the time for two seconds out of ten. **Off** shows it continuously while the display is on. |

The V4 shown here leaves GPIO23 unused. For a board with separator lamps and an active-high, 3.3 V-compatible `COL` driver, uncomment this line under `robg_nixie` in `esphome/nixie-clock.yaml` and rebuild. [Separator wiring](hardware/README.md#optional-separator-driver)

```yaml
  separator: !include components/robg_nixie/separator.yaml
```

## Countdowns

For a timer, set **Countdown minutes** and **Countdown seconds**, then press **Start countdown**. The range is one second to 99 minutes and 59 seconds. This Home Assistant action starts the display at `0530` (5 minutes, 30 seconds).

```yaml
action: esphome.nixie_uhr_start_countdown
data:
  seconds: 330
```

For a number countdown, set **Starting number** (0 to 9999, default 9999) and press **Start number countdown**. The number drops by one each second, including `0100 → 0099 → 0098`.

```yaml
action: esphome.nixie_uhr_start_number_countdown
data:
  start_value: 9999
```

Either mode lights the tubes even when the time display is off or the clock is waiting for its first sync. Once started, the ESP32 keeps counting if Wi-Fi drops. **Countdown remaining** reports the seconds left. Starting a new countdown replaces the running one.

At zero, the tubes hold `0000` for three seconds, then return to the current display setting. **Cancel countdown** ends the countdown immediately. A restart clears it.

## Tests

Run `sh tests/run.sh` with C99 and C++17 compilers to test both countdowns, display timing and GPIO output with and without separator lamps.
