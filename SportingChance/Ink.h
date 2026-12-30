#pragma once
#include "WindArt.h"
const uint16_t colors[] = {0x567f, 0x7f56, 0xfc11, 0xc53f, dim};
inline uint16_t blendInk(uint16_t bg, uint16_t fg, int alpha) {
  int b = 15 - alpha;
  return (((bg >> 11) * b + (fg >> 11) * alpha + 7) / 15 << 11) |
         ((((bg >> 5) & 63) * b + ((fg >> 5) & 63) * alpha + 7) / 15 << 5) |
         (((bg & 31) * b + (fg & 31) * alpha + 7) / 15);
}
// Each nibble stores coverage, blended over the actual photo in RGB565.
void ink(const Mask &g, int x, int y, uint16_t fg) {
  if (x < 0 || y < 0 || x + g.w > 800 || y + g.h > 480)
    return;
  auto pixels = screen->getBuffer();
  int n = 0;
  for (int j = 0; j < g.h; j++) {
    auto row = pixels + (y + j) * 800 + x;
    for (int i = 0; i < g.w; i++, n++) {
      int a = (g.data[n / 2] >> (4 * (n & 1))) & 15;
      if (a)
        row[i] = a == 15 ? fg : blendInk(row[i], fg, a);
    }
  }
}
void dayCaption(int x, int y, const String &s, uint16_t fg) {
  static const Mask *const days[] = {&captionSUN, &captionMON, &captionTUE, &captionWED,
                                     &captionTHU, &captionFRI, &captionSAT};
  const Mask *g = s == "NOW" ? &captionNOW : s == "TODAY" ? &captionTODAY : nullptr;
  for (int i = 0; !g && i < 7; i++)
    if (s == weekdays[i])
      g = days[i];
  if (g)
    ink(*g, x - g->w / 2, y - g->h / 2, fg);
  else
    label(x, y, s, 1, fg);
}
void windNumber(int cx, int cy, const String &s, const Mask *font, int gap, int limit) {
  if (!s.length() || s.length() > 3)
    return;
  const Mask *letters[3];
  int w = 0;
  for (unsigned i = 0; i < s.length(); i++) {
    const char c = s[i];
    if (c != '-' && (c < '0' || c > '9'))
      return;
    letters[i] = font + (c == '-' ? 10 : c - '0');
    w += letters[i]->w + (i ? gap : 0);
  }
  if (w > limit) {
    if (font != type24)
      windNumber(cx, cy, s, type24, 2, limit);
    return;
  }
  int x = cx - w / 2;
  for (unsigned i = 0; i < s.length(); i++) {
    const Mask &g = *letters[i];
    ink(g, x, cy - g.h / 2, white);
    x += g.w + gap;
  }
}
void icon(Mode m, int x, int y, int z = 1) {
  if (m >= UNKNOWN)
    return;
  const Mask &g = (z == 2 ? marks80 : marks46)[m];
  ink(g, x - g.w / 2, y - g.h / 2, colors[m]);
}
void shadeWind() {
  auto pixels = screen->getBuffer();
  for (int y = 0; y < 336; y++) {
    for (int x = 0; x < 420; x++) {
      int alpha = x < 230 ? 154 : (420 - x) * 154 / 190;
      auto &p = pixels[y * 800 + x];
      // Higher precision than the glyph masks to avoid vertical bands in bright skies.
      const int keep = 256 - alpha;
      int r = ((p >> 11) * keep + (navy >> 11) * alpha + 128) >> 8;
      int g = (((p >> 5) & 63) * keep + ((navy >> 5) & 63) * alpha + 128) >> 8;
      int b = ((p & 31) * keep + (navy & 31) * alpha + 128) >> 8;
      p = (r << 11) | (g << 5) | b;
    }
  }
}
