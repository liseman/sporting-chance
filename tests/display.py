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
cfg.update({"panel->width()": "800", "panel->height()": "480"})
expected = values(bus, "panel_config.")
actual = values(panel, "p.")
actual.update({"timings." + k: v for k, v in values(panel, "t.").items()})
idx = int(re.search(r"defaultClock = (\d+)", panel)[1])
actual["timings.pclk_hz"] = str(numbers(panel, "panelMHz")[idx] * 1000000)
for key, val in expected.items():
    if val.startswith("_cfg."):
        field, space, suffix = val[5:].partition(" ")
        val = cfg[field] + space + suffix
    assert actual[key] == val, (key, actual[key], val)
assert len(expected) >= 24
assert numbers(panel, "pins\\[") == numbers(example, "dataPins")
assert "callbacks.on_vsync" in panel
assert "GFXcanvas16(800, 480, false)" in visual
assert visual.index("esp_lcd_panel_draw_bitmap") < visual.index("while (scans == before)") < visual.index("screen->select")
print("Elecrow V3 RGB configuration matches", len(expected), "fields and all 16 data pins")
