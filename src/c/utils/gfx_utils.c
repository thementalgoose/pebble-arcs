#include <pebble.h>
#include "gfx_utils.h"

#define MAX_I16(a, b) ((a) > (b) ? (a) : (b))

ArcGeometry gfx_calc_arc_geometry(Layer *layer, int arc_width, int arc_edge) {
  GRect bounds = layer_get_bounds(layer);
  Window *win = layer_get_window(layer);
  int16_t full_h = win ? layer_get_bounds(window_get_root_layer(win)).size.h : bounds.size.h;
  GPoint center = grect_center_point(&bounds);
  int inset = (arc_width / 2) + arc_edge;
  int16_t rx = MAX_I16(1, (bounds.size.w / 2) - inset);
  int16_t v_pad = (bounds.size.h < full_h) ? ((arc_width / 2) + 2) : MAX_I16(inset, (full_h / 2) - rx);
  int16_t top_y = v_pad;
  int16_t bottom_y = MAX_I16(top_y + 2, bounds.size.h - v_pad);
  int16_t ry = (bottom_y - top_y) / 2;
  return (ArcGeometry){
    .center = GPoint(center.x, top_y + ry),
    .rx = rx,
    .ry = ry,
    .arc_rect = GRect(center.x - rx, top_y, rx * 2, bottom_y - top_y),
  };
}

GPoint gfx_ellipse_point(GPoint center, int16_t rx, int16_t ry, int32_t angle) {
  return GPoint(
    center.x + (int16_t)(sin_lookup(angle) * (int32_t)rx / TRIG_MAX_RATIO),
    center.y - (int16_t)(cos_lookup(angle) * (int32_t)ry / TRIG_MAX_RATIO)
  );
}

void gfx_draw_arc_band(GContext *ctx, GRect arc_rect, GPoint center,
                       int16_t rx, int16_t ry, int32_t angle_lo, int32_t angle_hi) {
  if (rx == ry) {
    graphics_draw_arc(ctx, arc_rect, GOvalScaleModeFitCircle, angle_lo, angle_hi);
    return;
  }
  if (angle_hi <= angle_lo) return;
  const int steps = 16;
  GPoint prev = gfx_ellipse_point(center, rx, ry, angle_lo);
  for (int i = 1; i <= steps; i++) {
    int32_t a = angle_lo + (angle_hi - angle_lo) * i / steps;
    GPoint cur = gfx_ellipse_point(center, rx, ry, a);
    graphics_draw_line(ctx, prev, cur);
    prev = cur;
  }
}

void gfx_draw_filled_triangle(GContext *ctx, GPoint origin, const GPoint points[3]) {
  GPoint pts[3] = { points[0], points[1], points[2] };
  GPathInfo info = { .num_points = 3, .points = pts };
  GPath *path = gpath_create(&info);
  gpath_move_to(path, origin);
  gpath_draw_filled(ctx, path);
  gpath_destroy(path);
}

GColor gfx_fade_color(GColor color, GColor background) {
#if PBL_COLOR
  static const GColor k_light_background_colors[] = {
    GColorCeleste,
    GColorLightGray,
    GColorPastelYellow,
    GColorMintGreen,
    GColorInchworm,
    GColorIcterine,
    GColorBabyBlueEyes,
    GColorRichBrilliantLavender,
    GColorMelon,
  };

  static const GColor k_dark_background_colors[] = {
    GColorDarkGray,
    GColorOxfordBlue,
    GColorImperialPurple,
    GColorDarkGreen,
    GColorMidnightGreen,
    GColorBulgarianRose,
    GColorWindsorTan,
  };

  const bool dark_theme = (background.argb == GColorBlack.argb);
  const GColor *palette = dark_theme ? k_dark_background_colors : k_light_background_colors;
  size_t palette_count = dark_theme
    ? (sizeof(k_dark_background_colors) / sizeof(k_dark_background_colors[0]))
    : (sizeof(k_light_background_colors) / sizeof(k_light_background_colors[0]));

  uint8_t target_r = color.r / (dark_theme ? 1.5 : 0.5);
  uint8_t target_g = color.g / (dark_theme ? 1.5 : 0.5);
  uint8_t target_b = color.b / (dark_theme ? 1.5 : 0.5);

  GColor best_color = palette[0];
  uint32_t best_distance = UINT32_MAX;

  for (size_t i = 0; i < palette_count; i++) {
    GColor candidate = palette[i];
    uint32_t dr = (target_r > candidate.r) ? (target_r - candidate.r) : (candidate.r - target_r);
    uint32_t dg = (target_g > candidate.g) ? (target_g - candidate.g) : (candidate.g - target_g);
    uint32_t db = (target_b > candidate.b) ? (target_b - candidate.b) : (candidate.b - target_b);
    uint32_t distance = dr * dr + dg * dg + db * db;
    if (distance < best_distance) {
      best_distance = distance;
      best_color = candidate;
    }
  }

  return best_color;
#else
  return color;
#endif
}
