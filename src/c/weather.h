#pragma once
#include <pebble.h>

// Returns true once at least one weather update has been received.
bool weather_has_data(void);

// Returns true if weather data is missing or older than interval_minutes.
bool weather_is_stale(int interval_minutes);

// Store individual fields received from the phone. Return true if the value changed.
bool weather_set_temperature(int temp);
bool weather_set_condition(int cond);

// Restore weather values cached in persistent storage.
void weather_restore_cached_data(void);

// Accessors used by metrics_fetch().
int  weather_get_temperature(void);
int  weather_get_condition(void);
bool weather_has_temperature_data(void);
bool weather_has_condition_data(void);
