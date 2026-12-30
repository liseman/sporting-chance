#pragma once
const char *titles[] = {"DISPLAY", "FORECAST", "ALERTS", "DEVICE"};
struct Control {
  const char *name;
  int *value;
  int lo, hi, step;
  const char *off, *on;
};
Control controls[] = {{"Photos", &settings.fixed, 0, 1, 1, "Rotate", "Fixed"},
                      {"Brightness %", &settings.brightness, 10, 100, 5},
                      {"Rotate / sec", &settings.rotate, 30, 900, 30},
                      {"Home / sec", &settings.timeout, 10, 120, 10},
                      {"Fish below", &settings.low, 1, 20, 1},
                      {"Kite above", &settings.high, 5, 40, 1},
                      {"Start hour", &settings.first, 0, 21, 1},
                      {"End hour", &settings.last, 2, 24, 1},
                      {"Lightning km", &settings.radius, 5, 40, 5},
                      {"Hold minutes", &settings.hold, 30, 120, 5},
                      {"Forecast storms", &settings.storm, 0, 1, 1, "Off", "On"},
                      {"Local Tempest", &settings.tempest, 0, 1, 1, "Off", "On"},
                      {"Invert touch", &settings.flip, 0, 1, 1, "Off", "On"},
                      {"Home screen", &settings.now, 0, 1, 1, "Today", "Live"},
                      {"Wi-Fi / media", nullptr},
                      {"Restore defaults", nullptr}};
#include "ImportPage.h"
int page = -1;
Options pending;
void brightness(int percent) {
  static bool pwm = false;
  if (percent >= 100) {
    if (pwm)
      ledcDetach(2);
    pwm = false;
    pinMode(2, OUTPUT);
    digitalWrite(2, HIGH);
  } else {
    if (!pwm)
      pwm = ledcAttach(2, 5000, 8);
    if (pwm)
      ledcWrite(2, percent * 255 / 100);
  }
}
void button(int x, int y, int w, String text, uint16_t color = 0x21c9) {
  screen->fillRoundRect(x, y, w, 57, 13, color);
  label(x + w / 2, y + 28, text);
}
bool lcdTest = false;
void displayTest() {
  lcdTest = true;
  screen->fillScreen(navy);
  uint16_t tones[] = {0x0000, 0x2104, 0x4208, 0x8410, 0xffff, 0xf800, 0x07e0, 0x001f};
  for (int i = 0; i < 8; i++)
    screen->fillRect(i * 100, 80, 100, 320, tones[i]);
  label(400, 40, "LCD   /   " + String(panelMHz[previewClock]) + " MHz", 1, white);
  label(400, 441, "Tap to return");
  screen->drawRect(0, 0, 800, 480, white);
  screen->drawRect(4, 4, 792, 472, colors[0]);
  show();
}
void menu() {
  screen->fillScreen(navy);
  for (int i = 0; i < 4; i++)
    button(9 + i * 197, 10, 190, titles[i], page == i ? 0x0334 : 0x1947);
  if (page == 3) {
    label(400, 94,
          phone ? "Import wind    http://" + WiFi.localIP().toString() + "    PIN  " + pairing
                : String("Connect Wi-Fi for phone import"),
          1, colors[0]);
  }
  for (int i = 0; i < 4; i++) {
    auto &c = controls[page * 4 + i];
    int y = page == 3 ? 119 + i * 70 : page == 0 ? 78 + i * 65 : 82 + i * 79;
    if (!c.value) {
      button(50, y, 700, c.name);
      continue;
    }
    int v = *(int *)((char *)&pending + ((char *)c.value - (char *)&settings));
    label(192, y + 28, c.name);
    button(410, y, 75, "-");
    button(675, y, 75, "+");
    label(580, y + 28, c.off ? String(v ? c.on : c.off) : String(v), 1, colors[0]);
  }
  if (page == 0) {
    button(50, 338, 288, "Test display");
    button(410, 338, 75, "-");
    label(580, 366, String(panelMHz[previewClock]) + " MHz", 1, colors[0]);
    button(675, 338, 75, "+");
  }
  button(50, 410, 300, "Cancel");
  button(450, 410, 300, "Save", 0x036f);
  show();
}
void portal() {
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  WiFi.softAP("Sporting Chance", nullptr, 1, false, 1);
  WebServer server(80);
  bool done = false;
  server.on("/", HTTP_GET, [&]() {
    server.send(
        200, "text/html",
        R"HTML(<meta name=viewport content="width=device-width,initial-scale=1"><style>body{margin:8%;font:18px system-ui;background:#081324;color:white}input,button{width:100%;padding:12px;margin:8px 0 20px;border:0;border-radius:10px}button{background:turquoise}</style><h2>Sporting Chance</h2><p>Open setup Wi-Fi. Use only in a private place. Nearby devices could read the details you enter.</p><form method=post action=/save>2.4 GHz network (blank keeps current)<input name=s maxlength=32>Home Wi-Fi password<input type=password name=p maxlength=63>Tempest ST- serial (blank listens to all)<input name=t maxlength=32>Media folder URL (blank keeps current, default resets, off disables)<input name=f maxlength=350>Private email relay URL (optional, off removes)<input type=password name=r maxlength=512><button>Save and restart</button></form>)HTML");
  });
  server.on("/save", HTTP_POST, [&]() {
    String s = server.arg("s"), f = server.arg("f");
    f.trim();
    if (!s.length() && !ssid.length()) {
      server.send(400, "text/plain", "Enter your Wi-Fi name");
      return;
    }
    if (f.length() && f != "default" && f != "off" && !f.startsWith("https://")) {
      server.send(400, "text/plain", "Use HTTPS");
      return;
    }
    String r = server.arg("r");
    r.trim();
    if (r == "off")
      pref.remove("relay");
    else if (r.length()) {
      if (!r.startsWith("https://script.google.com/macros/s/") || r.indexOf("/exec?key=") < 0) {
        server.send(400, "text/plain", "Check relay URL");
        return;
      }
      pref.putString("relay", r);
    }
    if (s.length()) {
      pref.putString("ssid", s);
      pref.putString("pass", server.arg("p"));
    }
    if (f.length()) {
      if (f == "default")
        pref.remove("feed");
      else
        pref.putString("feed", f == "off" ? String("") : f + (f.endsWith("/") ? "" : "/"));
    }
    pref.putString("sensor", server.arg("t"));
    server.send(200, "text/plain", "Saved. Reconnect to your normal Wi-Fi.");
    done = true;
  });
  server.begin();
  screen->fillScreen(navy);
  label(400, 75, "Sporting Chance", 1, white, true);
  label(400, 160, "Join Wi-Fi    Sporting Chance");
  label(400, 220, "Open network    /    5 minutes", 1, colors[0]);
  label(400, 300, "Open    http://192.168.4.1");
  label(400, 410, "Tap to restart", 1, dim);
  show();
  uint32_t start = millis();
  while (!done && millis() - start < 300000UL) {
    int x, y;
    server.handleClient();
    if (tap(x, y) && millis() - start > 1000)
      break;
    delay(10);
  }
  delay(500);
  server.stop();
  WiFi.softAPdisconnect(true);
  if (!done && ssid.isEmpty() && millis() - start >= 300000UL) {
    screen->fillScreen(navy);
    label(400, 190, "Setup closed", 1, white, true);
    label(400, 280, "Tap for setup", 1, colors[0]);
    show();
    int x, y;
    while (!tap(x, y))
      delay(25);
  }
  ESP.restart();
}
void menuTap(int x, int y) {
  if (lcdTest) {
    lcdTest = false;
    menu();
    return;
  }
  if (page == 0 && y >= 338 && y < 402) {
    if (x >= 50 && x < 338) {
      displayTest();
      return;
    }
    if (x >= 410 && x < 485)
      setPanelClock(previewClock - 1);
    if (x >= 675 && x < 750)
      setPanelClock(previewClock + 1);
    menu();
    return;
  }
  if (y < 75) {
    stopPhone();
    page = min(3, x / 200);
    if (page == 3)
      startPhone();
  } else if (y >= 402) {
    if (x < 380) {
      page = -1;
      stopPhone();
      setPanelClock(savedClock);
      brightness(settings.brightness);
      return;
    }
    if (x > 420) {
      savePanelClock();
      pref.putBytes("opts", &pending, sizeof pending);
      ESP.restart();
    }
  } else {
    if (page == 3 && y < 119)
      return;
    int i = page * 4 + (page == 3   ? constrain((y - 119) / 70, 0, 3)
                        : page == 0 ? constrain((y - 78) / 65, 0, 3)
                                    : constrain((y - 82) / 79, 0, 3));
    auto &c = controls[i];
    if (i == 14) {
      savePanelClock();
      pref.putBytes("opts", &pending, sizeof pending);
      pref.putBool("setup", true);
      ESP.restart();
    } else if (i == 15) {
      pending = Options{};
      setPanelClock(defaultClock);
    } else if (c.value && x >= 400) {
      auto &v = *(int *)((char *)&pending + ((char *)c.value - (char *)&settings));
      v = constrain(v + (x < 540 ? -c.step : c.step), c.lo, c.hi);
      pending.low = min(pending.low, pending.high - 1);
      pending.first = min(pending.first, pending.last - 2);
    }
    brightness(pending.brightness);
  }
  menu();
}
