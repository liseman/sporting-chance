#pragma once
// Elecrow DIS08070H V3.0, Arduino course LVGL_Arduino7.0, revision 5091413.
// The vendor Bus_RGB implementation is required for VSYNC presentation.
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
    bus.freq_write = 24000000;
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
    panel.config(cfg);
    panel.setBus(&rgb);
    setPanel(&panel);
  }
};
FrameLCD lcd;
PCA9557 expander;
TAMC_GT911 digitizer(19, 20, -1, -1, 800, 480);
lv_display_t *display;
lv_obj_t *dashboard;
struct PointXY {
  int x, y;
};
QueueHandle_t touches;
bool touchPresent = false;
void flushPanel(lv_display_t *d, const lv_area_t *, uint8_t *pixels) {
  if (!lcd.rgb.presentFrameBuffer(pixels))
    Serial.println("LovyanGFX VSYNC frame switch timeout");
  lv_display_flush_ready(d);
}
void readPointer(lv_indev_t *, lv_indev_data_t *data) {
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
void panelInit() {
  Wire.begin(19, 20);
  expander.reset();
  expander.setMode(IO_OUTPUT);
  expander.setState(IO0, IO_LOW);
  expander.setState(IO1, IO_LOW);
  delay(20);
  expander.setState(IO0, IO_HIGH);
  delay(100);
  expander.setMode(IO1, IO_INPUT);
  pinMode(38, OUTPUT);
  digitalWrite(38, LOW);
  if (!lcd.begin()) {
    Serial.println("LCD init failed");
    abort();
  }
  delay(200);
  lv_init();
  lv_tick_set_cb(millis);
  delay(100);
  Wire.begin(19, 20);
  Wire.beginTransmission(GT911_ADDR1);
  touchPresent = Wire.endTransmission() == 0;
  if (touchPresent) {
    digitizer.begin();
    digitizer.setRotation(ROTATION_NORMAL);
  } else
    Serial.println("GT911 not responding at 0x5D");
  auto first = lcd.rgb.getFrameBuffer(0);
  auto second = lcd.rgb.getFrameBuffer(1);
  if (!first || !second || first == second)
    abort();
  display = lv_display_create(800, 480);
  lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(display, flushPanel);
  lv_display_set_buffers(display, first, second, 800 * 480 * sizeof(uint16_t),
                         LV_DISPLAY_RENDER_MODE_FULL);
  touches = xQueueCreate(8, sizeof(PointXY));
  if (!touches)
    abort();
  lv_indev_t *pointer = lv_indev_create();
  lv_indev_set_type(pointer, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(pointer, readPointer);
  pinMode(2, OUTPUT);
  digitalWrite(2, HIGH);
  dashboard = lv_display_get_screen_active(display);
  lv_obj_remove_style_all(dashboard);
  lv_obj_remove_style_all(lv_display_get_layer_bottom(display));
  lv_obj_remove_flag(dashboard, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(dashboard, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(dashboard, pressed, LV_EVENT_PRESSED, nullptr);
  Serial.println("Elecrow V3 / LovyanGFX / LVGL full RGB565");
}
