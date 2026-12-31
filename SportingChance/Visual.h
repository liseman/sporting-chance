#pragma once
#include "Photos.h"

// This LVGL custom widget draws into the layer that LVGL chose for this frame.
// GFX supplies the application's text and shape primitives without an extra canvas.
class PanelCanvas : public GFXcanvas16 {
public:
  PanelCanvas() : GFXcanvas16(800, 480, false) { setTextWrap(false); }
  void bind(uint8_t *pixels) { buffer = reinterpret_cast<uint16_t *>(pixels); }
};
PanelCanvas artwork;
PanelCanvas *screen = &artwork;
using Painter = std::function<void()>;
const Painter *activePainter = nullptr;
void drawDashboard(lv_event_t *event) {
  if (!activePainter)
    return;
  auto layer = lv_event_get_layer(event);
  screen->bind(layer->draw_buf->data);
  (*activePainter)();
  screen->bind(nullptr);
}
void paint(const Painter &fn) {
  // lv_refr_now runs synchronously. No reference to the caller survives the draw.
  activePainter = &fn;
  lv_obj_invalidate(dashboard);
  lv_refr_now(display);
  activePainter = nullptr;
}
JPEGDEC jpeg;
const uint16_t navy = 0x0863, white = 0xffff, dim = 0x9d15;
const char *weekdays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
void label(int x, int y, String s, int size = 1, uint16_t color = white, bool big = false) {
  screen->setFont(big ? &FreeSansBold24pt7b : &FreeSansBold12pt7b);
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
