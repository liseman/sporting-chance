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
uint16_t frames[2][800 * 480];
uint8_t *last = nullptr;
int flushes = 0;
struct {
  struct {
    bool presentFrameBuffer(uint8_t *p) {
      assert(p != last);
      assert(p == (uint8_t *)frames[0] || p == (uint8_t *)frames[1]);
      last = p;
      ++flushes;
      return true;
    }
  } rgb;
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
void delay(int ms) { lv_tick_inc(ms); }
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
  auto first = frames[0], second = frames[1];
  touchPresent = true;
#include "registration.h"
  lv_obj_add_event_cb(dashboard, drawDashboard, LV_EVENT_DRAW_MAIN, nullptr);
  lv_timer_handler();
  for (int i = 1; i <= 24; i++) {
    int before = flushes;
    paint([&] {
      assert(screen->buffer != (uint16_t *)last);
      std::fill_n(screen->buffer, 800 * 480, (uint16_t)i);
    });
    assert(flushes == before + 1);
    for (int j = 0; j < 800 * 480; j++)
      assert(((uint16_t *)last)[j] == i);
    lv_tick_inc(45);
    lv_timer_handler();
    assert(flushes == before + 1);
  }
  int stable = flushes;
  int x, y;
  digitizer.isTouched = true;
  lv_tick_inc(50);
  assert(tap(x, y) && x == 199 && y == 119);
  for (int i = 0; i < 6; i++) {
    lv_tick_inc(50);
    assert(!tap(x, y));
  }
  digitizer.isTouched = false;
  lv_tick_inc(50);
  assert(!tap(x, y));
  settings.flip = true;
  digitizer.isTouched = true;
  lv_tick_inc(50);
  assert(tap(x, y) && x == 600 && y == 360);
  assert(flushes == stable);
  puts("LVGL frame alternation, stationary frames and touch events passed");
}
