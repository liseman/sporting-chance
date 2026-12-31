"""Check the RGB panel against Elecrow's pinned 7-inch V3.0 course and bus.
Run python3 tests/display.py from the project root. Pass a local Arduino
directory as the first argument to check an offline copy of the vendor sources.
"""
import re
import sys
from pathlib import Path
from urllib.request import urlopen

base = ("https://raw.githubusercontent.com/Elecrow-RD/"
        "CrowPanel-7.0-HMI-ESP32-Display-800x480/"
        "5091413eb21200264c2b025078154f27944eac24/example/V3.0/Arduino/")


def vendor(name):
    if len(sys.argv) > 1:
        return (Path(sys.argv[1]) / name).read_text()
    with urlopen(base + name, timeout=30) as response:
        return response.read().decode()


example = vendor("Course/LVGL_Arduino7.0/LVGL_Arduino7.0.ino")
bus = vendor("libraries/LovyanGFX/src/lgfx/v1/platforms/esp32s3/Bus_RGB.cpp")
panel = Path("SportingChance/Panel.h").read_text()
visual = Path("SportingChance/Visual.h").read_text()


def values(source, prefix):
    pattern = r"\b" + re.escape(prefix) + r"([\w.]+)\s*=\s*([^;]+);"
    return dict(re.findall(pattern, source))


def numbers(source, key):
    return [int(v) for v in re.search(key + r"[^=]*=\s*\{([^}]+)\}", source)[1].split(",")]


cfg = values(example, "busConfig.")
actual = values(panel, "bus.")
del cfg["panel"], actual["panel"]
assert len(cfg) == 16 and cfg == actual, (cfg, actual)
assert values(panel, "cfg.") == values(example, "panelConfig.")
assert numbers(panel, r"pins\[") == numbers(example, "dataPins")
for token in ("lv_tick_set_cb(millis)", "getFrameBuffer(0)", "getFrameBuffer(1)",
              "LV_COLOR_FORMAT_RGB565", "LV_DISPLAY_RENDER_MODE_FULL", "presentFrameBuffer(",
              "lv_display_flush_ready(", "lv_indev_set_read_cb(", "delay(15)"):
    assert token in example and token in panel, token
assert "digitalWrite(2, HIGH)" in panel
assert "LV_EVENT_DRAW_MAIN" in Path("SportingChance/Frame.h").read_text()
assert "GFXcanvas16(800, 480, false)" in visual
assert "presentFrameBuffer" in bus
for token in ("esp_lcd_panel_draw_bitmap", "ledcWrite", "set_pclk"):
    assert all(token not in p.read_text() for p in Path("SportingChance").glob("*.h"))
print("Elecrow panel, timing, pin map, LVGL and presentation checks passed")
