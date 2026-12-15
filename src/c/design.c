#include <pebble.h>
#include <message_keys.auto.h>
#include "design.h"
#include "indicators.h"
#include "constants.h"

static Layer *s_design_layer;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

#define CUTOFF_TO_PCT(c) ((int)((c) * 100 + 0.5))

static bool dot_battery_indicator_enabled(void) {
  return persist_exists(MESSAGE_KEY_DOT_BATTERY_INDICATOR)
    ? persist_read_bool(MESSAGE_KEY_DOT_BATTERY_INDICATOR)
    : DEFAULT_DOT_BATTERY_INDICATOR;
}

static int battery_dot_count(uint8_t charge_percent) {
  if (charge_percent >= CUTOFF_TO_PCT(DOT_INDICATOR_5_CUTOFF)) return 5;
  if (charge_percent >= CUTOFF_TO_PCT(DOT_INDICATOR_4_CUTOFF)) return 4;
  if (charge_percent >= CUTOFF_TO_PCT(DOT_INDICATOR_3_CUTOFF)) return 3;
  if (charge_percent >= CUTOFF_TO_PCT(DOT_INDICATOR_2_CUTOFF)) return 2;
  if (charge_percent >= CUTOFF_TO_PCT(DOT_INDICATOR_1_CUTOFF)) return 1;
  return 0;
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

#if DRAW_DOTS_ON_RADIUS
static void draw_dot(GContext *ctx, GPoint center, int16_t rx, int16_t ry, int angle_deg) {
  int32_t angle = DEG_TO_TRIGANGLE(angle_deg);
  GPoint p = {
    .x = center.x + (int16_t)(sin_lookup(angle) * (int32_t)rx / TRIG_MAX_RATIO),
    .y = center.y - (int16_t)(cos_lookup(angle) * (int32_t)ry / TRIG_MAX_RATIO),
  };
  graphics_fill_circle(ctx, p, 1);
}
#endif

// Draws `count` centered dots at the bottom of the watchface.
static void draw_dots(GContext *ctx, GPoint center, int16_t rx, int16_t ry, int count) {
  if (count <= 0) return;
#if DRAW_DOTS_ON_RADIUS
  int start_deg = 180 - ((count - 1) * DOTS_RADIUS_ANGLE_SPACING) / 2;
  for (int i = 0; i < count; i++) {
    draw_dot(ctx, center, rx, ry, start_deg + i * DOTS_RADIUS_ANGLE_SPACING);
  }
#else
  int16_t y = center.y + ry - 1;
  int16_t start_x = center.x - ((count - 1) * DOTS_HORIZONTAL_SPACING) / 2;
  for (int i = 0; i < count; i++) {
    graphics_fill_circle(ctx, GPoint(start_x + i * DOTS_HORIZONTAL_SPACING, y), 1);
  }
#endif
}

static void design_layer_update_proc(Layer *layer, GContext *ctx) {
  GRect   bounds   = layer_get_bounds(layer);
  Window *win      = layer_get_window(layer);
  int16_t full_h   = win ? layer_get_bounds(window_get_root_layer(win)).size.h : bounds.size.h;
  GPoint  center   = grect_center_point(&bounds);
  int     arc_w    = indicators_get_width();
  int     inset    = (arc_w / 2) + ARC_EDGE;
  int16_t rx       = MAX(1, (bounds.size.w / 2) - inset);
  int16_t v_pad    = (bounds.size.h < full_h) ? ((arc_w / 2) + 2) : MAX(inset, (full_h / 2) - rx);
  int16_t top_y    = v_pad;
  int16_t bottom_y = MAX(top_y + 2, bounds.size.h - v_pad);
  int16_t ry       = (bottom_y - top_y) / 2;
  GPoint  arc_ctr  = GPoint(center.x, top_y + ry);

  graphics_context_set_fill_color(ctx, BAR_COLOR);

  int count = dot_battery_indicator_enabled()
    ? battery_dot_count(battery_state_service_peek().charge_percent)
    : 3;
  draw_dots(ctx, arc_ctr, rx, ry, count);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void design_layer_create(Layer *root) {
  GRect bounds = layer_get_unobstructed_bounds(root);
  s_design_layer = layer_create(bounds);
  layer_set_update_proc(s_design_layer, design_layer_update_proc);
  layer_add_child(root, s_design_layer);
}

void design_layer_resize(GRect bounds) {
  if (s_design_layer) {
    layer_set_frame(s_design_layer, bounds);
    layer_mark_dirty(s_design_layer);
  }
}

void design_layer_apply_theme(void) {
  if (s_design_layer) layer_mark_dirty(s_design_layer);
}

void design_layer_destroy(void) {
  layer_destroy(s_design_layer);
  s_design_layer = NULL;
}
