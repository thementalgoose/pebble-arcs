#pragma once
#include <pebble.h>
#include "indicators.h"

// Load persisted quadrant config (options and colours) from storage.
// Call once during app init before the window is created.
void quadrants_load(void);

// Render all four quadrants using current options, colours, and live metric data.
void quadrants_render_all(void);

// Update the option shown in a quadrant and persist the change.
void quadrants_set_option(Quadrant q, int option);

// Returns true when any quadrant is configured to display weather data.
bool quadrants_has_weather_metric(void);

// Update the arc fill colour for a quadrant and persist the change.
// Pass GColorClear to fall back to the metric's default colour.
void quadrants_set_color(Quadrant q, GColor color);

// Update the minimum or maximum range bound for a quadrant and persist the change.
void quadrants_set_min(Quadrant q, int min_val);
void quadrants_set_max(Quadrant q, int max_val);

// 5th indicator slot (bottom bar)
bool quadrants_has_bottom_indicator(void);
void quadrants_set_bottom_option(int option);
void quadrants_set_bottom_color(GColor color);
void quadrants_set_bottom_min(int min_val);
void quadrants_set_bottom_max(int max_val);
