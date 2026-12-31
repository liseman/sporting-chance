# Sporting Chance

A seven-day wind and water display for La Ventana, Baja California Sur. Designed for the **Elecrow CrowPanel 7.0 DIS08070H**, standard ESP32-S3, RGB 800 × 480, GT911 touch, 8 MB OPI PSRAM. The pin map targets the standard V3.0, with a PCA9557 at 0x18. Check the PCB before flashing. Advance, P4 and other resolutions need different drivers.

The frame gets its forecast directly from Open-Meteo and listens for a local Tempest hub. It displays an activity photograph above the four-day strip. No API keys, SD card, Cloudflare or always-on computer required. The GitHub media library is optional.

## Get started

**[Installation and recovery guide](INSTALL.md)** · [Firmware](firmware/SportingChance.bin) · [Connecting weather sources](relay/README.md)

Already running Sporting Chance on a Mac-connected frame? Unzip the latest project and run `bash install-mac.sh rom-update` from its folder. Selecting the port starts the app update immediately. This skips the backup and preserves preferences on an existing Sporting Chance layout. For a new panel use `bash install-mac.sh` to overwrite the first 4 MiB including preferences.

Tap the startup screen to check touch and open Wi-Fi setup. Choose the network and enter its password on the frame. Keep the frame and Tempest hub on the same network. Optional **Use phone** opens an unprotected hotspot for up to five minutes. Use it only in private. Local preferences are unencrypted.

## Add a local forecast

Open **••• → Device**. On a phone on the same LAN, visit the displayed address. Enter the temporary PIN, select a day and confirm the wind from Más Viento, The Ventana View or iKitesurf Pro. No provider logins go to the frame. An optional read-only Gmail relay imports supported forecast emails. Follow the [source guide](relay/README.md) to enable it. This does not automatically read Facebook or a paid iKitesurf account.

## Build from source

Open **SportingChance/SportingChance.ino** and keep all adjacent headers together. Use Arduino IDE with Espressif esp32 **2.0.14**, board **ESP32S3 Dev Module**, OPI PSRAM, 4 MB flash layout, Huge APP (3 MB, no OTA), USB CDC on boot disabled. GPIO 19/20 are touch I²C. The 4 MB layout also fits larger flash chips. Run these commands from the project root. If you built the earlier course version, move the previous build/demo-libraries folder aside first. The Python helper downloads checksum-verified sources into build/demo-libraries, including Elecrow’s V3.0 LovyanGFX 1.1.8, LVGL 8.3.3 with its matching lv_conf.h, PCA9557 and GT911. For Arduino IDE, put those folders and lv_conf.h side by side in your sketchbook libraries directory. Avoid duplicate installations.

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@2.0.14 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install 'ArduinoJson@7.3.2' 'JPEGDEC@1.8.5' 'Adafruit GFX Library@2.0.1' 'Adafruit BusIO@1.17.4'
python3 tools/demo_libraries.py
arduino-cli compile --libraries "$PWD/build/demo-libraries" --fqbn esp32:esp32:esp32s3:PSRAM=opi,PartitionScheme=huge_app,FlashSize=4M,USBMode=hwcdc,CDCOnBoot=default --export-binaries SportingChance
```

## Which wind am I seeing?

**TODAY** shows the strongest two-hour forecast average during the selected window (08:00–18:00 by default). This includes hours that have already passed. Open-Meteo supplies 10 m wind for the fixed La Ventana coordinates. A valid imported forecast takes priority, first Más Viento and then iKitesurf. Tap the main reading for the source and the time window when available.

**NOW** shows the wind average from the latest local Tempest observation, converted to knots. Tap TODAY to switch. NOW determines the activity from the local wind. The hourly chart is always a forecast. The number blanks at three minutes without an update. The wave, water and visibility rows still use forecast data. Under **Device → Home screen**, choose **Live** and save to start on NOW. Configure the ST- serial under Sources if your LAN has more than one sensor.

## Controls

- Tap an edge to move a day or a lower tile to jump. Tap the day label to return to today or switch TODAY / NOW. The home timeout defaults to 30 seconds.
- Tap the main reading to open details for the selected day. Tap the center again to close.
- **Kiteboarding** shows local hours 0–23, with coral bars above the configured kite threshold. The graph uses [imported iKitesurf hourly speeds](relay/README.md) when available and otherwise labels the Open-Meteo hourly forecast. Missing hours stay blank. Peak refers to the highest available hourly value, while the header refers to the daily or live reading.
- **Biking** shows local sunrise, sunset, daylight duration and wind.
- **Spearfishing** shows local sunrise and sunset, estimated high and low tide times, waves, water temperature and estimated visibility. Tide times are interpolated from hourly Open-Meteo sea levels, including neighboring dates to resolve midnight turns. Flat extrema use their midpoint. Coastal predictions are approximate and unsuitable for navigation. Missing marine data shows as unavailable.
- **Storms** retain the warning and weather details. All clock times use La Ventana local time, UTC−7.
- Tap the three dots for photo rotation, image interval, home timeout, activity thresholds, local start and end hours, lightning range and hold, forecast storm override, local sensor, touch inversion and default view. Save restarts. Cancel discards pending changes. Restore defaults resets the controls on Save and keeps network settings.
- NOW uses the Tempest report average, converted from m/s to knots. A three-minute gap blanks that reading. Without an imported forecast, TODAY uses the strongest average of two consecutive hourly forecast values from 08:00 to 18:00 local time by default, including elapsed hours. A calm morning can still be a kite day. Thresholds use unrounded speeds. The integer readout rounds away from a boundary if necessary to match the icon. Detail shows one decimal.
- Below 6 is spearfishing, 6 through 14 is biking and above 14 is kiteboarding. A forecast thunderstorm (WMO 95, 96 or 99) in the selected day overrides wind. Elapsed hours are excluded for storms today. Local strikes within 40 km override today for 30 minutes by default. The bolt shows a storm, never a recommendation to go out.
- Forecasts expire after three hours. An unavailable reading shows dashes. The frame retries weather every 20 minutes or 90 seconds after failure. Forecast data needs internet and a synchronized clock. Local broadcast data is unauthenticated.
- Estimated visibility is a **rough exposure indicator** using 48 hours of wave height and precipitation and 24 hours of wind before 09:00. It is not measured underwater range. No tide, current, satellite clarity, direction or official warning feed is included. The frame cannot establish that any activity is safe. Check local conditions and official warnings.

## Photography

The frame rotates through 40 [credited photographs](media/PHOTOS.md), ten each for fish, mountain biking, kiteboarding and storms. They illustrate activities and conditions and are not live views. Each category starts at a random position and cycles every three minutes by default. In **Display**, change the interval to 30–900 seconds or select **Fixed** for the four built-in images, one per category.

The frame checks [photos.json](media/photos.json) every six hours. To expand the collection, add credited 800 × 336 baseline JPEGs under 240,000 bytes each to the media folder and append filenames to the appropriate list in fish, bike, kite, storm order. To use your own host, configure the HTTPS folder URL under **Sources**. Use a trusted certificate and direct links. Run `python3 tools/embed_photos.py` before compiling to replace the built-in photos.

## Factory display driver

The reference is Elecrow's [V3.0 factory sketch](https://raw.githubusercontent.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/5091413eb21200264c2b025078154f27944eac24/factory_sourecode/LvglWidgets-LVGL-7.0-3.0/LvglWidgets-LVGL-7.0-3.0.ino) and [published V3.0 factory firmware](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/tree/master/factory_firmare/hmi7.0-factory-firmware-3.0). The factory image contains the LVGL Widgets Demo name, Arduino-ESP32 2.0.14 build paths and a 15,000,000 clock constant. Elecrow also publishes a separate 24 MHz Arduino course.

Sporting Chance follows the factory sketch's 15 MHz request, data pins, sync and porch values, polarity, panel dimensions, black startup fill, PCA9557 reset and GT911 mapping. GPIO 2 starts low for 500 ms, then runs at full duty on LEDC channel 1 at 300 Hz with 8-bit resolution. Saved clock and brightness overrides have no effect.

The dashboard uses an LVGL canvas in PSRAM for the forecast artwork. LVGL passes up to 38,400 RGB565 pixels per flush to LovyanGFX through pushImageDMA, as in the factory source. A full redraw takes ten 48-row transfers. The app retains its own screens, network tasks and timing. The library versions come from Elecrow’s older Arduino_7inch/V3.0 folder. The original factory sketch has no lockfile.

Run `python3 tests/display.py` to compare the display settings against Elecrow's source and factory binary. Run `LVGL_DIR="$PWD/build/demo-libraries/lvgl" bash tests/touch.sh` to test LVGL transfers and touch events with simulated hardware. The library helper verifies every installed file against tools/factory_files.json. Arduino CLI can report that it found no precompiled LVGL library for esp32s3. It then compiles the supplied C sources.

**••• → Display → Test display** shows a fixed pattern. Check both borders, tap to return, then check a stationary photo and a photo change.

## Display artwork

The firmware composites antialiased Inter Bold numerals, day labels and custom icons over the photograph. The [Inter license](tools/Inter-OFL.txt) covers the typeface. All masks are included in the sketch. To regenerate them, use Node and ImageMagick 6 with `node tools/wind-art.mjs /path/to/Inter_700Bold.ttf`. For the desktop rendering tests run `c++ -std=c++17 tests/art.cpp -o /tmp/wind-test && /tmp/wind-test`.

## Data and hardware references

- [Open-Meteo weather](https://open-meteo.com/en/docs) and [marine](https://open-meteo.com/en/docs/marine-weather-api), CC BY 4.0, processed into local forecasts and an exposure estimate. Free API for noncommercial use.
- [Tempest UDP reference](https://weatherflow.github.io/Tempest/api/udp/v143/) for obs_st and evt_strike, port 50222.
- [Elecrow board repository](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480). Serial diagnostics at 115200. If GT911 address prints 00, check board revision, I²C and power. Physical panel testing remains necessary.
