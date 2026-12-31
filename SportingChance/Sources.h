#pragma once
// The local feed stores numbers only. No email text or account passwords.
struct Reading {
  int32_t day;
  int32_t source;
  int64_t issued;
  float knots;
};
struct Imports {
  Reading data[2][7];
};
Imports manual{}, remote{};
struct RelayPacket {
  Imports daily;
  HourRow hours[7];
};
RelayPacket received;
HourRow localHours[7];
const HourRow *kiteRow(long day, int64_t now) {
  if (day <= 0)
    return nullptr;
  int i = day % 7;
  if (localHours[i].fresh(day, now))
    return &localHours[i];
  if (received.hours[i].fresh(day, now))
    return &received.hours[i];
  return nullptr;
}
QueueHandle_t inbox;
int64_t nextImport = 0;
bool applicable(const Reading &r, long day, int64_t now) {
  return r.day == day && r.issued > now - 18 * 3600 && r.issued <= now + 60 && r.knots >= 0 &&
         r.knots <= 120 && (r.source == 1 || r.source == 2);
}
Reading bestReading(long day, int64_t now) {
  if (day <= 0)
    return {};
  for (int s = 0; s < 2; s++) {
    for (auto bank : {&manual, &remote}) {
      auto r = bank->data[s][day % 7];
      if (applicable(r, day, now))
        return r;
    }
  }
  auto h = kiteRow(day, now);
  if (h) {
    float k = bestPair(*h, settings.first, settings.last);
    if (k >= 0)
      return {(int32_t)day, 2, h->issued, k};
  }
  return {};
}
void readRelay(int64_t now) {
  uint8_t *buf = (uint8_t *)ps_malloc(8192);
  int n = getData(relay, buf, 8192);
  JsonDocument doc;
  if (n && !deserializeJson(doc, buf, n) && doc["rows"].is<JsonArray>()) {
    RelayPacket got{};
    for (JsonObject o : doc["hourly"].as<JsonArray>()) {
      int day = o["day"] | 0;
      HourRow row;
      row.day = day;
      row.issued = o["issued"].as<int64_t>();
      if (day < localDay(now) || day > localDay(now) + 6 || !row.fresh(day, now) ||
          o["wind"].size() != 24)
        continue;
      int count = 0;
      for (int h = 0; h < 24; h++) {
        JsonVariantConst v = o["wind"][h];
        if (v.is<float>() && v.as<float>() >= 0 && v.as<float>() <= 120) {
          row.wind[h] = v.as<float>();
          count++;
        }
      }
      if (count >= 2 && got.hours[day % 7].issued < row.issued)
        got.hours[day % 7] = row;
    }
    for (JsonObject o : doc["rows"].as<JsonArray>()) {
      Reading r{o["day"] | 0, o["source"] | 0, o["issued"].as<int64_t>(), o["knots"] | -1.f};
      if (r.day < localDay(now) || r.day > localDay(now) + 6 || !applicable(r, r.day, now))
        continue;
      Reading &dest = got.daily.data[r.source - 1][r.day % 7];
      if (dest.issued < r.issued)
        dest = r;
    }
    xQueueOverwrite(inbox, &got);
  }
  free(buf);
}
