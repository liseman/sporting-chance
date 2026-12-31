// Uses the pinned LVGL sources. Simulate only the physical LCD and touch bus.
#include "lvgl.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <functional>
#include <queue>
struct GFXcanvas16 {
  uint16_t *buffer = nullptr;
  GFXcanvas16(int, int, bool alloc) { assert(!alloc); }
  void setTextWrap(bool) {}
};
struct {
  bool flip = false;
} settings;
struct {
  void println(const char *) { assert(false); }
} Serial;
unsigned long now = 0;
extern "C" unsigned long millis() { return now; }
void *ps_calloc(size_t count, size_t size) { return calloc(count, size); }
namespace lgfx { using rgb565_t = uint16_t; }
uint16_t frame[800 * 480];
int flushes = 0;
struct {
  void pushImageDMA(int x, int y, int w, int h, uint16_t *pixels) {
    assert(x == 0 && y == (flushes % 10) * 48 && w == 800 && h == 48);
    std::copy_n(pixels, w * h, frame + y * w);
    flushes++;
  }
  int width() { return 800; }
  int height() { return 480; }
} lcd;
struct {
  bool isTouched = false;
  struct {
    int x, y;
  } points[1] = {{600, 360}};
  void read() {}
} digitizer;
void delay(int ms) { now += ms; }
int map(int x, int a, int b, int c, int d) {
  return (x - a) * (d - c) / (b - a) + c;
}
struct PointXY;
using QueueHandle_t = int;
void xQueueSend(int, PointXY *, int);
bool xQueueReceive(int, PointXY *, int);
#include "widget.h"
std::queue<PointXY> events;
void xQueueSend(int, PointXY *p, int) { events.push(*p); }
bool xQueueReceive(int, PointXY *p, int) {
  if (events.empty())
    return false;
  *p = events.front();
  events.pop();
  return true;
}
int main() {
  lv_init();
  touchPresent = true;
  registerDisplay();
  artwork.init();
  lv_timer_handler();
  for (int i = 1; i <= 24; i++) {
    int before = flushes;
    paint([&] { std::fill_n(screen->buffer, 800 * 480, (uint16_t)i); });
    assert(flushes == before + 10);
    for (auto p : frame)
      assert(p == i);
    delay(45);
    lv_timer_handler();
    assert(flushes == before + 10);
  }
  int stable = flushes;
  int x, y;
  digitizer.isTouched = true;
  delay(50);
  assert(tap(x, y) && x == 199 && y == 119);
  for (int i = 0; i < 6; i++) {
    delay(50);
    assert(!tap(x, y));
  }
  digitizer.isTouched = false;
  delay(50);
  assert(!tap(x, y));
  settings.flip = true;
  digitizer.isTouched = true;
  delay(50);
  assert(tap(x, y) && x == 600 && y == 360);
  assert(flushes == stable);
  puts("LVGL 48-row transfers, stationary frames and touch events passed");
}
