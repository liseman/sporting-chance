#pragma once
esp_lcd_panel_handle_t lcd;
uint8_t touchAddr = 0;
bool probe(int a) {
  Wire.beginTransmission(a);
  return Wire.endTransmission() == 0;
}
void regWrite(int addr, int reg, int val) {
  Wire.beginTransmission(addr);
  if (reg > 255)
    Wire.write(reg >> 8);
  Wire.write(reg & 255);
  Wire.write(val);
  Wire.endTransmission();
}
struct PointXY {
  uint16_t x, y;
};
QueueHandle_t touches;
bool expander = false;
char product[5] = {};
bool gtRead(uint8_t addr, uint16_t reg, uint8_t *dst, int n) {
  Wire.beginTransmission(addr);
  Wire.write(uint8_t(reg >> 8));
  Wire.write(uint8_t(reg));
  if (Wire.endTransmission(true) != 0 || Wire.requestFrom(addr, (size_t)n) != n)
    return false;
  for (int i = 0; i < n; i++)
    dst[i] = Wire.read();
  return true;
}
bool findTouch() {
  touchAddr = 0;
  for (uint8_t a : {0x5d, 0x14}) {
    uint8_t id[4] = {};
    if (!probe(a) || !gtRead(a, 0x8140, id, 4) || id[0] != '9')
      continue;
    touchAddr = a;
    memcpy(product, id, 4);
    Serial.printf("Goodix %s at 0x%02x\n", product, a);
    regWrite(a, 0x814e, 0);
    return true;
  }
  Serial.println("No Goodix product ID on 0x5D or 0x14");
  return false;
}
// On DIS08070H V3.0 P0 is TP_RST and P1 selects the Goodix address.
void resetTouch(bool high = false) {
  if (!expander)
    return;
  uint8_t levels = high ? 2 : 0;
  regWrite(0x18, 1, levels);
  regWrite(0x18, 3, 0);
  delay(25);
  regWrite(0x18, 1, levels | 1);
  delay(110);
  regWrite(0x18, 3, 2);
  delay(100);
}
void touchWorker(void *) {
  bool held = false;
  uint32_t seen = 0;
  int failed = 0;
  bool alt = false;
  for (;;) {
    delay(10);
    uint8_t b[9] = {};
    if (!touchAddr || !gtRead(touchAddr, 0x814e, b, 9)) {
      if (++failed >= 12) {
        failed = 0;
        held = false;
        delay(300);
        if (!findTouch()) {
          resetTouch(alt);
          alt = !alt;
          findTouch();
        }
      }
      continue;
    }
    failed = 0;
    if (!(b[0] & 128)) {
      if (millis() - seen > 250)
        held = false;
      continue;
    }
    regWrite(touchAddr, 0x814e, 0);
    if (!(b[0] & 15)) {
      held = false;
      continue;
    }
    seen = millis();
    if (held || (b[0] & 15) > 5)
      continue;
    int x = b[2] + 256 * b[3], y = b[4] + 256 * b[5];
    if (x > 800 || y > 480)
      continue;
    held = true;
    PointXY p{(uint16_t)min(x, 799), (uint16_t)min(y, 479)};
    xQueueSend(touches, &p, 0);
  }
}
bool tap(int &x, int &y) {
  PointXY p;
  if (!xQueueReceive(touches, &p, 0))
    return false;
  x = settings.flip ? 799 - p.x : p.x;
  y = settings.flip ? 479 - p.y : p.y;
  return true;
}
// Keep the timing preference separate to retain existing Options across upgrades.
constexpr uint8_t panelMHz[] = {13, 16, 18, 20, 24};
// Elecrow V3.0 course example and bundled LovyanGFX Bus_RGB.cpp, revision 5091413.
constexpr int defaultClock = 4;
void *rgbFrames[2] = {};
static_assert(panelMHz[defaultClock] == 24, "Default LCD pixel clock must be 24 MHz");
// Ignore saved experimental timings on first use, retain them for rollback.
constexpr char clockKey[] = "ecClockIdx";
int savedClock = defaultClock, previewClock = defaultClock;
volatile uint32_t scans = 0;
bool IRAM_ATTR scanComplete(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *,
                            void *) {
  scans = scans + 1;
  return false;
}
void setPanelClock(int index) {
  if (index < 0 || index >= int(sizeof panelMHz) || index == previewClock)
    return;
  if (esp_lcd_rgb_panel_set_pclk(lcd, panelMHz[index] * 1000000UL) == ESP_OK)
    previewClock = index;
}
void savePanelClock() {
  if (savedClock != previewClock)
    pref.putUChar(clockKey, previewClock);
}
void panelInit() {
  pinMode(2, OUTPUT);
  digitalWrite(2, LOW);
  Wire.begin(19, 20, 100000);
  Wire.setTimeOut(35);
  expander = probe(0x18);
  Serial.printf("V3.0 PCA9557 at 0x18: %s\n", expander ? "yes" : "no");
  resetTouch();
  pinMode(38, OUTPUT);
  digitalWrite(38, LOW);
  esp_lcd_rgb_panel_config_t p = {};
  p.clk_src = LCD_CLK_SRC_PLL160M;
  auto &t = p.timings;
  savedClock = pref.getUChar(clockKey, defaultClock);
  if (savedClock >= int(sizeof panelMHz))
    savedClock = defaultClock;
  previewClock = savedClock;
  t.pclk_hz = panelMHz[savedClock] * 1000000UL;
  Serial.printf("Elecrow V3 RGB, %d MHz\n", panelMHz[savedClock]);
  t.h_res = 800;
  t.v_res = 480;
  t.hsync_pulse_width = 48;
  t.hsync_back_porch = 40;
  t.hsync_front_porch = 40;
  t.vsync_pulse_width = 31;
  t.vsync_back_porch = 13;
  t.vsync_front_porch = 1;
  t.flags.hsync_idle_low = 0;
  t.flags.vsync_idle_low = 0;
  t.flags.de_idle_high = 0;
  t.flags.pclk_active_neg = 1;
  t.flags.pclk_idle_high = 0;
  p.data_width = 16;
  p.bits_per_pixel = 16;
  p.num_fbs = 2;
  p.bounce_buffer_size_px = 800 * 10;
  p.dma_burst_size = 64;
  p.flags.fb_in_psram = 1;
  p.hsync_gpio_num = 39;
  p.vsync_gpio_num = 40;
  p.de_gpio_num = 41;
  p.pclk_gpio_num = 0;
  p.disp_gpio_num = -1;
  const int pins[] = {15, 7, 6, 5, 4, 9, 46, 3, 8, 16, 1, 14, 21, 47, 48, 45};
  memcpy(p.data_gpio_nums, pins, sizeof pins);
  ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&p, &lcd));
  esp_lcd_rgb_panel_event_callbacks_t callbacks = {};
  callbacks.on_vsync = scanComplete;
  ESP_ERROR_CHECK(esp_lcd_rgb_panel_register_event_callbacks(lcd, &callbacks, nullptr));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(lcd));
  ESP_ERROR_CHECK(esp_lcd_panel_init(lcd));
  ESP_ERROR_CHECK(esp_lcd_rgb_panel_get_frame_buffer(lcd, 2, &rgbFrames[0], &rgbFrames[1]));
  for (void *frame : rgbFrames)
    memset(frame, 0, 800 * 480 * sizeof(uint16_t));
  delay(200);
  if (!findTouch()) {
    resetTouch(true);
    findTouch();
  }
  touches = xQueueCreate(8, sizeof(PointXY));
  xTaskCreatePinnedToCore(touchWorker, "GT911", 4096, nullptr, 3, nullptr, 1);
}
