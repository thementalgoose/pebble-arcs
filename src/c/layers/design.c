#include <pebble.h>
#include "design.h"
#include "../constants.h"
#include "../utils/gfx_utils.h"
#include "../settings.h"

static Layer *s_design_layer;
static int    s_last_dot_count = -1;

#define CUTOFF_TO_PCT(c) ((int)((c) * 100 + 0.5))

static int battery_dot_count(uint8_t charge_percent) {
  if (charge_percent >= CUTOFF_TO_PCT(DOT_INDICATOR_5_CUTOFF)) return 5;
  if (charge_percent >= CUTOFF_TO_PCT(DOT_INDICATOR_4_CUTOFF)) return 4;
  if (charge_percent >= CUTOFF_TO_PCT(DOT_INDICATOR_3_CUTOFF)) return 3;
  if (charge_percent >= CUTOFF_TO_PCT(DOT_INDICATOR_2_CUTOFF)) return 2;
  if (charge_percent >= CUTOFF_TO_PCT(DOT_INDICATOR_1_CUTOFF)) return 1;
  return 0;
}

static void draw_dots(GContext *ctx, GPoint center, int16_t rx, int16_t ry, int count) {
  if (count <= 0) return;
#if DRAW_DOTS_ON_RADIUS
  int start_deg = 180 - ((count - 1) * DOTS_RADIUS_ANGLE_SPACING) / 2;
  for (int i = 0; i < count; i++) {
    int32_t angle = DEG_TO_TRIGANGLE(start_deg + i * DOTS_RADIUS_ANGLE_SPACING);
    graphics_fill_circle(ctx, gfx_ellipse_point(center, rx, ry, angle), 1);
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
  ArcGeometry geo = gfx_calc_arc_geometry(layer, settings_indicator_width(), ARC_EDGE);
  graphics_context_set_fill_color(ctx, BAR_COLOR);

  int count = settings_dot_battery()
    ? battery_dot_count(battery_state_service_peek().charge_percent)
    : 3;
  s_last_dot_count = count;
  draw_dots(ctx, geo.center, geo.rx, geo.ry, count);
}

void design_layer_create(Layer *root) {
  s_last_dot_count = -1;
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
  s_last_dot_count = -1;
  if (s_design_layer) layer_mark_dirty(s_design_layer);
}

void design_layer_update_battery(void) {
  if (!s_design_layer) return;
  int count = settings_dot_battery()
    ? battery_dot_count(battery_state_service_peek().charge_percent)
    : 3;
  if (count != s_last_dot_count) {
    s_last_dot_count = count;
    layer_mark_dirty(s_design_layer);
  }
}

void design_layer_destroy(void) {
  layer_destroy(s_design_layer);
  s_design_layer = NULL;
}
