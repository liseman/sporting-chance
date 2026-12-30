# Put Sporting Chance on the wall

Use the standard **Elecrow CrowPanel DIS08070H, 7-inch 800 × 480 ESP32-S3 V3.x**. Look for the version on the back of the PCB. The Advance, ESP32-P4 and smaller boards use other hardware. Do not flash this image onto them.

## Mac • recommended

1. [Download the repository ZIP](https://github.com/liseman/sporting-chance/archive/refs/heads/main.zip) and double-click it in Finder. It includes the merged firmware, so no Arduino install or SD card is required.
2. Plug the panel's USB-C serial port into the Mac using a **data cable**. Disconnect other development boards. Close Arduino Serial Monitor. Use a powered USB hub if the backlight pulses or the board resets.
3. Open Terminal. Type `cd` followed by a space, drag the extracted folder into the window and press Return. With Python 3.10 or newer installed, run

   ```bash
   bash install-mac.sh
   ```

4. Choose the port that appeared when you connected the panel. The script checks the image checksum, installs esptool 5 in an isolated environment and reads the full flash into a dated backup under `~/Library/Application Support/SportingChance/`. Keep that backup private. It can contain Wi-Fi details.
5. When the chip is identified as ESP32-S3 and the backup is complete, type **FLASH** to overwrite the first 4 MiB. This replaces the demo and resets preferences. Wait for verification before unplugging. Press RESET once if the panel stays in download mode.

## Windows, Linux or manual Mac install

From the repository root, run these commands with Python 3.10+. Use `py` on Windows or `python3` on macOS and Linux. Replace PORT with the actual serial device such as COM5 or /dev/ttyUSB0. Choose a new backup filename each time.

```sh
python3 -m pip install 'esptool>=5,<6'
python3 -m serial.tools.list_ports
python3 -m esptool --chip esp32s3 --port PORT flash-id
python3 -m esptool --chip esp32s3 --port PORT read-flash 0 ALL original.bin
python3 -m esptool --chip esp32s3 --port PORT --after no-reset write-flash 0x0 firmware/SportingChance.bin
python3 -m esptool --chip esp32s3 --port PORT verify-flash 0x0 firmware/SportingChance.bin
```

If manually entering download mode, repeat the BOOT sequence between commands as needed. Only the merged file goes at 0x0.

## First start

- Join **Sporting Chance** on your phone using the eight digits shown on the display. Stay connected even if the phone reports no internet. Visit **http://192.168.4.1**.
- Enter the 2.4 GHz network and password. Leave the other fields blank for standard operation. The frame listens to Tempest broadcasts on your home network. Enter an ST- device serial only to filter multiple stations.
- Save, then return the phone to home Wi-Fi. Expect the forecast after clock sync and NOW after a fresh Tempest observation. Check the day strip and tap the middle for details. Use **••• → Playback → Background → Photo → Save** for rotating stills. Rotate controls seconds per image or video.
- [Connect Más Viento, The Ventana View and iKitesurf](relay/README.md). The optional relay URL is a secret. Keep it out of GitHub.
- After testing, use a stable 5 V supply appropriate for the panel and route the cable without pulling on the USB port.

## Troubleshooting and recovery

- **No port** — check the cable and USB serial driver for your board. Compare the port list before and after connecting. A power-only cable may still light the screen.
- **Connecting times out** — hold BOOT, tap RESET, keep BOOT down while esptool starts connecting, then release. If transfers fail, retry at 115200 baud.
- **Black screen** — press RESET with BOOT released, check power and confirm the exact revision. Serial diagnostics use 115200 baud. For source builds select OPI PSRAM, Huge APP and USB CDC off.
- **No NOW** — put the Tempest hub and panel on the same LAN, allow local broadcasts on UDP 50222 and turn off guest isolation for these devices. Check the sensor filter.
- **Restore** — substitute your backup filename and port in `python3 -m esptool --chip esp32s3 --port PORT write-flash 0x0 original.bin`. The Mac script's tool is at `"$HOME/Library/Application Support/SportingChance/venv/bin/esptool"`. Use the backup made on that exact panel.

[Elecrow hardware](https://media-cdn.elecrow.com/wiki/esp32-display-702727-intelligent-touch-screen-wi-fi26ble-800480-hmi-display.html) · [Espressif flash commands](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html) · [Boot mode](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/boot-mode-selection.html)
