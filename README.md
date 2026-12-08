# ESP32 Retrofit for the RobG V4 Nixie Clock

This project started with the V4 board from [RobG’s MSP430 Nixie Clock kit on Tindie](https://www.tindie.com/products/robg/msp430-nixie-clock-kit/). An ESP32 connects through the original MSP430 socket and drives the existing four-tube display. ESPHome adds network time and Home Assistant controls.

The adapter uses a DIP-20 plug, seven GPIO signals and a 5 V buck converter powered from the clock’s original 12 V input. The V4 board still drives the tubes and generates their high voltage.

[![Assembled RobG V4 clock with four illuminated Nixie tubes, the motion sensor and the ESP32 below them](hardware/robg-v4-clock.jpg)](hardware/robg-v4-clock.jpg)

**[Hardware and wiring guide](hardware/README.md)** · **[Retrofit schematic](hardware/retrofit.svg)** · **[ESPHome configuration](esphome/nixie-clock.yaml)**

## Choose the display hardware

The default configuration is for the clock in the photo, with four tubes, a backlight and an SR602 motion sensor on GPIO4. GPIO23 is left unconfigured, and ESPHome exposes no separator control. The display, backlight and cathode cycling work independently of a separator lamp.

For a board with fitted colon lamps and a verified active-high, 3.3 V-compatible `COL` driver, enable the following line under `robg_nixie` in `esphome/nixie-clock.yaml` and rebuild. The same firmware source then drives GPIO23 and publishes the original separator select for Home Assistant. The hardware guide shows the extra connection. [Wiring both variants](hardware/README.md#optional-separator-driver)

```yaml
  separator: !include components/robg_nixie/separator.yaml
```

## Build and install

1. Use a classic ESP32-DevKitC V4 with an ESP32-WROOM-32 or WROOM-32E and 4 MB flash. The checked-in configuration matches the direct-wired adapter shown above. Read the wiring guide before connecting the clock.
2. Install ESPHome 2026.11.0, the version used to build this project. From the repository root, copy `esphome/secrets.example.yaml` to `esphome/secrets.yaml`. Replace both placeholders. Use `openssl rand -base64 32` for the API encryption key and `openssl rand -hex 12` for the setup access point password.
3. Disconnect both the DIP adapter and the external 5 V supply from the ESP32. Connect the DevKitC to USB. Validate the configuration, compile the firmware and upload it to the serial port for your board. Replace `/dev/ttyUSB0` below with your port.

   ```sh
   esphome config esphome/nixie-clock.yaml
   esphome compile esphome/nixie-clock.yaml
   esphome upload esphome/nixie-clock.yaml --device /dev/ttyUSB0
   ```

4. Unplug USB. With the clock powered down and discharged, reconnect the adapter and buck supply. Close the enclosure and power up the clock. Join **Nixie Clock Setup** with the setup password you generated. The captive portal lets you enter the credentials for your 2.4 GHz network. If the portal does not open automatically, visit `http://192.168.4.1` while connected to the setup network. [ESPHome captive portal](https://esphome.io/components/captive_portal/)
5. In Home Assistant, add the discovered **Nixie Clock** under **Settings → Devices & services** and enter your API encryption key. For manual setup, use the ESPHome integration and host `nixie-uhr.local` or the address assigned by your router. [Home Assistant ESPHome integration](https://www.home-assistant.io/integrations/esphome/)

For subsequent wireless updates, run `esphome run esphome/nixie-clock.yaml --device nixie-uhr.local`. To use ESPHome Device Builder, copy `nixie-clock.yaml` and the whole `components/robg_nixie/` directory into its configuration directory, merge the two secret entries into its `secrets.yaml`, then choose **Install → Wirelessly**. [ESPHome OTA updates](https://esphome.io/components/ota/esphome/)

### Updating a clock with the German firmware

The clock keeps its original address, `nixie-uhr.local`, for Home Assistant and OTA updates. Its display name is **Nixie Clock**.

Update existing automations to use the English entity IDs and select options shown by Home Assistant. The countdown examples below include the new action and field names.

## Using the clock

On a power-on reset, the four tubes step from `0000` through `9999`, holding each digit for about half a second. A software restart skips the test. Once the clock has synchronized, motion turns on the time display. For manual control or a Home Assistant schedule, turn off **Display on motion** and use **Display**. Use this setting for builds without a motion sensor as well.

| Control | Behaviour |
| --- | --- |
| Time and format | SNTP or Home Assistant supplies the time. The default zone is Europe/Berlin. Set both timezone entries in the YAML for another location. Choose 12- or 24-hour display. |
| Display on motion | Enabled by default. **Motion timeout** sets how long the time stays visible after motion ends, from 1 to 1800 seconds. The default is 60 seconds. |
| Backlight | Adjust the LEDs under the tubes from 0 to 9. |
| Cathode protection | **Slot Machine** runs a five-second digit cycle on all four tubes every quarter hour while the display is enabled. **Interval** shows the time for two seconds out of ten. **Off** shows the time continuously while the display is on. |
| Separator | Available with the separator driver enabled. Choose off, PM, a one-second blink cycle, or a double blink for PM in 12-hour mode. |

### Countdown

On the **Nixie Clock** device in Home Assistant, set **Countdown minutes** and **Countdown seconds**, then press **Start countdown**. A five-minute, thirty-second countdown starts at `0530`. The range is one second to 99 minutes and 59 seconds. **Countdown remaining** reports the remaining seconds. Starting again replaces the running countdown. **Cancel countdown** restores the normal display immediately.

The timer runs on the ESP32 and keeps counting if the network disconnects. It lights the tubes even when the clock display is off or its time has not synchronized. At expiry the tubes show `0000` for three seconds, then return to the current display setting. Restarting the device clears the countdown.

This Home Assistant action starts a five-minute, thirty-second countdown.

```yaml
action: esphome.nixie_uhr_start_countdown
data:
  seconds: 330
```

For a **number countdown**, set **Starting number** (0 to 9999, default 9999) and press **Start number countdown**. The four digits decrease by one each second, including transitions such as `0100 → 0099 → 0098`. Starting either mode replaces the active countdown. Both use the same cancel button and remaining-time sensor.

This Home Assistant action counts from `9999` to `0000`.

```yaml
action: esphome.nixie_uhr_start_number_countdown
data:
  start_value: 9999
```

## Verification

On the assembled clock, the number countdown was started over the ESPHome API and reported `9999 → 9998 → 9997`. Run `sh tests/run.sh` with a C99 compiler and a C++17 compiler to check both countdown formats, display timing and GPIO writes for both separator variants.
