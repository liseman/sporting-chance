#pragma once
#include "Photos.h"

// Sporting Chance draws its artwork once in PSRAM. LVGL treats it as an image
// and sends it through the factory 48-row draw buffer to LovyanGFX.
class PanelCanvas : public GFXcanvas16 {
public:
  PanelCanvas() : GFXcanvas16(800, 480, false) { setTextWrap(false); }
  void init() {
    buffer = (uint16_t *)ps_calloc(800 * 480, sizeof(uint16_t));
    if (!buffer)
      abort();
    dashboard = lv_canvas_create(lv_scr_act());
    lv_canvas_set_buffer(dashboard, buffer, 800, 480, LV_IMG_CF_TRUE_COLOR);
    lv_obj_clear_flag(dashboard, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(dashboard, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(dashboard, pressed, LV_EVENT_PRESSED, nullptr);
  }
};
PanelCanvas artwork;
PanelCanvas *screen = &artwork;
void paint(const std::function<void()> &fn) {
  fn();
  lv_obj_invalidate(dashboard);
  lv_refr_now(display);
}
JPEGDEC jpeg;
const uint16_t navy = 0x0863, white = 0xffff, dim = 0x9d15;
const char *weekdays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
void label(int x, int y, String s, int size = 1, uint16_t color = white, bool big = false) {
  screen->setFont(big ? &::FreeSansBold24pt7b : &::FreeSansBold12pt7b);
  screen->setTextSize(size);
  screen->setTextColor(color);
  int16_t l, t;
  uint16_t w, h;
  screen->getTextBounds(s.c_str(), 0, 0, &l, &t, &w, &h);
  screen->setCursor(x - l - w / 2, y - t - h / 2);
  screen->print(s);
}
#include "Ink.h"
PhotoFile active{};
int photoPixels(JPEGDRAW *b) {
  if (b->x < 0 || b->y < 0 || b->x + b->iWidth > 800 || b->y + b->iHeight > 336)
    return 0;
  for (int i = 0; i < b->iHeight; i++)
    memcpy(screen->getBuffer() + (b->y + i) * 800 + b->x, b->pPixels + i * b->iWidth,
           b->iWidth * 2);
  return 1;
}
void photo(Mode m) {
  screen->fillScreen(navy);
  if (active.data && active.mode != m) {
    free(active.data);
    active = {};
  }
  PhotoFile v;
  if (xQueueReceive(images, &v, 0)) {
    if (v.mode == m && v.size > 100 && v.data[0] == 255 && v.data[1] == 216) {
      free(active.data);
      active = v;
    } else
      free(v.data);
  }
  if (m == UNKNOWN)
    return;
  if (active.data) {
    bool ok = false;
    if (jpeg.openRAM(active.data, active.size, photoPixels)) {
      if (jpeg.getWidth() == 800 && jpeg.getHeight() == 336)
        ok = jpeg.decode(0, 0, 0);
      jpeg.close();
    }
    if (ok)
      return;
    free(active.data);
    active = {};
  }
  if (jpeg.openFLASH(photos[m], photosSizes[m], photoPixels)) {
    jpeg.decode(0, 0, 0);
    jpeg.close();
  }
}
