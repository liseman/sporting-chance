#include "../SportingChance/Logic.h"
#include <cassert>
#include <iostream>
int main(int argc, char **) {
  float level[240];
  for (int h = 0; h < 240; h++)
    level[h] = cosf((h - 48) * 3.14159265f / 6);
  Outlook o;
  tideTurns(o, level, 240, 48);
  assert(o.complete && o.count == 4);
  for (int j = 0; j < 4; j++) {
    assert(o.turns[j].minute == 360 * j);
    assert(o.turns[j].high == !(j % 2));
  }
  level[49] = level[48];
  tideTurns(o, level, 240, 48);
  assert(o.count == 4 && o.turns[0].minute == 30);
  level[55] = NAN;
  tideTurns(o, level, 240, 48);
  assert(!o.complete && !o.count);
  for (int h = 0; h < 240; h++)
    level[h] = cosf((h - 48 + 0.25f) * 3.14159265f / 12);
  tideTurns(o, level, 240, 48);
  assert(o.count == 2 && !o.turns[0].high && o.turns[1].minute == 1425);
  assert(solarMinute(25200 + 6 * 3600 + 1800, 25200) == 390);
  assert(solarMinute(0, 25200) == -1);
  HourRow r;
  r.day = 2;
  r.issued = 200000;
  assert(r.fresh(2, 200200) && !r.fresh(3, 200200) && !r.fresh(2, 264800));
  r.wind[0] = 80;
  r.wind[1] = 72;
  r.wind[8] = 15;
  r.wind[9] = 21;
  r.wind[15] = 34;
  assert(bestPair(r, 8, 18) == 18);
  assert(bestPair(r, 10, 18) == -1);
  if (argc > 1) {
    for (float &f : level)
      assert(std::cin >> f);
    for (int day = 0; day < 7; day++) {
      tideTurns(o, level, 240, 48 + day * 24);
      assert(o.complete && o.count > 0);
      for (int j = 0; j < o.count; j++) {
        auto t = o.turns[j];
        if (j)
          assert(t.minute > o.turns[j - 1].minute);
        std::cout << (t.high ? " H" : " L") << t.minute / 60 << ":"
                  << t.minute % 60;
      }
      std::cout << "\n";
    }
  }
}
