#pragma once
#include <pebble.h>

typedef enum {
  INDICATOR_1         = 0,
  INDICATOR_2         = 1,
  INDICATOR_3         = 2,
  INDICATOR_4         = 3,
  INDICATOR_5         = 4,
  INDICATOR_ARC_COUNT = 4,
  INDICATOR_COUNT     = 5,
} IndicatorSlot;

void indicators_layer_create(Layer *root);
void indicators_layer_resize(GRect bounds);
void indicators_layer_destroy(void);
void indicators_layer_apply_theme(void);

int indicators_get_width(void);
int indicators_get_border(void);
void indicators_set_width(int width);

// Bind label text, arc fill percent (0–100), and arc colour to an arc indicator (1–4).
void indicators_set(IndicatorSlot slot, const char *label, int percent, GColor color);

// 5th indicator slot: single-line inverted bar at the bottom of the display.
void indicators_set_bottom(const char *label);
void indicators_bottom_resize(GRect unobstructed_bounds, bool visible, bool animate);

// Enable/disable the short sweep animation when a value changes (persisted).
void indicators_set_animated(bool animated);
