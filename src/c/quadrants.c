#include <pebble.h>
#include "quadrants.h"
#include "metrics.h"
#include "layers/indicators.h"
#include "constants.h"
#include "utils/utils.h"

typedef struct {
  uint32_t opt_key;
  uint32_t col_key;
  uint32_t min_key;
  uint32_t max_key;
  int      def_opt;
} SlotKeys;

static SlotKeys slot_keys_for(IndicatorSlot slot) {
  switch (slot) {
    case INDICATOR_1: return (SlotKeys){ MESSAGE_KEY_TopLeft_Option,     MESSAGE_KEY_TopLeft_Colour,     MESSAGE_KEY_TopLeft_Min,     MESSAGE_KEY_TopLeft_Max,     METRIC_DAY };
    case INDICATOR_2: return (SlotKeys){ MESSAGE_KEY_TopRight_Option,    MESSAGE_KEY_TopRight_Colour,    MESSAGE_KEY_TopRight_Min,    MESSAGE_KEY_TopRight_Max,    METRIC_WEEKDAY };
    case INDICATOR_3: return (SlotKeys){ MESSAGE_KEY_BottomLeft_Option,  MESSAGE_KEY_BottomLeft_Colour,  MESSAGE_KEY_BottomLeft_Min,  MESSAGE_KEY_BottomLeft_Max,  METRIC_BATTERY };
    case INDICATOR_4: return (SlotKeys){ MESSAGE_KEY_BottomRight_Option, MESSAGE_KEY_BottomRight_Colour, MESSAGE_KEY_BottomRight_Min, MESSAGE_KEY_BottomRight_Max, METRIC_WEEK };
    default:          return (SlotKeys){ MESSAGE_KEY_Bottom_Option,      0,                              MESSAGE_KEY_Bottom_Min,      MESSAGE_KEY_Bottom_Max,      METRIC_NONE };
  }
}

// Default bounds per option — must match src/pkjs/indicators.json
static void default_bounds_for(int option, int *min_out, int *max_out) {
  switch (option) {
    case METRIC_WEEK:              *min_out = 0;  *max_out = 52;   break;
    case METRIC_WEEKDAY:           *min_out = 0;  *max_out = 7;    break;
    case METRIC_MONTH:             *min_out = 0;  *max_out = 12;   break;
    case METRIC_DAY:               *min_out = 0;  *max_out = 31;   break;
    case METRIC_HEART_RATE:        *min_out = 40; *max_out = 100;  break;
    case METRIC_STEPS:             *min_out = 0;  *max_out = 5000; break;
    case METRIC_DISTANCE:          *min_out = 0;  *max_out = 5000; break;
    case METRIC_CALORIES:          *min_out = 0;  *max_out = 2000; break;
    case METRIC_TEMPERATURE:
    case METRIC_PLUGIN_TEMPERATURE:
    case METRIC_PLUGIN_FEELS_LIKE:
    case METRIC_PLUGIN_HIGH:
    case METRIC_PLUGIN_LOW:
    case METRIC_PLUGIN_HOURLY_TEMP: *min_out = 5;  *max_out = 35;   break;
    case METRIC_WEATHER_CONDITION: *min_out = 0;  *max_out = 7;    break;
    default:                       *min_out = 0;  *max_out = 100;  break;
  }
}

static int    s_options[INDICATOR_COUNT];
static GColor s_colors[INDICATOR_ARC_COUNT];
static int    s_min[INDICATOR_COUNT];
static int    s_max[INDICATOR_COUNT];
static bool   s_bottom_visible = false;

static bool is_valid_option(IndicatorSlot slot, int option) {
  if (slot == INDICATOR_5 && option == METRIC_NONE) return true;
  return option >= METRIC_WEEK && option <= METRIC_OPTION_MAX;
}

void quadrants_load(void) {
  const GColor k_default_colors[INDICATOR_ARC_COUNT] = {
    [INDICATOR_1] = DEFAULT_ARC_COLOR_NW,
    [INDICATOR_2] = DEFAULT_ARC_COLOR_NE,
    [INDICATOR_3] = DEFAULT_ARC_COLOR_SW,
    [INDICATOR_4] = DEFAULT_ARC_COLOR_SE,
  };

  for (int i = 0; i < INDICATOR_COUNT; i++) {
    IndicatorSlot slot = (IndicatorSlot)i;
    SlotKeys keys = slot_keys_for(slot);
    int opt = persist_exists(keys.opt_key) ? persist_read_int(keys.opt_key) : keys.def_opt;
    s_options[i] = is_valid_option(slot, opt) ? opt : keys.def_opt;

    int def_min, def_max;
    default_bounds_for(s_options[i], &def_min, &def_max);
    s_min[i] = persist_exists(keys.min_key) ? persist_read_int(keys.min_key) : def_min;
    s_max[i] = persist_exists(keys.max_key) ? persist_read_int(keys.max_key) : def_max;

    if (i < INDICATOR_ARC_COUNT) {
      s_colors[i] = persist_exists(keys.col_key)
        ? (GColor){ .argb = (uint8_t)persist_read_int(keys.col_key) }
        : k_default_colors[i];
    }
  }
}

static uint32_t category_for_option(int option) {
  switch (option) {
    case METRIC_WEEK:
    case METRIC_WEEKDAY:
    case METRIC_MONTH:
    case METRIC_DAY:
      return QUAD_CAT_DATE;
    case METRIC_BATTERY:
      return QUAD_CAT_BATTERY;
    case METRIC_HEART_RATE:
      return QUAD_CAT_HEALTH_HR;
    case METRIC_STEPS:
    case METRIC_DISTANCE:
    case METRIC_CALORIES:
      return QUAD_CAT_HEALTH_ACTIVITY;
    case METRIC_TEMPERATURE:
    case METRIC_WEATHER_CONDITION:
      return QUAD_CAT_WEATHER;
    case METRIC_NONE:
      return 0;
    default:
      return QUAD_CAT_REMOTE;
  }
}

void quadrants_render_category(uint32_t category_mask) {
  for (int i = 0; i < INDICATOR_ARC_COUNT; i++) {
    if ((category_for_option(s_options[i]) & category_mask) == 0) continue;
    IndicatorSlot slot = (IndicatorSlot)i;
    MetricResult r = metrics_fetch(slot, (MetricOption)s_options[i], s_min[i], s_max[i]);
    indicators_set(slot, r.label, r.percent, s_colors[i]);
  }
  if (s_options[INDICATOR_5] == METRIC_NONE) {
    if (s_bottom_visible) {
      s_bottom_visible = false;
      indicators_set_bottom("");
    }
  } else if ((category_for_option(s_options[INDICATOR_5]) & category_mask) != 0) {
    MetricResult r = metrics_fetch(INDICATOR_5, (MetricOption)s_options[INDICATOR_5], s_min[INDICATOR_5], s_max[INDICATOR_5]);
    s_bottom_visible = !str_is_blank_or_placeholder(r.label);
    indicators_set_bottom(s_bottom_visible ? r.label : "");
  }
}

void quadrants_render_all(void) {
  quadrants_render_category(QUAD_CAT_ALL);
}

bool quadrants_set_option(IndicatorSlot slot, int option) {
  if (slot >= INDICATOR_COUNT) return false;
  SlotKeys keys = slot_keys_for(slot);
  if (!is_valid_option(slot, option)) option = keys.def_opt;
  if (s_options[slot] == option) return false;
  metrics_clear_slot_data(slot);
  s_options[slot] = option;
  persist_write_int(keys.opt_key, option);
  return true;
}

bool quadrants_has_weather_metric(void) {
  for (int i = 0; i < INDICATOR_COUNT; i++) {
    if (s_options[i] == METRIC_TEMPERATURE || s_options[i] == METRIC_WEATHER_CONDITION) {
      return true;
    }
  }
  return false;
}

bool quadrants_has_health_metric(void) {
  for (int i = 0; i < INDICATOR_COUNT; i++) {
    if (category_for_option(s_options[i]) & QUAD_CAT_HEALTH) return true;
  }
  return false;
}

bool quadrants_has_battery_metric(void) {
  for (int i = 0; i < INDICATOR_COUNT; i++) {
    if (s_options[i] == METRIC_BATTERY) return true;
  }
  return false;
}

bool quadrants_set_color(IndicatorSlot slot, GColor color) {
  if (slot >= INDICATOR_ARC_COUNT) return false;
  if (s_colors[slot].argb == color.argb) return false;
  s_colors[slot] = color;
  persist_write_int(slot_keys_for(slot).col_key, color.argb);
  return true;
}

bool quadrants_set_min(IndicatorSlot slot, int min_val) {
  if (slot >= INDICATOR_COUNT) return false;
  if (s_min[slot] == min_val) return false;
  s_min[slot] = min_val;
  persist_write_int(slot_keys_for(slot).min_key, min_val);
  return true;
}

bool quadrants_set_max(IndicatorSlot slot, int max_val) {
  if (slot >= INDICATOR_COUNT) return false;
  if (s_max[slot] == max_val) return false;
  s_max[slot] = max_val;
  persist_write_int(slot_keys_for(slot).max_key, max_val);
  return true;
}

bool quadrants_has_bottom_indicator(void) {
  return s_bottom_visible;
}
