#pragma once
#include <cmath>
#include <stdint.h>
struct Tide {
  int16_t minute = -1;
  bool high = false;
};
struct Outlook {
  int16_t rise = -1, set = -1;
  float wind[24];
  Tide turns[6];
  uint8_t count = 0;
  bool complete = false;
  Outlook() {
    for (float &v : wind)
      v = -1;
  }
};
inline int solarMinute(int64_t epoch, int64_t midnight) {
  auto elapsed = epoch - midnight;
  return elapsed >= 0 && elapsed < 86400 ? (elapsed + 30) / 60 : -1;
}
// Use adjacent hours on both sides of the local day. A flat peak counts only once.
inline void tideTurns(Outlook &out, const float *v, int size, int start) {
  out.count = 0;
  out.complete = false;
  if (start < 4 || start + 27 >= size)
    return;
  for (int j = start - 4; j < start + 28; j++)
    if (!std::isfinite(v[j]))
      return;
  out.complete = true;
  for (int i = start - 3; i <= start + 24; i++) {
    int j = i;
    while (j < start + 27 && v[j + 1] == v[i])
      ++j;
    if (j == start + 27)
      break;
    float left = v[i - 1], right = v[j + 1], mid = v[i];
    bool high = mid > left && mid > right, low = mid < left && mid < right;
    if (high || low) {
      float offset = i == j ? 0.5f * (left - right) / (left - 2 * mid + right) : 0.5f * (j - i);
      int minute = lroundf(60 * ((i - start) + offset));
      if (minute >= 0 && minute < 1440 && out.count < 6) {
        out.turns[out.count].minute = (int16_t)minute;
        out.turns[out.count++].high = high;
      }
    }
    i = j;
  }
}
struct HourRow {
  int32_t day = 0;
  int64_t issued = 0;
  float wind[24];
  HourRow() {
    for (float &v : wind)
      v = -1;
  }
  bool fresh(long d, int64_t now) const {
    return d == day && issued > now - 64800 && issued <= now + 60;
  }
};
inline float bestPair(const HourRow &row, int first, int last) {
  float best = -1;
  for (int i = first; i + 1 < last; i++)
    if (row.wind[i] >= 0 && row.wind[i + 1] >= 0)
      best = fmaxf(best, (row.wind[i] + row.wind[i + 1]) * 0.5f);
  return best;
}
