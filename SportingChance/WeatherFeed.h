#pragma once
#include "Logic.h"
#include <WiFiUdp.h>
constexpr char DEFAULT_FEED[] =
    "https://raw.githubusercontent.com/liseman/sporting-chance/main/media/";
String feed, station, relay;
WiFiUDP udp;
Week week;
QueueHandle_t forecasts, images;
struct PhotoFile {
  uint8_t *data;
  int size;
  int mode;
};
int64_t observed = 0, struck = 0;
float live = -1;
void listenTempest() {
  static bool bound = false;
  if (WiFi.status() != WL_CONNECTED) {
    if (bound)
      udp.stop();
    bound = false;
    return;
  }
  if (!bound)
    bound = udp.begin(50222);
  for (int count = 0; count < 8 && udp.parsePacket(); count++) {
    char buf[1200];
    int n = udp.read(buf, sizeof buf);
    udp.flush();
    JsonDocument d;
    if (n <= 0 || deserializeJson(d, buf, n))
      continue;
    if (station.length() && station != (d["serial_number"] | ""))
      continue;
    int64_t now = time(nullptr);
    if (d["type"] == "obs_st") {
      auto a = d["obs"][0].as<JsonArray>();
      int64_t t = a[0].as<int64_t>();
      if (t <= observed || t < now - 180 || t > now + 60)
        continue;
      if (a[2].is<float>() && a[2].as<float>() >= 0) {
        live = a[2].as<float>() * 1.94384449f;
        observed = t;
      }
      if (a[15].as<int>() > 0 && a[14].is<float>() && a[14].as<float>() <= settings.radius)
        struck = t;
    } else if (d["type"] == "evt_strike") {
      int64_t t = d["evt"][0].as<int64_t>();
      if (t > struck && t <= now + 60 && t > now - 1800 && d["evt"][1].is<float>() &&
          d["evt"][1].as<float>() <= settings.radius)
        struck = t;
    }
  }
}
struct Sink {
  uint8_t *p;
  int max, n;
  bool bad;
};
esp_err_t onHttp(esp_http_client_event_t *e) {
  if (e->event_id == HTTP_EVENT_ON_DATA && esp_http_client_get_status_code(e->client) == 200) {
    auto &s = *static_cast<Sink *>(e->user_data);
    if (e->data_len > s.max - s.n) {
      s.bad = true;
      return ESP_FAIL;
    }
    memcpy(s.p + s.n, e->data, e->data_len);
    s.n += e->data_len;
  }
  return ESP_OK;
}
int getData(String url, uint8_t *dst, int limit) {
  if (!dst || !url.startsWith("https://"))
    return 0;
  Sink sink{dst, limit, 0, false};
  esp_http_client_config_t cfg = {};
  cfg.url = url.c_str();
  cfg.crt_bundle_attach = esp_crt_bundle_attach;
  cfg.timeout_ms = 12000;
  cfg.user_data = &sink;
  cfg.event_handler = onHttp;
  cfg.disable_auto_redirect = !url.startsWith("https://script.google.com/macros/s/");
  cfg.max_redirection_count = 2;
  cfg.buffer_size = 4096;
  auto client = esp_http_client_init(&cfg);
  if (!client)
    return 0;
  bool ok = esp_http_client_perform(client) == ESP_OK &&
            esp_http_client_get_status_code(client) == 200 &&
            esp_http_client_is_complete_data_received(client) && !sink.bad;
  esp_http_client_cleanup(client);
  if (!ok)
    Serial.println("HTTPS request failed");
  return ok ? sink.n : 0;
}
class ExternalRAM : public ArduinoJson::Allocator {
public:
  void *allocate(size_t n) override { return ps_malloc(n); }
  void deallocate(void *p) override { free(p); }
  void *reallocate(void *p, size_t n) override { return ps_realloc(p, n); }
};
constexpr int HOURS = 24 * (DAYS + 2);
struct Series {
  float wind[HOURS], gust[HOURS], rain[HOURS], wave[HOURS], period[HOURS], water[HOURS];
  int code[HOURS];
  float height[HOURS + 24];
};
bool updateWeather() {
  const String q = "?latitude=24.05&longitude=-109.99&timezone=America%2FMazatlan&past_days=2&"
                   "timeformat=unixtime&hourly=";
  const String urls[] = {
      "https://api.open-meteo.com/v1/forecast" + q +
          "wind_speed_10m,wind_gusts_10m,weather_code,precipitation&wind_speed_unit=kn&forecast_"
          "days=7&daily=sunrise,sunset",
      "https://marine-api.open-meteo.com/v1/marine" + q +
          "wave_height,wave_period,sea_surface_temperature,sea_level_height_msl&forecast_days=8"};
  int64_t now = time(nullptr);
  static Week result;
  result = Week{};
  result.day = localDay(now);
  result.fetched = now;
  static Series s;
  auto buf = (uint8_t *)ps_malloc(48000);
  if (!buf)
    return false;
  bool weather = false;
  for (int m = 0; m < 2; m++) {
    int n = getData(urls[m], buf, 48000);
    ExternalRAM ram;
    JsonDocument d(&ram);
    bool valid = n && !deserializeJson(d, buf, n);
    auto h = d["hourly"].as<JsonObject>();
    valid = valid && h["time"].size() >= HOURS &&
            h["time"][0].as<int64_t>() == (result.day - 2) * 86400 + OFFSET;
    if (!m && (!valid || h["wind_speed_10m"].size() != HOURS || h["weather_code"].size() != HOURS))
      break;
    if (!m) {
      weather = true;
      for (int i = 0; i < DAYS; i++) {
        int64_t midnight = (result.day + i) * 86400LL + OFFSET;
        JsonObjectConst daily = d["daily"];
        result.extra[i].rise = solarMinute(daily["sunrise"][i + 2].as<int64_t>(), midnight);
        result.extra[i].set = solarMinute(daily["sunset"][i + 2].as<int64_t>(), midnight);
      }
    } else {
      for (int i = 0; i < HOURS + 24; i++) {
        JsonVariantConst value = h["sea_level_height_msl"][i];
        s.height[i] = valid && value.is<float>() ? value.as<float>() : NAN;
      }
    }
    for (int i = 0; i < HOURS; i++) {
      auto val = [&](const char *key) { return valid ? h[key][i] | -1.f : -1.f; };
      if (m) {
        s.wave[i] = val("wave_height");
        s.period[i] = val("wave_period");
        s.water[i] = val("sea_surface_temperature");
      } else {
        s.wind[i] = val("wind_speed_10m");
        s.gust[i] = val("wind_gusts_10m");
        s.code[i] = val("weather_code");
        s.rain[i] = val("precipitation");
      }
    }
  }
  free(buf);
  if (!weather)
    return false;
  for (int i = 0; i < DAYS; i++)
    result.d[i] = forecast(s.wind, s.gust, s.code, s.rain, s.wave, s.period, s.water, 48 + i * 24,
                           i ? 0 : (now - OFFSET) % 86400 / 3600, settings.first, settings.last);
  for (int i = 0; i < DAYS; i++) {
    int start = 48 + i * 24;
    memcpy(result.extra[i].wind, s.wind + start, sizeof result.extra[i].wind);
    tideTurns(result.extra[i], s.height, HOURS + 24, start);
  }
  xQueueOverwrite(forecasts, &result);
  return true;
}
#include "Sources.h"

std::atomic<int> wanted{UNKNOWN};
void network(void *) {
  int64_t due = 0, nextList = 0, nextPhoto = 0;
  int last = -1;
  ExternalRAM ram;
  JsonDocument list(&ram);
  uint32_t turn[4] = {esp_random(), esp_random(), esp_random(), esp_random()};
  while (true) {
    delay(250);
    int64_t now = time(nullptr);
    if (WiFi.status() != WL_CONNECTED || now < 1700000000)
      continue;
    if (relay.length() && now >= nextImport) {
      nextImport = now + 900;
      readRelay(now);
    }
    if (now >= due) {
      int64_t nextMidnight = (localDay(now) + 1) * 86400 + OFFSET;
      due = std::min<int64_t>(nextMidnight, now + (updateWeather() ? 1200 : 90));
    }
    if (!feed.length() || settings.fixed)
      continue;
    if (now >= nextList) {
      uint8_t *buf = (uint8_t *)ps_malloc(32768);
      int n = getData(feed + "photos.json", buf, 32768);
      JsonDocument fresh(&ram);
      bool ok = n && !deserializeJson(fresh, (const uint8_t *)buf, n) && fresh.is<JsonArray>() &&
                fresh.size() == 4;
      if (ok)
        list.set(fresh);
      free(buf);
      nextList = now + (ok ? 21600 : 600);
    }
    int m = wanted.load();
    if (m >= 4 || list.isNull() || (last == m && now < nextPhoto))
      continue;
    last = m;
    nextPhoto = now + settings.rotate;
    auto a = list[m].as<JsonArray>();
    if (!a.size())
      continue;
    String file = a[turn[m]++ % a.size()] | "";
    if (!file.endsWith(".jpg") || file.indexOf('/') >= 0 || file.indexOf("..") >= 0)
      continue;
    int limit = 240000;
    auto p = (uint8_t *)ps_malloc(limit);
    int n = getData(feed + file, p, limit);
    PhotoFile v{p, n, m};
    if (!n || xQueueSend(images, &v, 0) != pdTRUE)
      free(p);
  }
}
