"""Compare the frame to Elecrow's V3.0 factory sources and published app.
Pass a local Elecrow repository root to run offline.
"""
from pathlib import Path
import hashlib
import re
import sys
from urllib.request import urlopen

base = 'https://raw.githubusercontent.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/5091413eb21200264c2b025078154f27944eac24/'


def vendor(name):
    if len(sys.argv) > 1:
        return (Path(sys.argv[1]) / name).read_bytes()
    with urlopen(base + name, timeout=60) as response:
        return response.read()


source = vendor('factory_sourecode/LvglWidgets-LVGL-7.0-3.0/LvglWidgets-LVGL-7.0-3.0.ino').decode()
binary = vendor('factory_firmare/hmi7.0-factory-firmware-3.0/squareline_example.ino.bin')
assert hashlib.sha256(binary).hexdigest() == '2848f985a1f9e049847051cbd10ab2b24e49c9779fc850be307b3327d8ae1769'
assert b'2.0.14' in binary and b'LVGL Widgets Demo' in binary
panel = Path('SportingChance/Panel.h').read_text()


def values(text):
    return {k: int(v) for k, v in re.findall(
        r'\b(?:bus|cfg)\.(\w+)\s*=\s*(?:GPIO_NUM_)?(\d+);', text)}


expected = values(source.split('LGFX lcd;')[0])
pins = [expected.pop('pin_d' + str(i)) for i in range(16)]
actual = values(panel)
assert len(expected) == 22 and expected == actual, (expected, actual)
assert actual['freq_write'].to_bytes(4, 'little') in binary
assert pins == list(map(int, re.search(r'pins\[16\] = \{(.*?)\}', panel)[1].split(',')))
for token in ('800 * 480 / 10', 'lcd.pushImageDMA(', 'lv_disp_flush_ready(',
              'lv_disp_draw_buf_init(', 'lv_disp_drv_register(', 'lv_indev_drv_register(',
              'lcd.fillScreen(TFT_BLACK)', 'ledcSetup(1, 300, 8)', 'ledcWrite(1, 255)'):
    assert token in source and token in panel, token
for token in ('lv_display_set_buffers', 'presentFrameBuffer', 'lv_display_create'):
    assert token not in panel
print('Factory clock, 16 RGB pins, panel timings, LVGL transfers and backlight verified')
