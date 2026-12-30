# Put Sporting Chance on the wall

Use the standard **Elecrow CrowPanel DIS08070H, 7-inch 800 × 480 ESP32-S3 V3.0**. Look for the version on the back of the PCB. The Advance, ESP32-P4 and smaller boards use other hardware. Do not flash this image onto them.

## Quick update without a backup

For a standard V3.0 panel already running Sporting Chance, unzip the latest project, connect the serial USB-C cable and run `bash install-mac.sh rom-update` from the extracted folder. Choose the same port as before and type **FLASH**. This uses the ROM loader, skipping stub startup, layout detection and backup. Only the app partition changes. Use this route only with the existing Sporting Chance layout. To undo, use this same installer with the previous release’s firmware folder including its matching checksum file.

## Check the new display driver

The first boot of this build requests a 24 MHz pixel clock. The previous firmware’s clock preference is preserved separately. After updating, check that the bottom edge below the four forecast tiles stays solid. Select **••• → Display → Test display**. Look for two continuous borders and stationary color bars. Tap to return. If speckles or shifting appear, tap **−** once for 20 MHz. For the previous default select 16 MHz. If the panel is unreadable at startup, use the previous Scan package and run its ROM update to roll back. Change one setting at a time. Save only a stable setting. Reset restores the last saved timing if a preview is unreadable.

## Update a frame already running Sporting Chance on Mac with a backup

[Download the current ZIP](https://github.com/liseman/sporting-chance/archive/refs/heads/main.zip), unzip it, and connect the standard V3.0 panel by USB-C data cable. Close other serial monitors. Open Terminal, type `cd ` followed by a space, drag the unzipped folder into Terminal and press Return. With Python 3.10 or newer, run

```bash
bash install-mac.sh update
```

Choose the panel port, wait for the private backup, and type **FLASH** when prompted. The installer checks the old application and partition layout before writing just the application at 0x10000. Wi-Fi and preferences stay on the device. Photos start in Rotate mode. If the layout check fails, stop and check the panel model and previously installed firmware. A full install resets settings.

Press RESET after verification. During the first three seconds, look for **PCA9557 detected** and **Goodix** at 0x5d or 0x14. Tap anywhere to test. A dot should appear under your finger and the network picker should open. Choose **Exit** to keep the existing connection.

## If the stub flasher fails on an existing frame

For an existing standard V3.0 installation of Sporting Chance with app0 at 0x10000, run the following from this folder.

```bash
SC_BAUD=115200 bash install-mac.sh rom-update
```

Choose the serial port that identified the ESP32-S3. This uses the built-in ROM loader, skips the backup and device layout check, and writes only the 3 MiB app partition. It leaves the bootloader, partition table and preferences alone. Do not use this for first installation or a different partition layout. Keep USB connected. If automatic boot fails, hold BOOT, tap RESET, release BOOT and retry. After completion tap RESET with BOOT released.

## First installation on Mac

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

- Select your 2.4 GHz network on the screen and type the password on the frame. **Other** handles hidden networks. **Sources** lets you set the optional Tempest serial, relay and photo feed. Leave these blank to start. On subsequent boots tap the startup screen to return here.
- Optional **Use phone** opens **Sporting Chance** without a password for one client for up to five minutes. Visit **http://192.168.4.1** and save. Use this only in private because nearby devices could read credentials sent over open Wi-Fi and HTTP.
- Expect the forecast after clock sync and NOW after a fresh Tempest observation. Use **••• → Display → Rotate / sec** for the time between photos. Save to apply.
- [Connect Más Viento, The Ventana View and iKitesurf](relay/README.md). The optional relay URL is a secret. Keep it out of GitHub.
- After testing, use a stable 5 V supply appropriate for the panel and route the cable without pulling on the USB port.

## Troubleshooting and recovery

- **No touch** — run `bash install-mac.sh console`, select the port and tap RESET. Check for the PCA9557 and Goodix messages at 115200 baud. Send `w` to open phone setup without touching the screen, or `s` from the dashboard to return to on-device setup. Exit the console with Ctrl-]. If touch stays dead, record both startup lines and whether a dot appeared. A detected controller confirms communication only.
- **No port** — check the cable and USB serial driver for your board. Compare the port list before and after connecting. A power-only cable may still light the screen.
- **Invalid head of packet / serial noise** — release BOOT, tap RESET and check whether the new touch diagnostic screen appears. Close serial monitors. Use a short USB data cable directly to the Mac. Run `bash install-mac.sh update` again for an existing installation. This version uses 115200 baud and compares the application against the fresh backup before asking to write. A full read can take several minutes. If it matches, the script exits without writing. For another slower attempt use `SC_BAUD=57600 bash install-mac.sh update`. If the layout or app check fails after an interrupted write, keep the original pre-update backup and stop. Never restore a .partial file. Report the stage and last 15 lines of output.
- **Connecting times out** — hold BOOT, tap RESET, keep BOOT down while esptool starts connecting, then release. If needed, try a different data cable.
- **Black screen** — press RESET with BOOT released, check power and confirm the exact revision. Serial diagnostics use 115200 baud. For source builds select OPI PSRAM, Huge APP and USB CDC off.
- **No NOW** — put the Tempest hub and panel on the same LAN, allow local broadcasts on UDP 50222 and turn off guest isolation for these devices. Check the sensor filter.
- **Restore** — substitute your backup filename and port in `python3 -m esptool --chip esp32s3 --port PORT write-flash 0x0 original.bin`. The Mac script's tool is at `"$HOME/Library/Application Support/SportingChance/venv/bin/esptool"`. Use the backup made on that exact panel.

[Elecrow hardware](https://media-cdn.elecrow.com/wiki/esp32-display-702727-intelligent-touch-screen-wi-fi26ble-800480-hmi-display.html) · [Espressif flash commands](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html) · [Boot mode](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/boot-mode-selection.html)
