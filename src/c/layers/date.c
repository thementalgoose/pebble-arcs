#include <pebble.h>
#include "date.h"
#include "../constants.h"
#include "../settings.h"
#include "../utils/utils.h"

static TextLayer *s_dow_layer;   // day of week — above the time
static TextLayer *s_date_layer;  // "dd MMM"     — below the time
static Layer     *s_battery_layer;
static char       s_dow_buf[12];
static char       s_date_buf[10];
static int16_t    s_battery_line_w = 1;
static int        s_last_yday = -1;
static int        s_last_year = -1;
static int        s_last_battery_pct = -1;

static void update_battery_line_width(void) {
  if (!s_battery_layer || s_date_buf[0] == '\0') return;
  GRect bounds = layer_get_bounds(s_battery_layer);
  if (bounds.size.w <= 0) return;
  GSize text_size = graphics_text_layout_get_content_size(
    s_date_buf,
    DATE_FONT,
    GRect(0, 0, bounds.size.w, DATE_HEIGHT),
    GTextOverflowModeTrailingEllipsis,
    GTextAlignmentCenter
  );
  int32_t pct_scale = (int32_t)(BATTERY_WIDTH_PERCENTAGE * 100 + 0.5);
  int16_t raw_w = (int16_t)((text_size.w * pct_scale + 50) / 100);
  s_battery_line_w = CLAMP(raw_w, 1, bounds.size.w);
}

static void battery_layer_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  int16_t line_w = CLAMP(s_battery_line_w, 1, bounds.size.w);
  int16_t line_x = (bounds.size.w - line_w) / 2;

  graphics_context_set_fill_color(ctx, BATTERY_BG_COLOR);
  graphics_fill_rect(ctx, GRect(line_x, 0, line_w, BATTERY_LINE_HEIGHT), 0, GCornerNone);

  int pct = CLAMP(battery_state_service_peek().charge_percent, 0, 100);
  if (pct > 0) {
    int16_t fill_w = MAX(1, (line_w * pct + 50) / 100);
    int16_t fill_x = line_x + (line_w - fill_w) / 2;
    graphics_context_set_fill_color(ctx, BATTERY_FG_COLOR);
    graphics_fill_rect(ctx, GRect(fill_x, 0, fill_w, BATTERY_LINE_HEIGHT), 0, GCornerNone);
  }
}

void date_layer_resize(GRect bounds) {
  if (!s_dow_layer || !s_date_layer) return;
  int16_t cy = bounds.origin.y + (bounds.size.h / 2);

  // The time block occupies [cy - HOURS_HEIGHT/2 .. cy + HOURS_HEIGHT/2].
  // Place the day-of-week immediately above and the date immediately below.
  layer_set_frame(text_layer_get_layer(s_dow_layer), GRect(
    bounds.origin.x,
    cy - (HOURS_HEIGHT / 2) - WEEKDAY_HEIGHT + DATE_INSET + HOURS_MINS_Y_DELTA,
    bounds.size.w,
    WEEKDAY_HEIGHT
  ));
  int16_t date_y = cy + (HOURS_HEIGHT / 2) + DATE_INSET + HOURS_MINS_Y_DELTA;
  layer_set_frame(text_layer_get_layer(s_date_layer), GRect(
    bounds.origin.x,
    date_y,
    bounds.size.w,
    DATE_HEIGHT
  ));
  if (s_battery_layer) {
    layer_set_frame(s_battery_layer, GRect(
      bounds.origin.x,
      date_y + DATE_HEIGHT + BATTERY_LINE_TOP_PAD,
      bounds.size.w,
      BATTERY_LINE_HEIGHT
    ));
    update_battery_line_width();
    if (settings_standalone_battery()) {
      layer_mark_dirty(s_battery_layer);
    }
  }
}

void date_layer_create(Layer *root) {
  s_dow_layer = text_layer_create(GRectZero);
  text_layer_set_background_color(s_dow_layer, GColorClear);
  text_layer_set_text_color(s_dow_layer, INDICATOR_TEXT_COLOR);
  text_layer_set_font(s_dow_layer, WEEKDAY_FONT);
  text_layer_set_text_alignment(s_dow_layer, GTextAlignmentCenter);
  layer_add_child(root, text_layer_get_layer(s_dow_layer));

  s_date_layer = text_layer_create(GRectZero);
  text_layer_set_background_color(s_date_layer, GColorClear);
  text_layer_set_text_color(s_date_layer, INDICATOR_TEXT_COLOR);
  text_layer_set_font(s_date_layer, DATE_FONT);
  text_layer_set_text_alignment(s_date_layer, GTextAlignmentCenter);
  layer_add_child(root, text_layer_get_layer(s_date_layer));

  s_battery_layer = layer_create(GRectZero);
  layer_set_update_proc(s_battery_layer, battery_layer_update_proc);
  layer_add_child(root, s_battery_layer);

  s_last_yday = -1;
  s_last_year = -1;
  s_last_battery_pct = -1;
  date_layer_update_battery();
}

void date_layer_update_battery(void) {
  if (!s_battery_layer) return;
  bool was_hidden = layer_get_hidden(s_battery_layer);
  bool show = settings_standalone_battery();
  layer_set_hidden(s_battery_layer, !show);
  if (!show) return;
  int pct = CLAMP(battery_state_service_peek().charge_percent, 0, 100);
  if (was_hidden || pct != s_last_battery_pct) {
    s_last_battery_pct = pct;
    layer_mark_dirty(s_battery_layer);
  }
}

void date_layer_update(struct tm *t) {
  if (t->tm_yday == s_last_yday && t->tm_year == s_last_year) return;
  s_last_yday = t->tm_yday;
  s_last_year = t->tm_year;

  strftime(s_dow_buf,  sizeof(s_dow_buf),  "%a",    t);
  strftime(s_date_buf, sizeof(s_date_buf), "%d %b", t);
  str_to_upper(s_dow_buf);
  str_to_upper(s_date_buf);
  text_layer_set_text(s_dow_layer,  s_dow_buf);
  text_layer_set_text(s_date_layer, s_date_buf);
  update_battery_line_width();
  if (s_battery_layer && settings_standalone_battery()) {
    layer_mark_dirty(s_battery_layer);
  }
}

void date_layer_apply_theme(void) {
  text_layer_set_text_color(s_dow_layer,  INDICATOR_TEXT_COLOR);
  text_layer_set_text_color(s_date_layer, INDICATOR_TEXT_COLOR);
  s_last_battery_pct = -1;
  date_layer_update_battery();
}

void date_layer_destroy(void) {
  text_layer_destroy(s_dow_layer);
  text_layer_destroy(s_date_layer);
  layer_destroy(s_battery_layer);
  s_battery_layer = NULL;
}
