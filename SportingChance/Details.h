#pragma once
String localClock(int minute) {
  if (minute < 0 || minute >= 1440)
    return "--:--";
  char s[8];
  snprintf(s, sizeof s, "%02d:%02d", minute / 60, minute % 60);
  return String(s);
}
void sunlight(const Outlook &o, int y, uint16_t accent) {
  label(144, y, "Sunrise", 1, accent);
  label(291, y, localClock(o.rise), 1, white, true);
  label(494, y, "Sunset", 1, accent);
  label(641, y, localClock(o.set), 1, white, true);
}
void kiteChart(const float *wind, bool imported, uint16_t accent) {
  int top = 20, peak = -1;
  for (int i = 0; i < 24; i++)
    if (wind[i] >= 0 && (peak < 0 || wind[i] > wind[peak]))
      peak = i;
  if (peak < 0) {
    label(400, 184, "No hourly forecast", 1, dim);
    return;
  }
  top = max(top, 10 * int(ceilf(wind[peak] / 10)));
  label(202, 87, imported ? "iKitesurf" : "Open-Meteo", 1, accent);
  label(570, 87, "Peak  " + String(wind[peak], 1) + "   /   " + localClock(peak * 60));
  auto y = [&](float v) { return 260 - int(139 * v / top); };
  for (int n = 0; n <= 2; n++) {
    int v = top * n / 2;
    label(80, y(v), String(v), 1, dim);
    screen->drawFastHLine(110, y(v), 600, 0x222a);
  }
  for (int h = 0; h < 24; h++) {
    int x = 122 + h * 25;
    if (wind[h] >= 0) {
      int yy = y(wind[h]);
      screen->fillRoundRect(x - 8, yy, 16, max(2, 262 - yy), 3,
                            wind[h] > settings.high ? accent : 0x650f);
    }
    if (h % 3 == 0 || h == 23)
      label(x, 288, String(h), 1, dim);
  }
}
void tideTimes(const Outlook &o, uint16_t accent) {
  if (!o.complete) {
    label(400, 214, "Tide estimate unavailable", 1, dim);
    return;
  }
  if (!o.count) {
    label(400, 214, "No tide turns estimated", 1, dim);
    return;
  }
  label(400, 163, "Estimated tides", 1, dim);
  for (int i = 0; i < o.count; i++) {
    int x = 58 + (i * 2 + 1) * 684 / (2 * o.count);
    auto t = o.turns[i];
    label(x, 200, t.high ? "High" : "Low", 1, accent);
    label(x, 237, localClock(t.minute));
  }
}
