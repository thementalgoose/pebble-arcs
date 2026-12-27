#pragma once
#include <pebble.h>

enum {
  SETTINGS_CHANGED_NONE         = 0,
  SETTINGS_CHANGED_THEME        = 1 << 0,
  SETTINGS_CHANGED_INDICATORS   = 1 << 1,
  SETTINGS_CHANGED_DESIGN       = 1 << 2,
  SETTINGS_CHANGED_BATTERY      = 1 << 3,
  SETTINGS_CHANGED_WEATHER_UNIT = 1 << 4,
};

// Load persisted settings into memory and apply initial theme colors.
void settings_load(void);

// Parse any settings keys present in an incoming AppMessage dictionary.
// Returns a bitmask of SETTINGS_CHANGED_* flags.
uint32_t settings_handle_inbox(DictionaryIterator *iter);

bool settings_dark_theme(void);
bool settings_quiet_time_indicator(void);
bool settings_disconnect_indicator(void);
bool settings_outlined_arcs(void);
bool settings_show_indicator_text(void);
bool settings_animate_indicators(void);
bool settings_standalone_battery(void);
bool settings_dot_battery(void);
int  settings_indicator_width(void);
int  settings_indicator_border(void);
bool settings_weather_use_celsius(void);
int  settings_weather_update_interval(void);
