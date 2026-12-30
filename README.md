# Sporting Chance

A seven-day wind and water display for La Ventana, Baja California Sur. Designed for the **Elecrow CrowPanel 7.0 DIS08070H**, standard ESP32-S3, RGB 800 × 480, GT911 touch, 8 MB OPI PSRAM. The pin map targets the standard V3.x, with an optional PCA9557 at 0x18. Check the PCB before flashing. Advance, P4 and other resolutions need different drivers.

The frame gets its forecast directly from Open-Meteo and listens for a local Tempest hub. It plays silent video or displays a full-resolution still above the four-day strip. No API keys, SD card, Cloudflare or always-on computer required. The GitHub media library is optional.

## Install

1. Back up the original firmware first if you want to restore the factory demo. Connect through the USB serial port with a data cable. Use a stable 5 V supply rated for the board.
2. For the prebuilt image, use esptool v5 and the merged binary supplied with the download. Replace PORT with the serial device. This writes the first 4 MB including settings. Do not flash the smaller application file at zero.

   ```sh
   esptool --chip esp32s3 --port PORT read-flash 0 ALL factory.bin
   esptool --chip esp32s3 --port PORT write-flash 0x0 SportingChance.bin
   ```

3. On first boot join **Sporting Chance** on your phone using the eight digits on screen. Stay connected even if the phone reports no internet. Open **http://192.168.4.1** and enter your 2.4 GHz Wi-Fi credentials. Optionally enter the Tempest device serial starting with ST- if multiple hubs are nearby. Leave the video URL blank for this repository.
4. The frame restarts. Allow time for Wi-Fi, NTP and the forecast. On the same LAN the Tempest observation usually follows within a minute. Client isolation or a guest VLAN may block the UDP broadcast. To update credentials open **••• → Device → Wi-Fi / media**. This saves pending settings and restarts the temporary access point. A blank network keeps the previous credentials. A blank sensor field accepts any local Tempest. The setup page is HTTP inside the temporary password-protected Wi-Fi network. Preferences are in local NVS and are not encrypted by this sketch.
5. To undo the firmware change, write factory.bin back at 0x0 using the same command. Never publish your backups or device credentials.

## Build from source

Open **SportingChance/SportingChance.ino** and keep all adjacent headers together. Use Arduino IDE with Espressif esp32 **3.2.1**, board **ESP32S3 Dev Module**, OPI PSRAM, 4 MB flash layout, Huge APP (3 MB, no OTA), USB CDC on boot disabled. GPIO 19/20 are touch I²C. The 4 MB layout also fits larger flash chips. Install the following Library Manager versions, or use Arduino CLI.

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.2.1 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install 'ArduinoJson@7.3.2' 'JPEGDEC@1.8.5' 'Adafruit GFX Library@2.0.1' 'Adafruit BusIO@1.17.4'
arduino-cli compile --fqbn esp32:esp32:esp32s3:PSRAM=opi,PartitionScheme=huge_app,FlashSize=4M,USBMode=hwcdc,CDCOnBoot=default --export-binaries SportingChance
```

## Controls

- Tap an edge to move a day or a lower tile to jump. Tap the day label to return to today or switch TODAY / NOW. The home timeout defaults to 30 seconds.
- Tap the center for wind, gust, strongest two-hour window, 09:00 water temperature, wave height, period and estimated clarity. Tap again to close.
- Tap the three dots for playback mode, brightness, clip interval, home timeout, activity thresholds, local start and end hours, lightning range and hold, forecast storm override, local sensor, touch inversion and default view. Save restarts. Cancel discards pending changes. Restore defaults resets the controls on Save and keeps network settings.
- NOW uses the Tempest report average, converted from m/s to knots. A three-minute gap blanks that reading. TODAY uses the strongest average of two consecutive hourly forecast values from 08:00 to 18:00 local time by default, including elapsed hours. A calm morning can still be a kite day. Thresholds use unrounded speeds. The integer readout rounds away from a boundary if necessary to match the icon. Detail shows one decimal.
- Below 6 is spearfishing, 6 through 14 is biking and above 14 is kiteboarding. A forecast thunderstorm (WMO 95, 96 or 99) in the selected day overrides wind. Elapsed hours are excluded for storms today. Local strikes within 40 km override today for 30 minutes by default. The bolt shows a storm, never a recommendation to go out. Storm clips include lightning flashes. Select Photo to avoid motion.
- Forecasts expire after three hours. An unavailable reading shows dashes. The frame retries weather every 20 minutes or 90 seconds after failure. Forecast data needs internet and a synchronized clock. Local broadcast data is unauthenticated.
- Estimated visibility is a **rough exposure indicator** using 48 hours of wave height and precipitation and 24 hours of wind before 09:00. It is not measured underwater range. No tide, current, satellite clarity, direction or official warning feed is included. The frame cannot establish that any activity is safe. Check local conditions and official warnings. Más Viento and iKitesurf Pro are not connected.

## Media and refresh

Video uses a 400 × 168 baseline JPEG sequence scaled 2× to the 800 × 336 hero region, targeting 10 fps. The processor and memory bandwidth determine actual playback. Photo uses four embedded 800 × 336 images. One short loop per mode is built into flash. A background task downloads one longer clip to PSRAM, then plays it repeatedly while offline. On a mode change the matching embedded loop is available immediately. Longer clips rotate every three minutes by default. Each boot randomizes the starting index. At 600 KB per clip, continuous use at this interval transfers roughly 288 MB/day.

[Video credits and licenses](media/CREDITS.md) · [Discovered clip credits](media/fresh.json)

The online index contains four lists in fish, bike, kite and storm order. The frame checks it every six hours. To use your own hosting, serve the media directory over HTTPS with a publicly trusted certificate and no redirect. Enter the folder URL on the setup page. Use **off** for just the embedded clips or **default** for the original feed. Use only a trusted source. The firmware does not parse YouTube or general video URLs.

The Refresh footage workflow runs Tuesdays at 12:17 UTC and can also run manually. It searches Wikimedia Commons for matching WebM titles with supported license metadata, adds at most one qualifying excerpt per category and keeps six additional active clips per category. It retains source credits. Automated searches can miss or misclassify footage. Disable the workflow under Actions to freeze the catalog. GitHub may pause schedules on inactive repositories. A local run requires Python 3, FFmpeg and Pillow.

```sh
python3 tools/discover.py
python3 tests/media.py
g++ -std=c++17 tests/test.cpp -o /tmp/sport-test && /tmp/sport-test
```

For custom clips run `python3 tools/pack.py input.mp4 5 media/ride.scv` to start at second 5, then add the filename to the appropriate index list and credit your source. SCV1 consists of four ASCII magic bytes followed by a little-endian 32-bit length and JPEG bytes per frame. The sketch caps downloads at 950,000 bytes. tools/embed.py rebuilds the four embedded loops from the original media. Photos.h is ready to compile as supplied.

## Data and hardware references

- [Open-Meteo weather](https://open-meteo.com/en/docs) and [marine](https://open-meteo.com/en/docs/marine-weather-api), CC BY 4.0, processed into local forecasts and an exposure estimate. Free API for noncommercial use.
- [Tempest UDP reference](https://weatherflow.github.io/Tempest/api/udp/v143/) for obs_st and evt_strike, port 50222.
- [Elecrow board repository](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480). Serial diagnostics at 115200. If GT911 address prints 00, check board revision, I²C and power. Physical panel testing remains necessary.
