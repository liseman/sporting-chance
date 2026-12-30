#pragma once
#include "Phone.h"
WebServer *phone = nullptr;
String pairing;
uint32_t opened;
void stopPhone() {
  if (phone) {
    phone->stop();
    delete phone;
    phone = nullptr;
    pairing = "";
  }
}
void startPhone() {
  stopPhone();
  if (!WiFi.isConnected())
    return;
  pairing = String(10000000 + esp_random() % 90000000);
  phone = new WebServer(80);
  phone->on("/", HTTP_GET, [] { phone->send_P(200, "text/html", formHTML); });
  phone->on("/wind", HTTP_POST, [] {
    auto &s = *phone;
    if (s.arg("pin") != pairing) {
      s.send(403, "text/plain", "Check the PIN on the display.");
      return;
    }
    int src = s.arg("source").toInt(), delta = s.arg("day").toInt();
    int64_t now = time(nullptr);
    if (now < 1700000000 || src < 1 || src > 2 || delta < 0 || delta > 6) {
      s.send(400, "text/plain", "Wait for clock sync and select a valid day.");
      return;
    }
    int day = localDay(now) + delta;
    auto &r = manual.data[src - 1][day % 7];
    if (s.arg("remove") == "1") {
      r = {};
      if (src == 2)
        localHours[day % 7] = HourRow{};
    } else if (src == 2 && s.arg("hours").length()) {
      HourRow row;
      row.day = day;
      row.issued = now;
      int h = s.arg("start").toInt();
      String values = s.arg("hours");
      const char *at = values.c_str();
      int n = 0;
      while (*at) {
        if (isspace(*at) || *at == ',') {
          at++;
          continue;
        }
        char *end = nullptr;
        float v = strtof(at, &end);
        if (end == at || h < 0 || h > 23 || !isfinite(v) || v < 0 || v > 120 ||
            (*end && !isspace(*end) && *end != ',')) {
          s.send(400, "text/plain", "Use consecutive hourly wind speeds in knots within one day.");
          return;
        }
        row.wind[h++] = v;
        n++;
        at = end;
      }
      if (n < 2) {
        s.send(400, "text/plain", "Provide at least two hourly values.");
        return;
      }
      localHours[day % 7] = row;
      r = {};
    } else {
      String str = s.arg("knots");
      char *end = nullptr;
      float v = strtof(str.c_str(), &end);
      if (!str.length() || *end || !isfinite(v) || v < 0 || v > 120) {
        s.send(400, "text/plain", "Check wind speed.");
        return;
      }
      r = {day, src, now, v};
      if (src == 2)
        localHours[day % 7] = HourRow{};
    }
    if (src == 2)
      pref.putBytes("hours", localHours, sizeof localHours);
    pref.putBytes("wind", &manual, sizeof manual);
    s.send(200, "text/html",
           "<meta name=viewport content='width=device-width'><h2>Saved</h2>Close settings on the "
           "frame. <a href='/'>Import another day</a>");
  });
  phone->begin();
  opened = millis();
}
