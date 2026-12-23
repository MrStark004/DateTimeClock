#include <WiFi.h>
#include <time.h>
#include "lvgl.h"
#include "wifi_config.h"
#include "clock_screen.h"

// Use larger fonts if lv_conf.h enables them
#if LV_FONT_MONTSERRAT_28
  #define TEXT_FONT (&lv_font_montserrat_28)
#else
  #define TEXT_FONT LV_FONT_DEFAULT
#endif

// Big digits are drawn as seven segments, so no large font is needed
struct Digit { lv_obj_t *seg[7]; };
static Digit hh[2], mm[2], ss[2];
static lv_obj_t *day_label, *date_label, *ampm_label, *status_label;

static const uint8_t SEGMENTS[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};

static lv_obj_t *make_box(int x, int y, int w, int h, lv_color_t color)
{
  lv_obj_t *o = lv_obj_create(lv_scr_act());
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_color(o, color, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(o, 4, 0);
  return o;
}

static void make_digit(Digit &d, int x, int y, int w, int h, int t, lv_color_t c)
{
  int half = h / 2;
  const int r[7][4] = {
    {x + t,     y,                w - 2*t, t},          // a: top
    {x + w - t, y + t,            t,       half - t},   // b: upper right
    {x + w - t, y + half,         t,       half - t},   // c: lower right
    {x + t,     y + h - t,        w - 2*t, t},          // d: bottom
    {x,         y + half,         t,       half - t},   // e: lower left
    {x,         y + t,            t,       half - t},   // f: upper left
    {x + t,     y + half - t / 2, w - 2*t, t}           // g: middle
  };
  for (int i = 0; i < 7; i++) {
    d.seg[i] = make_box(r[i][0], r[i][1], r[i][2], r[i][3], c);
    lv_obj_add_flag(d.seg[i], LV_OBJ_FLAG_HIDDEN);
  }
}

static void set_digit(Digit &d, int value)
{
  for (int i = 0; i < 7; i++) {
    bool on = SEGMENTS[value] & (1 << i);
    bool hidden = lv_obj_has_flag(d.seg[i], LV_OBJ_FLAG_HIDDEN);
    if (on && hidden)   lv_obj_clear_flag(d.seg[i], LV_OBJ_FLAG_HIDDEN);
    if (!on && !hidden) lv_obj_add_flag(d.seg[i], LV_OBJ_FLAG_HIDDEN);
  }
}

static void set_text(lv_obj_t *label, const char *text)
{
  if (strcmp(lv_label_get_text(label), text) != 0) lv_label_set_text(label, text);
}

static lv_obj_t *make_label(int y, lv_color_t c)
{
  lv_obj_t *l = lv_label_create(lv_scr_act());
  lv_obj_set_width(l, 320);
  lv_obj_set_pos(l, 0, y);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(l, TEXT_FONT, 0);
  lv_obj_set_style_text_color(l, c, 0);
  lv_label_set_text(l, "");
  return l;
}

static void clock_timer_cb(lv_timer_t *timer)
{
  bool online = WiFi.status() == WL_CONNECTED;
  struct tm t;

  if (!getLocalTime(&t, 0)) {
    set_text(status_label, online ? "Getting time..." : "Connecting to Wi-Fi...");
    return;
  }
  set_text(status_label, online ? "" : "Wi-Fi lost, retrying...");

  int hour = t.tm_hour;
#if !USE_24_HOUR
  set_text(ampm_label, hour < 12 ? "AM" : "PM");
  hour %= 12;
  if (hour == 0) hour = 12;
#endif
  set_digit(hh[0], hour / 10);     set_digit(hh[1], hour % 10);
  set_digit(mm[0], t.tm_min / 10); set_digit(mm[1], t.tm_min % 10);
  set_digit(ss[0], t.tm_sec / 10); set_digit(ss[1], t.tm_sec % 10);

  char buf[32];
  strftime(buf, sizeof(buf), "%A", &t);
  set_text(day_label, buf);
  strftime(buf, sizeof(buf), "%d %B %Y", &t);
  set_text(date_label, buf);
}

void create_clock_screen(void)
{
  lv_obj_t *scr = lv_scr_act();
  lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

  lv_color_t white = lv_color_white();
  lv_color_t blue  = lv_color_make(0x00, 0x90, 0xFF);
  lv_color_t amber = lv_color_make(0xFF, 0xB0, 0x30);

  for (int i = 0; i < 2; i++) {
    int x = 30 + i * 145;
    make_digit(hh[i], x, 40, 115, 210, 24, white);
    make_digit(mm[i], x, 320, 115, 210, 24, blue);
    make_digit(ss[i], 90 + i * 80, 565, 60, 100, 12, amber);
  }
  make_box(115, 274, 22, 22, white);   // separator dots
  make_box(183, 274, 22, 22, white);

  ampm_label   = make_label(685, amber);
  day_label    = make_label(725, white);
  date_label   = make_label(765, blue);
  status_label = make_label(8, amber);

  lv_timer_create(clock_timer_cb, 200, NULL);
}
