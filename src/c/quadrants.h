#pragma once
#include <pebble.h>
#include "layers/indicators.h"

enum {
  QUAD_CAT_DATE    = 1 << 0,
  QUAD_CAT_BATTERY = 1 << 1,
  QUAD_CAT_HEALTH  = 1 << 2,
  QUAD_CAT_WEATHER = 1 << 3,
  QUAD_CAT_REMOTE  = 1 << 4,
  QUAD_CAT_ALL     = 0x1F,
};

// Load persisted indicator config (options, colours, bounds) from storage.
// Call once during app init before the window is created.
void quadrants_load(void);

// Render all 5 indicators using current options, colours, and live metric data.
void quadrants_render_all(void);

// Render only indicators whose configured metric matches category_mask.
void quadrants_render_category(uint32_t category_mask);

// Update the option, colour (slots 1–4), or range bounds for an indicator slot and persist.
// Return true if the value actually changed.
bool quadrants_set_option(IndicatorSlot slot, int option);
bool quadrants_set_color(IndicatorSlot slot, GColor color);
bool quadrants_set_min(IndicatorSlot slot, int min_val);
bool quadrants_set_max(IndicatorSlot slot, int max_val);

// Returns true when any indicator is configured to display Open-Meteo weather data.
bool quadrants_has_weather_metric(void);

// Returns true when any indicator is configured to display Pebble Health data.
bool quadrants_has_health_metric(void);

// Returns true when any indicator is configured to display Watch Battery.
bool quadrants_has_battery_metric(void);

// Returns true when Indicator 5 (bottom bar) has active content to display.
bool quadrants_has_bottom_indicator(void);
