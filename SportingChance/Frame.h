#pragma once
#include "Details.h"
int offsetDay = 0;
bool detailsOpen = false, liveView = false;
uint32_t interacted = 0;
Mode modeFor(float speed, bool alarm) { return pick(speed, alarm, settings.low, settings.high); }
String speedText(float k) {
  if (k < 0)
    return "--";
  // Preserve the side of each threshold when rounding.
  if (k < settings.low)
    return String(min(settings.low - 1, (int)roundf(k)));
  if (k > settings.high)
    return String(max(settings.high + 1, (int)roundf(k)));
  return String((int)roundf(k));
}
String measure(float n, const char *suffix) { return n < 0 ? String("--") : String(n, 1) + suffix; }
void render() {
  int64_t now = time(nullptr);
  long day = localDay(now);
  int hour = (now - OFFSET) % 86400 / 3600;
  bool valid = now > 1700000000 && week.fetched > 0 && now - week.fetched < 10800;
  bool fresh = settings.tempest && observed && now - observed < 180;
  bool strike = settings.tempest && struck && now - struck < settings.hold * 60;
  auto get = [&](int d) {
    int i = day - week.day + d;
    Day a = valid && i >= 0 && i < DAYS ? week.d[i] : Day{};
    Reading r = bestReading(day + d, now);
    if (r.source) {
      a.knots = r.knots;
      a.hour = -1;
      a.gust = -1;
    }
    return a;
  };
  auto alarm = [&](int d, Day a) {
    return (!d && strike) || (settings.storm && a.storm >= (d ? 0 : hour));
  };
  auto name = [&](int d) -> String {
    return d == 0 ? "TODAY" : now < 1700000000 ? "--" : weekdays[(day + d + 4) % 7];
  };
  Day a = get(offsetDay);
  auto report = bestReading(day + offsetDay, now);
  bool current = !offsetDay && (liveView || (!valid && fresh && !report.source));
  float k = current ? (fresh ? live : -1) : a.knots;
  Mode m = modeFor(k, alarm(offsetDay, a));
  wanted = m;
  photo(m);
  auto accent = colors[m];
  if (detailsOpen) {
    screen->fillRoundRect(35, 18, 730, 300, 20, navy);
    String origin =
        report.source
            ? String(report.source == 1 ? "Mas Viento" : "iKitesurf")
            : (a.hour < 0 ? String("--")
                          : String("Open-Meteo   ") + a.hour + ":00 - " + (a.hour + 2) + ":00");
    int idx = day + offsetDay - week.day;
    static const Outlook empty;
    const auto &o = (valid && idx >= 0 && idx < DAYS) ? week.extra[idx] : empty;
    String title = current ? String("NOW   /   Tempest") : name(offsetDay) + "   /   " + origin;
    String reading = current
                         ? (fresh ? String((long)(now > observed ? now - observed : 0)) + " s ago"
                                  : String("No recent data"))
                         : "Gust   " + measure(a.gust, "");
    if (m == KITE) {
      auto row = kiteRow(day + offsetDay, now);
      label(384, 47, title + "    /    " + measure(k, ""));
      kiteChart(row ? row->wind : o.wind, row != nullptr, accent);
    } else if (m == BIKE || m == FISH) {
      label(387, 49, title);
      sunlight(o, m == FISH ? 108 : 132, accent);
      if (m == FISH) {
        tideTimes(o, accent);
        const char *vis[] = {"Poor", "Fair", "Good"};
        label(400, 288,
              "Wave  " + measure(a.wave, " m") + "    /    Water  " + measure(a.water, " C") +
                  "    /    Est. vis  " + (a.clarity < 0 ? "--" : vis[a.clarity]),
              1, dim);
      } else {
        label(240, 216, "Wind   " + measure(k, ""));
        label(552, 216, reading);
        if (o.rise >= 0 && o.set > o.rise)
          label(400, 274, "Daylight   " + localClock(o.set - o.rise), 1, accent);
      }
    } else {
      label(390, 53, title, 1, accent);
      label(209, 110, "Wind   " + measure(k, ""));
      if (current)
        label(575, 110,
              fresh ? String((long)(now > observed ? now - observed : 0)) + " s ago"
                    : String("No recent data"));
      else
        label(575, 110, "Gust   " + measure(a.gust, ""));
      label(209, 162, "Wave   " + measure(a.wave, " m"));
      label(575, 162, "Period   " + measure(a.period, " s"));
      label(209, 215, "Water   " + measure(a.water, " C"));
      const char *clarity[] = {"Poor", "Fair", "Good"};
      label(575, 215, String("Est. vis   ") + (a.clarity < 0 ? "--" : clarity[a.clarity]));
      String note = (!offsetDay && strike) ? "Tempest lightning"
                    : a.storm >= 0         ? "Thunder   " + String(a.storm) + ":00"
                                           : "09:00 sea   /   Open-Meteo";
      label(400, 275, note, 1, accent);
    }
  } else {
    if (m != UNKNOWN)
      shadeWind();
    int center = 155;
    dayCaption(center, 43, current ? "NOW" : name(offsetDay), accent);
    windNumber(center, 158, speedText(k), k >= 100 ? type90 : type136, k >= 100 ? 5 : 10, 240);
    icon(m, center, 282, 2);
    if (m == STORM) {
      screen->fillRoundRect(285, 260, 283, 50, 15, navy);
      label(426, 285, !offsetDay && strike ? "LIGHTNING" : "STORM  " + String(a.storm) + ":00", 1,
            accent);
    }
    if (m == UNKNOWN)
      label(466, 278,
            WiFi.status() != WL_CONNECTED ? "Wi-Fi offline"
            : current                     ? "No Tempest"
                                          : "Waiting for forecast");
    if (!offsetDay && fresh && !current) {
      screen->fillRoundRect(291, 18, 146, 48, 20, navy);
      dayCaption(333, 42, "NOW", white);
      windNumber(400, 42, speedText(live), type24, 2, 68);
    }
    if (offsetDay > 0) {
      screen->drawLine(12, 165, 24, 153, white);
      screen->drawLine(12, 165, 24, 177, white);
    }
    if (offsetDay < 6) {
      screen->drawLine(787, 165, 775, 153, white);
      screen->drawLine(787, 165, 775, 177, white);
    }
  }
  int menuX = 757;
  screen->fillCircle(menuX, 41, 26, navy);
  for (int i = -1; i <= 1; i++)
    screen->fillCircle(menuX + i * 11, 41, 3, white);
  int first = constrain(offsetDay + 1, 1, 3);
  for (int j = 0; j < 4; j++) {
    int d = first + j, x = 100 + j * 200;
    Day f = get(d);
    Mode fm = modeFor(f.knots, alarm(d, f));
    screen->fillRect(x - 96, 336, 192, 4, colors[fm]);
    dayCaption(x, 374, name(d), colors[fm]);
    windNumber(x - 37, 431, speedText(f.knots), type42, 4, 95);
    icon(fm, x + 40, 432);
  }
  show();
}
void setup() {
  Serial.begin(115200);
  loadOptions();
  if (!psramFound()) {
    Serial.println("Enable OPI PSRAM");
    while (true)
      delay(1000);
  }
  panelInit();
  screen = new GFXcanvas16(800, 480);
  screen->setTextWrap(false);
  if (!screen->getBuffer())
    abort();
  ledcAttach(2, 5000, 8);
  brightness(settings.brightness);
  bool setupRequested = pref.getBool("setup", false);
  if (setupRequested)
    pref.remove("setup");
  bootSetup(setupRequested);
  feed = pref.getString("feed", DEFAULT_FEED);
  station = pref.getString("sensor", "");
  relay = pref.getString("relay", "");
  if (pref.getBytesLength("wind") == sizeof manual)
    pref.getBytes("wind", &manual, sizeof manual);
  if (pref.getBytesLength("hours") == sizeof localHours)
    pref.getBytes("hours", localHours, sizeof localHours);
  inbox = xQueueCreate(1, sizeof(RelayPacket));
  forecasts = xQueueCreate(1, sizeof(Week));
  images = xQueueCreate(1, sizeof(PhotoFile));
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid.c_str(), pass.c_str());
  configTime(0, 0, "pool.ntp.org", "time.cloudflare.com", "time.google.com");
  liveView = settings.now;
  xTaskCreatePinnedToCore(network, "forecast", 16384, nullptr, 1, nullptr, 0);
}
void loop() {
  static uint32_t lastFrame = 0, lastRetry = 0;
  static bool dirty = true;
  uint32_t tick = millis();
  if (WiFi.status() != WL_CONNECTED && tick - lastRetry > 30000) {
    WiFi.reconnect();
    lastRetry = tick;
  }
  if (Serial.available()) {
    int command = Serial.read();
    if (command == 'w' || command == 'W') {
      pref.putBool("usePhone", true);
      ESP.restart();
    }
    if (command == 's' || command == 'S') {
      pref.putBool("setup", true);
      ESP.restart();
    }
  }
  if (phone) {
    phone->handleClient();
    if (millis() - opened > 300000) {
      stopPhone();
      page = 0;
      menu();
    }
  }
  if (xQueueReceive(inbox, &received, 0)) {
    remote = received.daily;
    dirty = true;
  }
  auto prevObservation = observed, prevStrike = struck;
  if (settings.tempest)
    listenTempest();
  if (observed != prevObservation || struck != prevStrike)
    dirty = true;
  if (xQueueReceive(forecasts, &week, 0))
    dirty = true;
  int x, y;
  if (tap(x, y)) {

    interacted = tick;
    dirty = true;
    if (page >= 0)
      menuTap(x, y);
    else if ((x >= 700 || x <= 65) && y < 90) {
      pending = settings;
      page = 0;
      menu();
    } else if (y >= 336) {
      offsetDay = constrain(offsetDay + 1, 1, 3) + x / 200;
      detailsOpen = false;
      liveView = false;
    } else if (x < 83 || x >= 717) {
      offsetDay = constrain(offsetDay + (x < 83 ? -1 : 1), 0, 6);
      liveView = false;
      detailsOpen = false;
    } else if (y < 90) {
      liveView = offsetDay ? false : !liveView;
      offsetDay = 0;
      detailsOpen = false;
    } else
      detailsOpen = !detailsOpen;
  }
  if (page < 0) {
    if (tick - interacted > settings.timeout * 1000UL &&
        (detailsOpen || offsetDay || liveView != settings.now)) {
      detailsOpen = false;
      offsetDay = 0;
      liveView = settings.now;
      dirty = true;
    }
    static int64_t lastMinute = -1;
    static bool lastFresh = false, connected = false;
    int64_t utc = time(nullptr);
    bool fresh = observed && utc - observed < 180;
    bool online = WiFi.status() == WL_CONNECTED;
    if (dirty || uxQueueMessagesWaiting(images) || lastMinute != utc / 60 || lastFresh != fresh ||
        online != connected ||
        (detailsOpen && liveView && !offsetDay && tick - lastFrame >= 15000)) {
      lastMinute = utc / 60;
      lastFresh = fresh;
      connected = online;
      lastFrame = tick;
      render();
      dirty = false;
    }
  }
  delay(10);
}
