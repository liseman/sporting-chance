#pragma once
#include <cmath>
#include <stdint.h>
enum Mode { FISH, BIKE, KITE, STORM, UNKNOWN };
inline Mode pick(float k, bool warning, int low = 6, int high = 14) {
  if (warning)
    return STORM;
  if (!std::isfinite(k) || k < 0)
    return UNKNOWN;
  return k < low ? FISH : k > high ? KITE : BIKE;
}
inline bool thunder(int c) { return c == 95 || c == 96 || c == 99; }
constexpr int OFFSET = 7 * 3600, DAYS = 7;
inline long localDay(int64_t utc) { return (utc - OFFSET) / 86400; }
struct Day {
  float knots = -1, gust = -1, wave = -1, period = -1, water = -1, rain = -1;
  int hour = -1, storm = -1, clarity = -1;
};
#include "Outlook.h"
struct Week {
  Outlook extra[DAYS];
  long day = 0;
  int64_t fetched = 0;
  Day d[DAYS];
};
inline Day forecast(const float *w, const float *g, const int *code, const float *rain,
                    const float *wave, const float *period, const float *temp, int start,
                    int nowHour, int first = 8, int last = 18) {
  Day r;
  for (int h = 0; h < 24; h++) {
    int i = start + h;
    if (h >= nowHour && thunder(code[i]) && r.storm < 0)
      r.storm = h;
    if (h < first || h > last - 2 || w[i] < 0 || w[i + 1] < 0)
      continue;
    float speed = (w[i] + w[i + 1]) * .5f;
    if (speed > r.knots) {
      r.knots = speed;
      r.hour = h;
      r.gust = fmaxf(g[i], g[i + 1]);
    }
  }
  // Dive conditions at 09:00. Clarity is a relative exposure proxy only.
  int j = start + 9;
  r.wave = wave[j];
  r.period = period[j];
  r.water = temp[j];
  float maxSea = 0, maxWind = 0, sum = 0;
  bool valid = true;
  for (int i = j - 48; i < j; i++) {
    if (wave[i] < 0 || rain[i] < 0 || w[i] < 0)
      valid = false;
    maxSea = fmaxf(maxSea, wave[i]);
    sum += fmaxf(0, rain[i]);
    if (i >= j - 24)
      maxWind = fmaxf(maxWind, w[i]);
  }
  if (valid) {
    r.rain = sum;
    r.clarity = (maxSea > 1.2f || maxWind > 20 || sum > 10) ? 0
                : (maxSea > .6f || maxWind > 12 || sum > 2) ? 1
                                                            : 2;
  }
  return r;
}
