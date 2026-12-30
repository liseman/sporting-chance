#include "../SportingChance/Logic.h"
#include <cassert>
int main() {
  assert(pick(5.99, false) == FISH && pick(6, false) == BIKE && pick(14, false) == BIKE &&
         pick(14.01, false) == KITE);
  assert(pick(-1, false) == UNKNOWN && pick(NAN, false) == UNKNOWN && pick(4, true) == STORM);
  assert(localDay(86400 + OFFSET - 1) == 0 && localDay(86400 + OFFSET) == 1);
  float v[72] = {}, g[72] = {}, r[72] = {}, s[72] = {};
  int c[72] = {};
  v[61] = 16;
  v[62] = 20;
  g[61] = 29;
  v[50] = 60;
  c[50] = 95;
  auto f = [&]() { return forecast(v, g, c, r, s, s, s, 48, 8); };
  assert(f().storm == -1 && f().hour == 13 && f().knots == 18 && f().gust == 29);
  c[69] = 99;
  assert(f().storm == 21);
  s[33] = -1;
  assert(f().clarity == -1);
  s[33] = 1.4;
  assert(f().clarity == 0);
}
