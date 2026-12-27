#pragma once
#include <pebble.h>
#include "layers/indicators.h"

// Option values — must match the `options` array in src/pkjs/config.js
typedef enum {
  METRIC_NONE                  = -1,
  METRIC_WEEK                  = 0,
  METRIC_WEEKDAY               = 1,
  METRIC_MONTH                 = 2,
  METRIC_DAY                   = 3,
  METRIC_BATTERY               = 4,
  METRIC_HEART_RATE            = 5,
  METRIC_STEPS                 = 6,
  METRIC_DISTANCE              = 7,
  METRIC_CALORIES              = 8,
  METRIC_TEMPERATURE           = 9,
  METRIC_WEATHER_CONDITION     = 10,
  METRIC_PHONE_BATTERY         = 11,
  METRIC_COMPLICATION_1        = 12,
  METRIC_COMPLICATION_2        = 13,
  METRIC_COMPLICATION_3        = 14,
  METRIC_COMPLICATION_4        = 15,
  METRIC_COMPLICATION_5        = 16,
  METRIC_PHONE_CELL            = 17,
  METRIC_PHONE_WIFI            = 18,
  METRIC_PHONE_MOBILE_DATA     = 19,
  METRIC_PLUGIN_TEMPERATURE    = 20,
  METRIC_PLUGIN_FEELS_LIKE     = 21,
  METRIC_PLUGIN_HIGH           = 22,
  METRIC_PLUGIN_LOW            = 23,
  METRIC_PLUGIN_HOURLY_TEMP    = 24,
  METRIC_MUSIC_PLAYING         = 25,
  METRIC_MUSIC_TITLE           = 26,
  METRIC_MUSIC_ARTIST          = 27,
  METRIC_MUSIC_ALBUM           = 28,
  METRIC_NOTIF_NAME            = 29,
  METRIC_NOTIF_BODY            = 30,
  METRIC_NOTIF_APP             = 31,
  METRIC_PLUGIN_CONDITION      = 32,
  METRIC_PLUGIN_CONDITION_CODE = 33,
  METRIC_OPTION_MAX            = METRIC_PLUGIN_CONDITION_CODE,
} MetricOption;

typedef enum {
  SLOT_DATA_UNAVAILABLE   = 0,
  SLOT_DATA_NO_PERMISSION = 1,
  SLOT_DATA_NUMBER        = 2, // value = raw int, text = unit/suffix (e.g. "%", "")
  SLOT_DATA_TEMP_C        = 3, // value = raw int °C (watch converts to °F if needed)
  SLOT_DATA_PERCENT       = 4, // value = 0..100, text = display label
  SLOT_DATA_BOOL          = 5, // value = 0/1, text = optional label ("On"/"Off")
} SlotDataType;

typedef struct {
  char label[64];
  int  percent;
} MetricResult;

// Store raw remote data for an indicator slot (0..4) and persist it.
// Returns true if the stored data changed.
bool metrics_set_slot_data(IndicatorSlot slot, SlotDataType type, int value, const char *text);

// Reset a slot's cached remote data (e.g. when its configured option changes).
void metrics_clear_slot_data(IndicatorSlot slot);

// Restore cached slot values and heart rate from persistent storage.
void metrics_restore_cached_values(void);

// Compute a MetricResult for the given slot & option using [min_val, max_val].
MetricResult metrics_fetch(IndicatorSlot slot, MetricOption option, int min_val, int max_val);
