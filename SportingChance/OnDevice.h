#pragma once
// Blocking setup screens run before forecast and media tasks start.
void setupTap(int &x, int &y) {
  for (;;) {
    if (tap(x, y))
      return;
    if (Serial.available()) {
      char ch = Serial.read();
      if (ch == 'w' || ch == 'W') {
        pref.putBool("usePhone", true);
        ESP.restart();
      }
    }
    delay(10);
  }
}
void notice(String text) {
  paint([&] {
    screen->fillScreen(navy);
    label(400, 225, text, 1, colors[0]);
  });
}
bool enterText(const String &title, String &value, unsigned limit, bool secret = false) {
  const char *keys[3][4] = {{"1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm._@"},
                            {"1234567890", "QWERTYUIOP", "ASDFGHJKL-", "ZXCVBNM._@"},
                            {"!@#$%^&*()", "-_=+[]{}|~", ":;/?,.<>\x27\x22",
                             "\x5c\x60"
                             "12345678"}};
  String text = value;
  bool hidden = secret;
  int layer = 0;
  for (;;) {
    paint([&] {
      screen->fillScreen(navy);
      label(320, 32, title);
      button(656, 4, 136, secret ? (hidden ? "Show" : "Hide") : "Clear");
      String snippet = text.substring(text.length() > 27 ? text.length() - 27 : 0);
      if (hidden)
        for (unsigned i = 0; i < snippet.length(); i++)
          snippet.setCharAt(i, '*');
      label(375, 91, snippet + "_", 1, colors[0]);
      label(753, 91, String(text.length()), 1, dim);
      for (int r = 0; r < 4; r++)
        for (int c = 0; c < 10; c++)
          button(c * 80 + 3, 126 + 69 * r, 74, String(keys[layer][r][c]));
      const char *cmd[] = {
          "Cancel", layer == 1 ? "abc" : "ABC", layer == 2 ? "abc" : "#+=", "Space", "Delete",
          "Done"};
      for (int i = 0; i < 6; i++)
        button(133 * i + 3, 415, 126, cmd[i], i == 5 ? 0x036f : 0x1947);
    });
    int x, y;
    setupTap(x, y);
    if (y < 65 && x >= 650) {
      if (secret)
        hidden = !hidden;
      else
        text = "";
      continue;
    }
    if (y >= 126 && y < 402 && text.length() < limit) {
      text += keys[layer][(y - 126) / 69][x / 80];
      if (layer == 1)
        layer = 0;
    }
    if (y < 410)
      continue;
    switch (min(5, x / 133)) {
    case 0:
      return false;
    case 1:
      layer = layer == 1 ? 0 : 1;
      break;
    case 2:
      layer = layer == 2 ? 0 : 2;
      break;
    case 3:
      if (text.length() < limit)
        text += " ";
      break;
    case 4:
      if (text.length())
        text.remove(text.length() - 1);
      break;
    case 5:
      value = text;
      return true;
    }
  }
}
bool joinHome(String name, bool secured) {
  String pw;
  if (secured && !enterText("Password for " + name.substring(0, 19), pw, 63, true))
    return false;
  notice("Checking Wi-Fi connection...");
  WiFi.disconnect();
  delay(100);
  WiFi.begin(name.c_str(), pw.c_str());
  uint32_t started = millis();
  while (!WiFi.isConnected() && millis() - started < 16000)
    delay(100);
  if (!WiFi.isConnected()) {
    WiFi.disconnect();
    notice("Connection failed. Check the password.");
    delay(1900);
    return false;
  }
  pref.putString("ssid", name);
  pref.putString("pass", pw);
  notice("Connected. Starting forecast...");
  delay(700);
  ESP.restart();
  return true;
}
void extraSetup() {
  for (;;) {
    paint([&] {
      screen->fillScreen(navy);
      label(400, 45, "Optional sources", 1, white, true);
      button(90, 105, 620, "Tempest serial");
      button(90, 180, 620, "Media folder");
      button(90, 255, 620, "Email relay");
      button(90, 370, 620, "Back", 0x036f);
    });
    int x, y;
    setupTap(x, y);
    if (y >= 350)
      return;
    if (y < 100 || y > 320)
      continue;
    int id = (y - 100) / 75;
    const char *key[] = {"sensor", "feed", "relay"};
    String value = id == 2 ? "" : pref.getString(key[id], "");
    if (!enterText(id == 0   ? "ST- serial, empty for all"
                   : id == 1 ? "HTTPS folder, default or off"
                             : "Relay URL or off",
                   value,
                   id == 0   ? 32
                   : id == 1 ? 350
                             : 512,
                   id == 2))
      continue;
    value.trim();
    if (id == 2 && !value.length())
      continue;
    if (id == 1 && (value == "default" || !value.length()))
      pref.remove("feed");
    else if (id == 1 && value == "off")
      pref.putString("feed", "");
    else if (id == 2 && value == "off")
      pref.remove("relay");
    else if ((id == 1 && !value.startsWith("https://")) ||
             (id == 2 && (!value.startsWith("https://script.google.com/macros/s/") ||
                          value.indexOf("/exec?key=") < 0))) {
      notice("Check the HTTPS address");
      delay(1300);
      continue;
    } else {
      if (id == 1 && !value.endsWith("/"))
        value += "/";
      pref.putString(key[id], value);
    }
    notice("Saved");
    delay(600);
  }
}
void bootSetup(bool requested) {
  WiFi.persistent(false);
  if (pref.getBool("usePhone", false)) {
    pref.remove("usePhone");
    portal();
  }
  auto drawStartup = [] {
    screen->fillScreen(navy);
    label(400, 83, "Sporting Chance", 1, white, true);
    label(400, 180, "Elecrow V3    /    LVGL");
    label(400, 240,
          touchPresent ? String("Goodix GT911    /    0x5D")
                       : String("Touch controller not detected"),
          1, colors[0]);
    label(400, 325, "Tap to test touch and open setup");
    label(400, 394, "USB serial 115200    /    w for phone setup", 1, dim);
  };
  paint(drawStartup);
  uint32_t start = millis();
  while (millis() - start < 3000) {
    int x, y;
    if (tap(x, y)) {
      paint([&] {
        drawStartup();
        screen->fillCircle(x, y, 14, colors[0]);
      });
      requested = true;
      delay(450);
      break;
    }
    if (Serial.available() && Serial.read() == 'w')
      portal();
    delay(10);
  }
  if (ssid.length() && !requested)
    return;
  WiFi.mode(WIFI_STA);
  int n = 0, first = 0;
  bool scan = true;
  for (;;) {
    if (scan) {
      notice("Scanning 2.4 GHz Wi-Fi...");
      WiFi.scanDelete();
      n = max(0, (int)WiFi.scanNetworks());
      first = 0;
      scan = false;
      xQueueReset(touches);
    }
    paint([&] {
      screen->fillScreen(navy);
      label(226, 36, "Choose Wi-Fi", 1, colors[0], true);
      button(490, 8, 140, "Rescan");
      button(640, 8, 152, "Use phone");
      if (!n)
        label(400, 191, "No networks found. Use Other or Rescan.");
      for (int i = 0; i < 4 && i + first < n; i++) {
        int j = i + first;
        button(20, 83 + 70 * i, 760,
               WiFi.SSID(j).substring(0, 30) + "    " + String(WiFi.RSSI(j)) + " dBm");
      }
      const char *actions[] = {"Prev", "Next", "Other", "Sources", "Exit"};
      for (int i = 0; i < 5; i++)
        button(i * 160 + 5, 370, 150, actions[i]);
      label(400, 454, "No touch? Send w via USB serial for phone setup", 1, dim);
    });
    int x, y;
    setupTap(x, y);
    if (y < 74) {
      if (x >= 640) {
        WiFi.scanDelete();
        portal();
      } else if (x >= 485)
        scan = true;
      continue;
    }
    if (y >= 83 && y < 363) {
      int j = first + (y - 83) / 70;
      if (j < n)
        joinHome(WiFi.SSID(j), WiFi.encryptionType(j) != WIFI_AUTH_OPEN);
    } else if (y >= 370 && y < 435) {
      switch (x / 160) {
      case 0:
        first = max(0, first - 4);
        break;
      case 1:
        if (first + 4 < n)
          first += 4;
        break;
      case 2: {
        String name;
        if (enterText("Network name", name, 32) && name.length())
          joinHome(name, true);
        break;
      }
      case 3:
        extraSetup();
        break;
      case 4:
        if (ssid.length()) {
          WiFi.scanDelete();
          return;
        } else
          ESP.restart();
        break;
      }
    }
  }
}
