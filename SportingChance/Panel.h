#pragma once
// Elecrow DIS08070H V3.0 factory LvglWidgets, 5091413. Arduino-ESP32 2.0.14.
class FrameLCD final : public lgfx::LGFX_Device {
public:
  lgfx::Bus_RGB rgb;
  lgfx::Panel_RGB panel;
  FrameLCD() {
    auto bus = rgb.config();
    bus.panel = &panel;
    const int8_t pins[16] = {15, 7, 6, 5, 4, 9, 46, 3, 8, 16, 1, 14, 21, 47, 48, 45};
    memcpy(bus.pin_data, pins, sizeof pins);
    bus.pin_henable = 41;
    bus.pin_vsync = 40;
    bus.pin_hsync = 39;
    bus.pin_pclk = 0;
    bus.freq_write = 15000000;
    bus.hsync_polarity = 0;
    bus.hsync_front_porch = 40;
    bus.hsync_pulse_width = 48;
    bus.hsync_back_porch = 40;
    bus.vsync_polarity = 0;
    bus.vsync_front_porch = 1;
    bus.vsync_pulse_width = 31;
    bus.vsync_back_porch = 13;
    bus.pclk_active_neg = 1;
    bus.de_idle_high = 0;
    bus.pclk_idle_high = 0;
    rgb.config(bus);
    auto cfg = panel.config();
    cfg.memory_width = 800;
    cfg.memory_height = 480;
    cfg.panel_width = 800;
    cfg.panel_height = 480;
    cfg.offset_x = 0;
    cfg.offset_y = 0;
    panel.config(cfg);
    panel.setBus(&rgb);
    setPanel(&panel);
  }
};
FrameLCD lcd;
PCA9557 expander;
TAMC_GT911 digitizer(19, 20, -1, -1, 800, 480);
static lv_disp_draw_buf_t drawBuffer;
static lv_color_t rows[800 * 480 / 10];
static lv_disp_drv_t driver;
static lv_indev_drv_t input;
lv_disp_t *display;
lv_obj_t *dashboard;
struct PointXY {
  int x, y;
};
QueueHandle_t touches;
bool touchPresent = false;
void flushPanel(lv_disp_drv_t *d, const lv_area_t *area, lv_color_t *pixels) {
  uint32_t w = area->x2 - area->x1 + 1;
  uint32_t h = area->y2 - area->y1 + 1;
  lcd.pushImageDMA(area->x1, area->y1, w, h, (lgfx::rgb565_t *)&pixels->full);
  lv_disp_flush_ready(d);
}
void readPointer(lv_indev_drv_t *, lv_indev_data_t *data) {
  if (touchPresent)
    digitizer.read();
  if (touchPresent && digitizer.isTouched) {
    int x = map(digitizer.points[0].x, 800, 0, 0, lcd.width() - 1);
    int y = map(digitizer.points[0].y, 480, 0, 0, lcd.height() - 1);
    data->point.x = settings.flip ? 799 - x : x;
    data->point.y = settings.flip ? 479 - y : y;
    data->state = LV_INDEV_STATE_PR;
  } else
    data->state = LV_INDEV_STATE_REL;
  delay(15);
}
void pressed(lv_event_t *event) {
  lv_point_t pt;
  lv_indev_get_point(lv_event_get_indev(event), &pt);
  PointXY p{pt.x, pt.y};
  if (p.x >= 0 && p.x < 800 && p.y >= 0 && p.y < 480)
    xQueueSend(touches, &p, 0);
}
bool tap(int &x, int &y) {
  lv_timer_handler();
  PointXY pt;
  if (!xQueueReceive(touches, &pt, 0))
    return false;
  x = pt.x;
  y = pt.y;
  return true;
}
void registerDisplay() {
  static_assert(sizeof(lv_color_t) == 2 && !LV_COLOR_16_SWAP, "Use factory RGB565 lv_conf.h");
  lv_disp_draw_buf_init(&drawBuffer, rows, nullptr, lcd.width() * lcd.height() / 10);
  lv_disp_drv_init(&driver);
  driver.hor_res = lcd.width();
  driver.ver_res = lcd.height();
  driver.flush_cb = flushPanel;
  driver.draw_buf = &drawBuffer;
  display = lv_disp_drv_register(&driver);
  lv_indev_drv_init(&input);
  input.type = LV_INDEV_TYPE_POINTER;
  input.read_cb = readPointer;
  lv_indev_drv_register(&input);
}

void panelInit() {
  pinMode(38, OUTPUT);
  digitalWrite(38, LOW);
  pinMode(2, OUTPUT);
  digitalWrite(2, LOW);
  delay(500);
  digitalWrite(2, HIGH);
  if (!lcd.begin())
    abort();
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextSize(2);
  delay(200);
  Wire.begin(19, 20);
  expander.reset();
  expander.setMode(IO_OUTPUT);
  expander.setState(IO0, IO_LOW);
  expander.setState(IO1, IO_LOW);
  delay(20);
  expander.setState(IO0, IO_HIGH);
  delay(100);
  expander.setMode(IO1, IO_INPUT);
  lv_init();
  Wire.begin(19, 20);
  digitizer.begin();
  digitizer.setRotation(ROTATION_NORMAL);
  touchPresent = true;
  touches = xQueueCreate(8, sizeof(PointXY));
  if (!touches)
    abort();
  registerDisplay();
  ledcSetup(1, 300, 8);
  ledcAttachPin(2, 1);
  ledcWrite(1, 255);
  Serial.println("Elecrow V3 factory / 15 MHz / LVGL 8 / 48 rows");
}
