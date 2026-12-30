#pragma once
#include <atomic>
Preferences pref;
struct Options {
  int fixed = 0, brightness = 100, rotate = 180, timeout = 30;
  int low = 6, high = 14, first = 8, last = 18;
  int radius = 40, hold = 30, storm = 1, tempest = 1;
  int flip = 0, now = 0;
} settings;
String ssid, pass;
void loadOptions() {
  pref.begin("sporting", false);
  if (pref.getBytesLength("opts") == sizeof(settings))
    pref.getBytes("opts", &settings, sizeof(settings));
  if (!pref.getBool("photoOnly", false)) {
    settings.fixed = 0;
    pref.putBytes("opts", &settings, sizeof settings);
    pref.putBool("photoOnly", true);
  }
  // First run of the V3 driver uses the example's steady HIGH backlight.
  if (!pref.getBool("ecBacklight", false)) {
    settings.brightness = 100;
    if (pref.putBytes("opts", &settings, sizeof settings) == sizeof settings)
      pref.putBool("ecBacklight", true);
  }
  ssid = pref.getString("ssid", "");
  pass = pref.getString("pass", "");
}
