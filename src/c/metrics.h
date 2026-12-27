#pragma once
#include <pebble.h>

// Option values — must match the `options` array order in config.js
typedef enum {
  METRIC_NONE        = -1,
  METRIC_WEEK        = 0,
  METRIC_WEEKDAY     = 1,
  METRIC_MONTH       = 2,
  METRIC_DAY         = 3,
  METRIC_BATTERY     = 4,
  METRIC_HEART_RATE  = 5,
  METRIC_STEPS       = 6,
  METRIC_DISTANCE    = 7,
  METRIC_CALORIES    = 8,
  METRIC_TEMPERATURE        = 9,
  METRIC_WEATHER_CONDITION  = 10,
  METRIC_PHONE_BATTERY      = 11,  // plugin: phone/phone_state battery_level
  METRIC_COMPLICATION_1     = 12,  // plugin: user's complication slots 1..5
  METRIC_COMPLICATION_2     = 13,
  METRIC_COMPLICATION_3     = 14,
  METRIC_COMPLICATION_4     = 15,
  METRIC_COMPLICATION_5     = 16,
  METRIC_PHONE_CELL         = 17,  // plugin: phone/phone_state cell
  METRIC_PHONE_WIFI         = 18,  // plugin: phone/phone_state wifi
  METRIC_PHONE_MOBILE_DATA  = 19,  // plugin: phone/phone_state mobile_data
  METRIC_PLUGIN_TEMPERATURE = 20,  // plugin: weather/location temperature
  METRIC_PLUGIN_FEELS_LIKE  = 21,  // plugin: weather/location feels_like
  METRIC_PLUGIN_HIGH        = 22,  // plugin: weather/location high
  METRIC_PLUGIN_LOW         = 23,  // plugin: weather/location low
  METRIC_PLUGIN_HOURLY_TEMP = 24,  // plugin: weather/location hourly_temperature
  METRIC_MUSIC_PLAYING      = 25,  // plugin: music/track playing
  METRIC_MUSIC_TITLE        = 26,  // plugin: music/track title
  METRIC_MUSIC_ARTIST       = 27,  // plugin: music/track artist
  METRIC_MUSIC_ALBUM        = 28,  // plugin: music/track album
  METRIC_NOTIF_NAME            = 29,  // plugin: notification/notifications name
  METRIC_NOTIF_BODY            = 30,  // plugin: notification/notifications body
  METRIC_NOTIF_APP             = 31,  // plugin: notification/notifications app
  METRIC_PLUGIN_CONDITION      = 32,  // plugin: weather/location condition
  METRIC_PLUGIN_CONDITION_CODE = 33,  // plugin: weather/location condition_code
  METRIC_OPTION_MAX            = METRIC_PLUGIN_CONDITION_CODE,
} MetricOption;

typedef struct {
  char   label[64];
  int    percent;
} MetricResult;

// Update the phone battery level (0-100, or negative when unavailable).
void metrics_set_phone_battery(int percent);

#define DISPLAY_PLUGIN_SLOTS 12
// Store a dedicated display-type plugin (0..2: Cell/Wifi/MobileData, 3..6: Music, 7..9: Notification, 10..11: Weather Condition/Code).
void metrics_set_display_plugin(int idx, int percent, const char *label);

#define PLUGIN_TEMP_SLOTS 5
#define PLUGIN_TEMP_UNAVAILABLE (-999)
// Store a dedicated weather/location temperature in °C (idx 0..4), or <= PLUGIN_TEMP_UNAVAILABLE.
void metrics_set_plugin_temperature(int idx, int temp_c);

#define COMPLICATION_SLOTS 5
// Complication percent: 0-100, or COMPLICATION_UNSUPPORTED / COMPLICATION_NO_PERMISSION.
#define COMPLICATION_UNSUPPORTED  (-1)
#define COMPLICATION_NO_PERMISSION (-2)

// Store a complication slot's display value (slot is 1-based) and persist it.
void metrics_set_complication(int slot, int percent, const char *label);

// Restore any cached values loaded from persistent storage.
void metrics_restore_cached_values(void);

// Fetch a fresh MetricResult for the given option using the configured [min_val, max_val] range.
MetricResult metrics_fetch(MetricOption option, int min_val, int max_val);
