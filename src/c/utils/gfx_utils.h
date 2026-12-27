#pragma once
#include <pebble.h>

typedef struct {
  GPoint center;
  int16_t rx;
  int16_t ry;
  GRect arc_rect;
} ArcGeometry;

// Compute the bounding ellipse/circle geometry for an arc layer.
ArcGeometry gfx_calc_arc_geometry(Layer *layer, int arc_width, int arc_edge);

// Compute a point on an ellipse (or circle when rx == ry) at a Pebble trig angle.
GPoint gfx_ellipse_point(GPoint center, int16_t rx, int16_t ry, int32_t angle);

// Draw an arc band using native circle drawing when rx == ry, or line segments for ellipses.
void gfx_draw_arc_band(GContext *ctx, GRect arc_rect, GPoint center,
                       int16_t rx, int16_t ry, int32_t angle_lo, int32_t angle_hi);

// Draw a filled 3-point triangle translated to origin.
void gfx_draw_filled_triangle(GContext *ctx, GPoint origin, const GPoint points[3]);

// Return a dimmed/faded palette color suitable for the given background.
GColor gfx_fade_color(GColor color, GColor background);
