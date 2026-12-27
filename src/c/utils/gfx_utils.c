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
  int32_t span = angle_hi - angle_lo;
  int steps = (int)((span * 16 + DEG_TO_TRIGANGLE(50) / 2) / DEG_TO_TRIGANGLE(50));
  if (steps < 2) steps = 2;
  if (steps > 16) steps = 16;
  GPoint prev = gfx_ellipse_point(center, rx, ry, angle_lo);
  for (int i = 1; i <= steps; i++) {
    int32_t a = angle_lo + (angle_hi - angle_lo) * i / steps;
    GPoint cur = gfx_ellipse_point(center, rx, ry, a);
    graphics_draw_line(ctx, prev, cur);
    prev = cur;
  }
}

void gfx_draw_filled_triangle(GContext *ctx, GPoint origin, const GPoint points[3]) {
  GPoint p[3] = {
    GPoint(origin.x + points[0].x, origin.y + points[0].y),
    GPoint(origin.x + points[1].x, origin.y + points[1].y),
    GPoint(origin.x + points[2].x, origin.y + points[2].y),
  };
  // Sort vertices by y ascending
  for (int i = 0; i < 2; i++) {
    for (int j = i + 1; j < 3; j++) {
      if (p[j].y < p[i].y) {
        GPoint tmp = p[i];
        p[i] = p[j];
        p[j] = tmp;
      }
    }
  }
  if (p[0].y == p[2].y) {
    int16_t lx = p[0].x < p[1].x ? p[0].x : p[1].x;
    if (p[2].x < lx) lx = p[2].x;
    int16_t rx = p[0].x > p[1].x ? p[0].x : p[1].x;
    if (p[2].x > rx) rx = p[2].x;
    graphics_fill_rect(ctx, GRect(lx, p[0].y, rx - lx + 1, 1), 0, GCornerNone);
    return;
  }
  for (int16_t y = p[0].y; y <= p[2].y; y++) {
    int16_t xa = p[0].x + (int32_t)(p[2].x - p[0].x) * (y - p[0].y) / (p[2].y - p[0].y);
    int16_t xb;
    if (y < p[1].y && p[1].y > p[0].y) {
      xb = p[0].x + (int32_t)(p[1].x - p[0].x) * (y - p[0].y) / (p[1].y - p[0].y);
    } else if (p[2].y > p[1].y) {
      xb = p[1].x + (int32_t)(p[2].x - p[1].x) * (y - p[1].y) / (p[2].y - p[1].y);
    } else {
      xb = p[1].x;
    }
    int16_t lx = xa < xb ? xa : xb;
    int16_t rx = xa > xb ? xa : xb;
    graphics_fill_rect(ctx, GRect(lx, y, rx - lx + 1, 1), 0, GCornerNone);
  }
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

  uint8_t target_r = dark_theme ? (color.r * 2 + 1) / 3 : (color.r * 2);
  uint8_t target_g = dark_theme ? (color.g * 2 + 1) / 3 : (color.g * 2);
  uint8_t target_b = dark_theme ? (color.b * 2 + 1) / 3 : (color.b * 2);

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
