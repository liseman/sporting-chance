// Run with bash tests/touch.sh from the project root.
// Simulates the expander and a press, held sample, release and second press.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <queue>
#include <vector>
using namespace std;
using esp_lcd_panel_handle_t = int;
using QueueHandle_t = int;
struct {
  bool flip;
} settings;
struct {
  void printf(const char *, ...) {}
  void println(const char *) {}
} Serial;
int addr = 0x5d, cycles = 0;
uint32_t millis() { return cycles * 10; }
void delay(int n) {
  if (n == 10 && ++cycles > 6)
    throw 0;
}
struct {
  vector<int> bytes;
  int a, reg, idx;
  vector<vector<int>> writes;
  void beginTransmission(int x) {
    a = x;
    bytes.clear();
  }
  void write(int x) { bytes.push_back(x); }
  int endTransmission(bool stop = true) {
    if (a == 0x18) {
      writes.push_back(bytes);
      return 0;
    }
    if (bytes.size() >= 2)
      reg = bytes[0] * 256 + bytes[1];
    return addr != a;
  }
  int requestFrom(int x, int n) {
    idx = 0;
    return n;
  }
  int read() {
    if (reg == 0x8140)
      return "911"[idx++];
    assert(reg == 0x814e);
    int b[] = {cycles == 3 ? 128 : 129, 0, 20, 3, 200, 1, 0, 0, 0};
    return b[idx++];
  }
} Wire;
queue<array<uint16_t, 2>> q;
void xQueueSend(int, void *data, int) {
  array<uint16_t, 2> a;
  memcpy(a.data(), data, 4);
  q.push(a);
}
bool xQueueReceive(int, void *data, int) {
  if (q.empty())
    return false;
  memcpy(data, q.front().data(), 4);
  q.pop();
  return true;
}
#include "touch_under_test.h"
int main() {
  expander = true;
  resetTouch();
  vector<vector<int>> expected = {{1, 0}, {3, 0}, {1, 1}, {3, 2}};
  assert(Wire.writes == expected);
  for (int a : {0x5d, 0x14}) {
    addr = a;
    cycles = 0;
    assert(findTouch() && touchAddr == addr);
    try {
      touchWorker(nullptr);
    } catch (int) {
    }
    int x, y;
    settings.flip = false;
    assert(tap(x, y) && x == 788 && y == 456);
    settings.flip = true;
    assert(tap(x, y) && x == 11 && y == 23);
    assert(!tap(x, y));
  }
  addr = 0;
  assert(!findTouch());
  cout << "Touch simulation passed" << endl;
}
