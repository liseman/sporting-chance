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
void panelInit() {
  pinMode(2, OUTPUT);
  digitalWrite(2, LOW);
  pinMode(38, OUTPUT);
  digitalWrite(38, LOW);
  Wire.begin(19, 20, 400000);
  if (probe(0x18)) {
    regWrite(0x18, 1, 0x08);
    regWrite(0x18, 3, 0xf2);
    delay(100);
    regWrite(0x18, 1, 0x0c);
    delay(100);
    regWrite(0x18, 1, 0x0d);
    delay(200);
  }
  pinMode(38, INPUT);
  touchAddr = probe(0x5d) ? 0x5d : probe(0x14) ? 0x14 : 0;
  Serial.printf("GT911 address %02x\n", touchAddr);
  esp_lcd_rgb_panel_config_t p = {};
  p.clk_src = LCD_CLK_SRC_DEFAULT;
  auto &t = p.timings;
  t.pclk_hz = 15000000;
  t.h_res = 800;
  t.v_res = 480;
  t.hsync_pulse_width = 48;
  t.hsync_back_porch = 40;
  t.hsync_front_porch = 40;
  t.vsync_pulse_width = 31;
  t.vsync_back_porch = 13;
  t.vsync_front_porch = 1;
  t.flags.pclk_active_neg = 1;
  p.data_width = 16;
  p.bits_per_pixel = 16;
  p.num_fbs = 1;
  p.bounce_buffer_size_px = 8000;
  p.flags.fb_in_psram = 1;
  p.hsync_gpio_num = 39;
  p.vsync_gpio_num = 40;
  p.de_gpio_num = 41;
  p.pclk_gpio_num = 0;
  p.disp_gpio_num = -1;
  const int pins[] = {15, 7, 6, 5, 4, 9, 46, 3, 8, 16, 1, 14, 21, 47, 48, 45};
  memcpy(p.data_gpio_nums, pins, sizeof pins);
  ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&p, &lcd));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(lcd));
  ESP_ERROR_CHECK(esp_lcd_panel_init(lcd));
  digitalWrite(2, HIGH);
}
bool tap(int &x, int &y) {
  static bool held = false;
  if (!touchAddr)
    return false;
  Wire.beginTransmission(touchAddr);
  Wire.write(0x81);
  Wire.write(0x4e);
  if (Wire.endTransmission(false) || Wire.requestFrom(touchAddr, (size_t)6) != 6)
    return false;
  uint8_t b[6];
  Wire.readBytes(b, 6);
  if (!(b[0] & 128))
    return false;
  regWrite(touchAddr, 0x814e, 0);
  if (!(b[0] & 15)) {
    held = false;
    return false;
  }
  if (held)
    return false;
  held = true;
  x = b[2] + 256 * b[3];
  y = b[4] + 256 * b[5];
  return x < 800 && y < 480;
}
