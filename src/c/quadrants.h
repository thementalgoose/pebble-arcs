#pragma once
#include <pebble.h>
#include "layers/indicators.h"

// Load persisted indicator config (options, colours, bounds) from storage.
// Call once during app init before the window is created.
void quadrants_load(void);

// Render all 5 indicators using current options, colours, and live metric data.
void quadrants_render_all(void);

// Update the option, colour (slots 1–4), or range bounds for an indicator slot and persist.
void quadrants_set_option(IndicatorSlot slot, int option);
void quadrants_set_color(IndicatorSlot slot, GColor color);
void quadrants_set_min(IndicatorSlot slot, int min_val);
void quadrants_set_max(IndicatorSlot slot, int max_val);

// Returns true when any indicator is configured to display Open-Meteo weather data.
bool quadrants_has_weather_metric(void);

// Returns true when Indicator 5 (bottom bar) has active content to display.
bool quadrants_has_bottom_indicator(void);
