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
  return {};
}
void readRelay(int64_t now) {
  uint8_t *buf = (uint8_t *)ps_malloc(8192);
  int n = getData(relay, buf, 8192);
  JsonDocument doc;
  if (n && !deserializeJson(doc, buf, n) && doc["rows"].is<JsonArray>()) {
    Imports got{};
    for (JsonObject o : doc["rows"].as<JsonArray>()) {
      Reading r{o["day"] | 0, o["source"] | 0, o["issued"].as<int64_t>(), o["knots"] | -1.f};
      if (r.day < localDay(now) || r.day > localDay(now) + 6 || !applicable(r, r.day, now))
        continue;
      Reading &dest = got.data[r.source - 1][r.day % 7];
      if (dest.issued < r.issued)
        dest = r;
    }
    xQueueOverwrite(inbox, &got);
  }
  free(buf);
}
