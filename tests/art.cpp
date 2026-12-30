// c++ -std=c++17 tests/art.cpp -o /tmp/wind-test && /tmp/wind-test
#include "../SportingChance/Logic.h"
#include <algorithm>
#include <cassert>
#include <string>
using String = std::string;
struct Canvas {
  uint16_t pixels[480 * 800];
  uint16_t *getBuffer() { return pixels; }
} panel, *screen = &panel;
const uint16_t navy = 0x0863, white = 0xffff, dim = 0x9d15;
const char *weekdays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
void label(int, int, const String &, int, uint16_t) { assert(false); }
#include "../SportingChance/Ink.h"
int main() {
  for (int n = 0; n <= 120; n++) {
    String s = std::to_string(n);
    for (int i = 0; i < 3; i++) {
      std::fill_n(panel.pixels, 800 * 480, navy);
      int x = i == 0 ? 155 : i == 1 ? 63 : 400;
      int y = i == 0 ? 158 : i == 1 ? 431 : 42;
      int limit = i == 0 ? 240 : i == 1 ? 95 : 68;
      windNumber(x, y, s,
                 i == 0   ? (n < 100 ? type136 : type90)
                 : i == 1 ? type42
                          : type24,
                 i == 0   ? (n < 100 ? 10 : 5)
                 : i == 1 ? 4
                          : 2,
                 limit);
      int left = 800, right = 0;
      for (int j = 0; j < 800 * 480; j++)
        if (panel.pixels[j] != navy) {
          left = std::min(left, j % 800);
          right = std::max(right, j % 800);
        }
      assert(left < right && left >= x - limit / 2 && right <= x + limit / 2);
      assert(std::abs(left + right - 2 * x) <= 3);
    }
  }
  for (int i = 0; i < 4; i++) {
    std::fill_n(panel.pixels, 800 * 480, navy);
    icon(Mode(i), 155, 282, 2);
    icon(Mode(i), 140, 432);
    assert(std::count(panel.pixels, panel.pixels + 336 * 800, colors[i]) > 100);
    assert(std::count(panel.pixels + 336 * 800, panel.pixels + 480 * 800,
                      colors[i]) > 50);
  }
  for (auto s : weekdays)
    dayCaption(155, 43, s, white);
  dayCaption(155, 43, "NOW", white);
  dayCaption(155, 43, "TODAY", white);
  return 0;
}
