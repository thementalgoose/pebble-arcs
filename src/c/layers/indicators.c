#include <pebble.h>
#include <string.h>
#include "indicators.h"
#include "../constants.h"
#include "../utils/gfx_utils.h"
#include "../settings.h"

static Layer *s_layer;
static Layer *s_bottom_layer;
static char   s_text[INDICATOR_ARC_COUNT][16];
static char   s_bottom_text[64];
static int    s_pct[INDICATOR_ARC_COUNT];
static GColor s_color[INDICATOR_ARC_COUNT];
static GColor s_faded_color[INDICATOR_ARC_COUNT];
static ArcGeometry s_geo;
static GRect       s_text_rect[INDICATOR_ARC_COUNT];
static GRect       s_cached_bounds;
static int         s_cached_arc_w = -1;

// Sweep animation state: s_pct is what is drawn, s_target is where it ends up.
#define ANIM_DURATION_MS 300
static int        s_target[INDICATOR_ARC_COUNT];
static int        s_from[INDICATOR_ARC_COUNT];
static Animation *s_anim;
static Animation *s_bottom_anim;

static void anim_update(Animation *anim, AnimationProgress progress) {
  for (int q = 0; q < INDICATOR_ARC_COUNT; q++) {
    s_pct[q] = s_from[q] + (s_target[q] - s_from[q]) * (int)progress / ANIMATION_NORMALIZED_MAX;
  }
  if (s_layer) layer_mark_dirty(s_layer);
}

static void anim_teardown(Animation *anim) {
  for (int q = 0; q < INDICATOR_ARC_COUNT; q++) s_pct[q] = s_target[q];
  s_anim = NULL;
  if (s_layer) layer_mark_dirty(s_layer);
}

static const AnimationImplementation s_anim_impl = {
  .update = anim_update,
  .teardown = anim_teardown,
};

static void start_sweep(void) {
  int drawn[INDICATOR_ARC_COUNT];
  for (int q = 0; q < INDICATOR_ARC_COUNT; q++) drawn[q] = s_pct[q];
  if (s_anim) animation_unschedule(s_anim);
  bool any = false;
  for (int q = 0; q < INDICATOR_ARC_COUNT; q++) {
    s_from[q] = drawn[q];
    if (s_from[q] != s_target[q]) any = true;
  }
  if (!any) return;
  s_anim = animation_create();
  animation_set_duration(s_anim, ANIM_DURATION_MS);
  animation_set_curve(s_anim, AnimationCurveEaseInOut);
  animation_set_implementation(s_anim, &s_anim_impl);
  animation_schedule(s_anim);
}

// ---------------------------------------------------------------------------
// Arc drawing helpers
// ---------------------------------------------------------------------------

#if PBL_ROUND
static GRect text_rect_for_arc(GPoint center, int16_t rx, int16_t ry, int lo_deg, int hi_deg, IndicatorSlot slot) {
  int span = hi_deg - lo_deg;
  int mid_deg = (lo_deg + hi_deg) / 2;
  int shift = (span * 20) / 100;
  int target_deg = mid_deg;

  switch (slot) {
    case INDICATOR_1: target_deg = mid_deg + shift; break;
    case INDICATOR_2: target_deg = mid_deg - shift; break;
    case INDICATOR_3: target_deg = mid_deg - shift; break;
    case INDICATOR_4: target_deg = mid_deg + shift; break;
    default: break;
  }

  int32_t angle   = DEG_TO_TRIGANGLE(target_deg);
  int     arc_w   = settings_indicator_width();
  int     arc_b   = settings_indicator_border();
  int     inset   = (arc_w / 2) + (arc_b / 2) + INDICATOR_TEXT_INSET;
  int16_t text_rx = MAX(1, rx - inset - (TEXT_W / 2));
  int16_t text_ry = MAX(1, ry - inset - (TEXT_H / 2));
  GPoint  pt      = gfx_ellipse_point(center, text_rx, text_ry, angle);
  int16_t x = pt.x;
  int16_t y = pt.y - 3;
  switch (slot) {
    case INDICATOR_1: x += INNER_TEXT_PADDING; y += INNER_TEXT_PADDING; break;
    case INDICATOR_2: x -= INNER_TEXT_PADDING; y += INNER_TEXT_PADDING; break;
    case INDICATOR_3: x += INNER_TEXT_PADDING; y -= INNER_TEXT_PADDING; break;
    case INDICATOR_4: x -= INNER_TEXT_PADDING; y -= INNER_TEXT_PADDING; break;
    default: break;
  }
  return GRect(x - TEXT_W / 2, y - TEXT_H / 2, TEXT_W, TEXT_H);
}
#endif

static void draw_arc(GContext *ctx, GRect arc_rect, GPoint center, int16_t rx, int16_t ry,
                     int lo_deg, int hi_deg,
                     const char *text, int percent,
                     GColor color, GColor faded_color, bool reversed,
                     GRect text_rect, GTextAlignment text_alignment) {
  int32_t angle_lo   = DEG_TO_TRIGANGLE(lo_deg);
  int32_t angle_hi   = DEG_TO_TRIGANGLE(hi_deg);
  int32_t angle_fill = reversed
    ? DEG_TO_TRIGANGLE(hi_deg - (hi_deg - lo_deg) * percent / 100)
    : DEG_TO_TRIGANGLE(lo_deg + (hi_deg - lo_deg) * percent / 100);

  int arc_w = settings_indicator_width();
  int arc_b = settings_indicator_border();

  if (settings_outlined_arcs()) {
    graphics_context_set_stroke_width(ctx, arc_w + arc_b);
    graphics_context_set_stroke_color(ctx, BAR_COLOR);
    gfx_draw_arc_band(ctx, arc_rect, center, rx, ry, angle_lo, angle_hi);

    graphics_context_set_stroke_width(ctx, arc_w);
    graphics_context_set_stroke_color(ctx, BACKGROUND_COLOR);
    gfx_draw_arc_band(ctx, arc_rect, center, rx, ry, angle_lo, angle_hi);
  } else {
    graphics_context_set_stroke_width(ctx, arc_w);
    if (percent < 100) {
      graphics_context_set_stroke_color(ctx, faded_color);
      gfx_draw_arc_band(ctx, arc_rect, center, rx, ry, angle_lo, angle_hi);
    }
  }

  if (percent > 0) {
    graphics_context_set_stroke_color(ctx, color);
    if (reversed) {
      gfx_draw_arc_band(ctx, arc_rect, center, rx, ry, angle_fill, angle_hi);
    } else {
      gfx_draw_arc_band(ctx, arc_rect, center, rx, ry, angle_lo, angle_fill);
    }
  }

  if (settings_show_indicator_text()) {
    graphics_context_set_text_color(ctx, INDICATOR_TEXT_COLOR);
    graphics_draw_text(ctx, text, INDICATOR_FONT,
                       text_rect, GTextOverflowModeTrailingEllipsis,
                       text_alignment, NULL);
  }
}

static const struct {
  int            start_deg;
  int            end_deg;
  bool           reversed;
  bool           right;
  bool           bottom;
  GTextAlignment align;
} k_arc_cfg[INDICATOR_ARC_COUNT] = {
  [INDICATOR_1] = { ARC_NW_START, ARC_NW_END, false, false, false, GTextAlignmentLeft  },
  [INDICATOR_2] = { ARC_NE_START, ARC_NE_END, true,  true,  false, GTextAlignmentRight },
  [INDICATOR_3] = { ARC_SW_START, ARC_SW_END, true,  false, true,  GTextAlignmentLeft  },
  [INDICATOR_4] = { ARC_SE_START, ARC_SE_END, false, true,  true,  GTextAlignmentRight },
};

static void update_arc_geometry_cache(Layer *layer) {
  GRect bounds = layer_get_bounds(layer);
  int arc_w = settings_indicator_width();
  if (s_cached_arc_w == arc_w && grect_equal(&s_cached_bounds, &bounds)) return;

  s_cached_arc_w = arc_w;
  s_cached_bounds = bounds;
  s_geo = gfx_calc_arc_geometry(layer, arc_w, ARC_EDGE);

  for (int q = 0; q < INDICATOR_ARC_COUNT; q++) {
#if PBL_ROUND
    int lo = MIN(k_arc_cfg[q].start_deg, k_arc_cfg[q].end_deg);
    int hi = MAX(k_arc_cfg[q].start_deg, k_arc_cfg[q].end_deg);
    s_text_rect[q] = text_rect_for_arc(s_geo.center, s_geo.rx, s_geo.ry, lo, hi, (IndicatorSlot)q);
#else
    s_text_rect[q] = GRect(
      k_arc_cfg[q].right
        ? bounds.size.w - TEXT_W - EDGE_RIGHT - INNER_TEXT_PADDING
        : EDGE_LEFT + INNER_TEXT_PADDING,
      k_arc_cfg[q].bottom
        ? bounds.size.h - TEXT_H - EDGE_BOTTOM - INNER_TEXT_PADDING
        : EDGE_TOP + INDICATOR_Y_OFFSET + INNER_TEXT_PADDING,
      TEXT_W, TEXT_H
    );
#endif
  }
}

static void draw_arc_indicator(GContext *ctx, IndicatorSlot slot) {
  int lo = MIN(k_arc_cfg[slot].start_deg, k_arc_cfg[slot].end_deg);
  int hi = MAX(k_arc_cfg[slot].start_deg, k_arc_cfg[slot].end_deg);
  draw_arc(ctx, s_geo.arc_rect, s_geo.center, s_geo.rx, s_geo.ry, lo, hi,
           s_text[slot], s_pct[slot], s_color[slot], s_faded_color[slot],
           k_arc_cfg[slot].reversed, s_text_rect[slot], k_arc_cfg[slot].align);
}

static void layer_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  update_arc_geometry_cache(layer);

  for (int q = 0; q < INDICATOR_ARC_COUNT; q++) {
    draw_arc_indicator(ctx, (IndicatorSlot)q);
  }

  int16_t center_y = bounds.size.h / 2;
  int16_t tri_h = PBL_IF_ROUND_ELSE(12, 10);
  int16_t tri_w = (tri_h * 3) / 4;

  // Right triangle: Quiet time indicator
  if (quiet_time_is_active() && settings_quiet_time_indicator()) {
    graphics_context_set_fill_color(ctx, INDICATOR_TEXT_COLOR);
    const GPoint right_pts[3] = { {-tri_w, 0}, {0, -tri_h}, {0, tri_h} };
    gfx_draw_filled_triangle(ctx, GPoint(bounds.size.w - 1, center_y), right_pts);
  }

  // Left triangle: Disconnection indicator
  if (!connection_service_peek_pebble_app_connection() && settings_disconnect_indicator()) {
    graphics_context_set_fill_color(ctx, INDICATOR_TEXT_COLOR);
    const GPoint left_pts[3] = { {tri_w, 0}, {0, -tri_h}, {0, tri_h} };
    gfx_draw_filled_triangle(ctx, GPoint(0, center_y), left_pts);
  }
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void indicators_set(IndicatorSlot slot, const char *label, int percent, GColor color) {
  if (slot >= INDICATOR_ARC_COUNT) return;
  char new_text[sizeof(s_text[slot])];
  snprintf(new_text, sizeof(new_text), "%s", label);
  int new_pct = CLAMP(percent, 0, 100);

  bool changed = (strcmp(s_text[slot], new_text) != 0) ||
                 (s_target[slot] != new_pct) ||
                 (s_color[slot].argb != color.argb);
  if (changed) {
    bool pct_changed = s_target[slot] != new_pct;
    snprintf(s_text[slot], sizeof(s_text[slot]), "%s", new_text);
    s_target[slot] = new_pct;
    if (s_color[slot].argb != color.argb) {
      s_color[slot] = color;
      s_faded_color[slot] = gfx_fade_color(color, BACKGROUND_COLOR);
    }
    if (pct_changed && s_layer && settings_animate_indicators()) {
      start_sweep();
    } else {
      if (s_anim) animation_unschedule(s_anim);
      s_pct[slot] = new_pct;
      if (s_layer) layer_mark_dirty(s_layer);
    }
  }
}

static void bottom_layer_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  graphics_context_set_fill_color(ctx, BAR_COLOR);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  if (s_bottom_text[0] != '\0') {
    graphics_context_set_text_color(ctx, BACKGROUND_COLOR);
    GRect text_rect = GRect(4, -1, MAX(1, bounds.size.w - 8), BOTTOM_INDICATOR_HEIGHT);
    graphics_draw_text(ctx, s_bottom_text, BOTTOM_INDICATOR_FONT,
                       text_rect, GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter, NULL);
  }
}

void indicators_set_bottom(const char *label) {
  char new_text[sizeof(s_bottom_text)];
  snprintf(new_text, sizeof(new_text), "%s", label ? label : "");
  if (strcmp(s_bottom_text, new_text) != 0) {
    snprintf(s_bottom_text, sizeof(s_bottom_text), "%s", new_text);
    if (s_bottom_layer) layer_mark_dirty(s_bottom_layer);
  }
}

static void bottom_anim_stopped(Animation *anim, bool finished, void *context) {
  s_bottom_anim = NULL;
}

void indicators_bottom_resize(GRect unobstructed_bounds, bool visible, bool animate) {
  if (!s_bottom_layer) return;
  if (s_bottom_anim) {
    animation_unschedule(s_bottom_anim);
    s_bottom_anim = NULL;
  }
  layer_set_hidden(s_bottom_layer, !visible);
  if (visible) {
    GRect to_frame = GRect(
      unobstructed_bounds.origin.x,
      unobstructed_bounds.origin.y + unobstructed_bounds.size.h - BOTTOM_INDICATOR_HEIGHT,
      unobstructed_bounds.size.w,
      BOTTOM_INDICATOR_HEIGHT
    );
    if (animate) {
      GRect from_frame = GRect(
        unobstructed_bounds.origin.x,
        unobstructed_bounds.origin.y + unobstructed_bounds.size.h,
        unobstructed_bounds.size.w,
        BOTTOM_INDICATOR_HEIGHT
      );
      layer_set_frame(s_bottom_layer, from_frame);
      PropertyAnimation *prop = property_animation_create_layer_frame(
        s_bottom_layer, &from_frame, &to_frame);
      Animation *anim = property_animation_get_animation(prop);
      animation_set_duration(anim, 250);
      animation_set_curve(anim, AnimationCurveEaseOut);
      animation_set_handlers(anim, (AnimationHandlers){
        .stopped = bottom_anim_stopped,
      }, NULL);
      s_bottom_anim = anim;
      animation_schedule(anim);
    } else {
      layer_set_frame(s_bottom_layer, to_frame);
    }
    layer_mark_dirty(s_bottom_layer);
  }
}

void indicators_layer_create(Layer *root) {
  GRect bounds = layer_get_unobstructed_bounds(root);
  for (int q = 0; q < INDICATOR_ARC_COUNT; q++) {
    s_text[q][0]     = '\0';
    s_pct[q]         = 0;
    s_target[q]      = 0;
    s_color[q]       = BAR_COLOR;
    s_faded_color[q] = gfx_fade_color(s_color[q], BACKGROUND_COLOR);
  }
  s_cached_arc_w = -1;
  s_bottom_text[0] = '\0';
  s_layer = layer_create(bounds);
  layer_set_update_proc(s_layer, layer_update_proc);
  layer_add_child(root, s_layer);

  s_bottom_layer = layer_create(GRectZero);
  layer_set_update_proc(s_bottom_layer, bottom_layer_update_proc);
  layer_set_hidden(s_bottom_layer, true);
  layer_add_child(root, s_bottom_layer);
}

void indicators_layer_resize(GRect bounds) {
  s_cached_arc_w = -1;
  if (s_layer) {
    layer_set_frame(s_layer, bounds);
    layer_mark_dirty(s_layer);
  }
}

void indicators_layer_apply_theme(void) {
  s_cached_arc_w = -1;
  for (int q = 0; q < INDICATOR_ARC_COUNT; q++) {
    s_faded_color[q] = gfx_fade_color(s_color[q], BACKGROUND_COLOR);
  }
  if (s_layer) layer_mark_dirty(s_layer);
  if (s_bottom_layer) layer_mark_dirty(s_bottom_layer);
}

void indicators_layer_mark_dirty(void) {
  if (s_layer) layer_mark_dirty(s_layer);
}

void indicators_layer_destroy(void) {
  if (s_anim) animation_unschedule(s_anim);
  if (s_bottom_anim) animation_unschedule(s_bottom_anim);
  layer_destroy(s_layer);
  s_layer = NULL;
  layer_destroy(s_bottom_layer);
  s_bottom_layer = NULL;
}
