#pragma once
#include "Photos.h"
#include "Loops.h"
GFXcanvas16 *screen;
JPEGDEC jpeg;
uint16_t *halfFrame;
const uint16_t navy = 0x0863, white = 0xffff, dim = 0x9d15;
const uint16_t colors[] = {0x36fa, 0xfe85, 0xfb07, 0xc4df, dim};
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
void show() { esp_lcd_panel_draw_bitmap(lcd, 0, 0, 800, 480, screen->getBuffer()); }
void icon(Mode m, int x, int y, int z = 1) {
  uint16_t c = colors[m];
  auto line = [&](int a, int b, int d, int e, int r = 2) {
    int n = max(abs(a - d), abs(b - e)) * z + 1;
    for (int i = 0; i <= n; i++)
      screen->fillCircle(x + a * z + (d - a) * z * i / n, y + b * z + (e - b) * z * i / n, r * z,
                         c);
  };
  auto ring = [&](int a, int b, int r) {
    for (int i = 0; i < 3 * z; i++)
      screen->drawCircle(x + a * z, y + b * z, r * z - i, c);
  };
  if (m == FISH) {
    // Tail, curved body, crossed eye and downward spear from the pencil sketch.
    line(-26, -11, -26, 12, 1);
    line(-26, -11, -14, 1, 1);
    line(-26, 12, -14, 1, 1);
    const int pts[][2] = {{-14, 1}, {-7, -5}, {1, -9},  {9, -10}, {16, -8}, {22, -5}, {26, -1},
                          {25, 4},  {20, 9},  {14, 13}, {7, 14},  {0, 12},  {-7, 7},  {-14, 1}};
    for (int i = 1; i < 14; i++)
      line(pts[i - 1][0], pts[i - 1][1], pts[i][0], pts[i][1], 1);
    line(16, -5, 20, -1, 1);
    line(20, -5, 16, -1, 1);
    line(9, -20, 5, 4, 1);
    line(-1, -1, 5, 4, 1);
    line(5, 4, 12, 0, 1);
  } else if (m == BIKE) {
    ring(-15, 7, 11);
    ring(15, 7, 11);
    line(-15, 7, -7, -7, 1);
    line(-7, -7, 1, 7, 1);
    line(1, 7, -15, 7, 1);
    line(-7, -7, 10, -7, 1);
    line(1, 7, 10, -7, 1);
    line(15, 7, 8, -15, 1);
    line(8, -15, 13, -15, 1);
    line(-11, -11, -6, -11, 1);
  } else if (m == KITE) {
    screen->fillCircle(x - 12 * z, y - 7 * z, 4 * z, c);
    line(-14, 0, -9, 7);
    line(-9, 7, -3, 7);
    line(-3, 7, 0, 14);
    line(-14, 0, -4, -2);
    line(-4, -2, 8, -19, 1);
    line(-4, -2, 24, -5, 1);
    line(8, -19, 17, -18);
    line(17, -18, 23, -12);
    line(23, -12, 24, -5);
    line(-15, 18, 5, 14);
    line(5, 14, 9, 11);
  } else if (m == STORM) {
    screen->fillTriangle(x + 4 * z, y - 22 * z, x - 15 * z, y + 4 * z, x + 6 * z, y + 4 * z, c);
    screen->fillTriangle(x - 5 * z, y + 22 * z, x + 15 * z, y - 4 * z, x - 6 * z, y - 4 * z, c);
  }
}
int pixels(JPEGDRAW *block) {
  if (block->x < 0 || block->y < 0 || block->x + block->iWidth > 400 ||
      block->y + block->iHeight > 168)
    return 0;
  for (int i = 0; i < block->iHeight; i++)
    memcpy(halfFrame + (block->y + i) * 400 + block->x, block->pPixels + i * block->iWidth,
           2 * block->iWidth);
  return 1;
}
Video active{};
int cursor = 4;
void background(Mode m) {
  if (active.data && active.mode != m) {
    free(active.data);
    active = {};
  }
  Video v;
  if (xQueueReceive(clips, &v, 0)) {
    if (v.mode == m && v.size > 12 && !memcmp(v.data, "SCV1", 4)) {
      free(active.data);
      active = v;
      cursor = 4;
    } else
      free(v.data);
  }
  static int prev = -1;
  if (prev != m) {
    prev = m;
    cursor = 4;
  }
  screen->fillScreen(navy);
  if (m == UNKNOWN)
    return;
  const uint8_t *p = active.data ? active.data : loops[m];
  int end = active.data ? active.size : loopsSizes[m];
  if (cursor + 4 >= end)
    cursor = 4;
  uint32_t n;
  memcpy(&n, p + cursor, 4);
  cursor += 4;
  bool ok = false;
  if (n > 32 && n <= 64000 && n <= end - cursor && jpeg.openFLASH(p + cursor, n, pixels)) {
    if (jpeg.getWidth() == 400 && jpeg.getHeight() == 168)
      ok = jpeg.decode(0, 0, 0);
    jpeg.close();
  }
  if (!ok) {
    free(active.data);
    active = {};
    cursor = 4;
    return;
  }
  cursor += n;
  for (int y = 0; y < 168; y++) {
    auto row = screen->getBuffer() + 1600 * y;
    for (int x = 0; x < 400; x++) {
      uint32_t c = halfFrame[y * 400 + x];
      int a = constrain((x - 95) * 24 / 115 + 8, 7, 32);
      uint16_t out = ((((c & 0xf81f) * a) >> 5) & 0xf81f) | ((((c & 0x7e0) * a) >> 5) & 0x7e0);
      row[2 * x] = row[2 * x + 1] = out;
    }
    memcpy(row + 800, row, 1600);
  }
}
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
  Video v;
  if (xQueueReceive(clips, &v, 0)) {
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
