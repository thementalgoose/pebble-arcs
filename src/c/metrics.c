#include <pebble.h>
#include <string.h>
#include "metrics.h"
#include "constants.h"
#include "settings.h"
#include "utils/utils.h"
#include "weather.h"

typedef struct {
  SlotDataType type;
  int          value;
  char         text[64];
} RemoteSlotData;

static RemoteSlotData s_slot_data[INDICATOR_COUNT];
static int s_cached_heart_rate = -1;

// ---------------------------------------------------------------------------
// Remote slot persistence
// ---------------------------------------------------------------------------

bool metrics_set_slot_data(IndicatorSlot slot, SlotDataType type, int value, const char *text) {
  if (slot >= INDICATOR_COUNT) return false;
  char buf[64];
  snprintf(buf, sizeof(buf), "%s", text ? text : "");

  RemoteSlotData *d = &s_slot_data[slot];
  if (d->type == type && d->value == value && strcmp(d->text, buf) == 0) return false;

  d->type = type;
  d->value = value;
  snprintf(d->text, sizeof(d->text), "%s", buf);

  persist_write_int(PERSIST_KEY_SLOT_TYPE_BASE + slot, (int)type);
  persist_write_int(PERSIST_KEY_SLOT_VAL_BASE + slot, value);
  persist_write_string(PERSIST_KEY_SLOT_TEXT_BASE + slot, buf);
  return true;
}

void metrics_clear_slot_data(IndicatorSlot slot) {
  metrics_set_slot_data(slot, SLOT_DATA_UNAVAILABLE, 0, "");
}

static void metrics_cache_heart_rate(int bpm) {
  if (s_cached_heart_rate != -1 && s_cached_heart_rate == bpm) return;
  s_cached_heart_rate = bpm;
  persist_write_int(PERSIST_KEY_CACHED_HEART_RATE, bpm);
}

void metrics_restore_cached_values(void) {
  for (int i = 0; i < INDICATOR_COUNT; i++) {
    RemoteSlotData *d = &s_slot_data[i];
    d->type = SLOT_DATA_UNAVAILABLE;
    d->value = 0;
    d->text[0] = '\0';

    if (persist_exists(PERSIST_KEY_SLOT_TYPE_BASE + i)) {
      int t = persist_read_int(PERSIST_KEY_SLOT_TYPE_BASE + i);
      if (t >= SLOT_DATA_UNAVAILABLE && t <= SLOT_DATA_BOOL) {
        d->type = (SlotDataType)t;
      }
      d->value = persist_read_int_default(PERSIST_KEY_SLOT_VAL_BASE + i, 0);
      if (persist_exists(PERSIST_KEY_SLOT_TEXT_BASE + i)) {
        persist_read_string(PERSIST_KEY_SLOT_TEXT_BASE + i, d->text, sizeof(d->text));
      }
    }
  }

  int stored_hr = persist_read_int_default(PERSIST_KEY_CACHED_HEART_RATE, -1);
  s_cached_heart_rate = (stored_hr > 0) ? stored_hr : -1;
}

// ---------------------------------------------------------------------------
// Health & formatting helpers
// ---------------------------------------------------------------------------

static int health_sum_today(HealthMetric metric) {
  HealthServiceAccessibilityMask mask =
    health_service_metric_accessible(metric, time_start_of_today(), time(NULL));
  return (mask & HealthServiceAccessibilityMaskAvailable)
    ? (int)health_service_sum_today(metric) : 0;
}

static int health_peek_current(HealthMetric metric) {
  HealthServiceAccessibilityMask mask =
    health_service_metric_accessible(metric, time(NULL), time(NULL));
  return (mask & HealthServiceAccessibilityMaskAvailable)
    ? (int)health_service_peek_current_value(metric) : -1;
}

static void format_temperature(MetricResult *r, int temp_c, int min_val, int max_val) {
  bool celsius = settings_weather_use_celsius();
  int temp = celsius ? temp_c : (temp_c * 9 / 5 + 32);
  snprintf(r->label, sizeof(r->label), "%d%s", temp, celsius ? "°C" : "°F");
  r->percent = percent_in_range(temp, min_val, max_val);
}

static void format_remote_slot(MetricResult *r, IndicatorSlot slot, int min_val, int max_val) {
  if (slot >= INDICATOR_COUNT) return;
  const RemoteSlotData *d = &s_slot_data[slot];

  switch (d->type) {
    case SLOT_DATA_NUMBER:
      format_compact_number(r->label, sizeof(r->label), d->value, d->text);
      r->percent = percent_in_range(d->value, min_val, max_val);
      break;
    case SLOT_DATA_TEMP_C:
      format_temperature(r, d->value, min_val, max_val);
      break;
    case SLOT_DATA_PERCENT:
      if (d->text[0] != '\0') {
        snprintf(r->label, sizeof(r->label), "%s", d->text);
      }
      r->percent = CLAMP(d->value, 0, 100);
      break;
    case SLOT_DATA_BOOL:
      snprintf(r->label, sizeof(r->label), "%s",
               d->text[0] != '\0' ? d->text : (d->value ? "On" : "Off"));
      r->percent = d->value ? 100 : 0;
      break;
    case SLOT_DATA_UNAVAILABLE:
    case SLOT_DATA_NO_PERMISSION:
    default:
      break;
  }
}

// ---------------------------------------------------------------------------
// Fetch
// ---------------------------------------------------------------------------

MetricResult metrics_fetch(IndicatorSlot slot, MetricOption option, int min_val, int max_val) {
  MetricResult r;
  snprintf(r.label, sizeof(r.label), "-");
  r.percent = 0;

  switch (option) {
    case METRIC_WEEK: {
      time_t now = time(NULL);
      int week = localtime(&now)->tm_yday / 7 + 1;
      snprintf(r.label, sizeof(r.label), "%d", week);
      r.percent = percent_in_range(week, min_val, max_val);
      break;
    }
    case METRIC_WEEKDAY: {
      time_t now = time(NULL);
      int wday = localtime(&now)->tm_wday;
      static const char *day_labels[] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
      snprintf(r.label, sizeof(r.label), "%s", day_labels[wday]);
      int day_of_week = (wday == 0) ? 7 : wday;
      r.percent = percent_in_range(day_of_week, min_val, max_val);
      break;
    }
    case METRIC_MONTH: {
      time_t now = time(NULL);
      int month = localtime(&now)->tm_mon + 1;
      snprintf(r.label, sizeof(r.label), "%d", month);
      r.percent = percent_in_range(month, min_val, max_val);
      break;
    }
    case METRIC_DAY: {
      time_t now = time(NULL);
      int day = localtime(&now)->tm_mday;
      snprintf(r.label, sizeof(r.label), "%d", day);
      r.percent = percent_in_range(day, min_val, max_val);
      break;
    }
    case METRIC_BATTERY: {
      BatteryChargeState state = battery_state_service_peek();
      snprintf(r.label, sizeof(r.label), "%d%%", state.charge_percent);
      r.percent = percent_in_range(state.charge_percent, min_val, max_val);
      break;
    }
    case METRIC_HEART_RATE: {
      int bpm = health_peek_current(HealthMetricHeartRateBPM);
      if (bpm > 0) {
        metrics_cache_heart_rate(bpm);
      } else if (s_cached_heart_rate > 0) {
        bpm = s_cached_heart_rate;
      }
      if (bpm > 0) {
        snprintf(r.label, sizeof(r.label), "%d", bpm);
        r.percent = percent_in_range(bpm, min_val, max_val);
      }
      break;
    }
    case METRIC_STEPS: {
      int steps = health_sum_today(HealthMetricStepCount);
      format_compact_number(r.label, sizeof(r.label), steps, "");
      r.percent = percent_in_range(steps, min_val, max_val);
      break;
    }
    case METRIC_DISTANCE: {
      int meters = health_sum_today(HealthMetricWalkedDistanceMeters);
      if (meters > 9999) {
        format_compact_number(r.label, sizeof(r.label), meters, "");
      } else if (meters >= 1000) {
        snprintf(r.label, sizeof(r.label), "%d.%dk", meters / 1000, (meters % 1000) / 100);
      } else {
        snprintf(r.label, sizeof(r.label), "%dm", meters);
      }
      r.percent = percent_in_range(meters, min_val, max_val);
      break;
    }
    case METRIC_CALORIES: {
      int kcal = health_sum_today(HealthMetricActiveKCalories);
      format_compact_number(r.label, sizeof(r.label), kcal, "");
      r.percent = percent_in_range(kcal, min_val, max_val);
      break;
    }
    case METRIC_TEMPERATURE: {
      if (weather_has_temperature_data()) {
        format_temperature(&r, weather_get_temperature(), min_val, max_val);
      }
      break;
    }
    case METRIC_WEATHER_CONDITION: {
      if (weather_has_condition_data()) {
        static const char *condition_labels[] = {
          "CLR", "CLD", "OVR", "FOG", "DRZZ", "RAIN", "SNOW", "STRM"
        };
        int cond = weather_get_condition();
        if (cond >= 0 && cond <= 7) {
          snprintf(r.label, sizeof(r.label), "%s", condition_labels[cond]);
          r.percent = percent_in_range(7 - cond, min_val, max_val);
        }
      }
      break;
    }
    case METRIC_PHONE_BATTERY:
    case METRIC_COMPLICATION_1:
    case METRIC_COMPLICATION_2:
    case METRIC_COMPLICATION_3:
    case METRIC_COMPLICATION_4:
    case METRIC_COMPLICATION_5:
    case METRIC_PHONE_CELL:
    case METRIC_PHONE_WIFI:
    case METRIC_PHONE_MOBILE_DATA:
    case METRIC_PLUGIN_TEMPERATURE:
    case METRIC_PLUGIN_FEELS_LIKE:
    case METRIC_PLUGIN_HIGH:
    case METRIC_PLUGIN_LOW:
    case METRIC_PLUGIN_HOURLY_TEMP:
    case METRIC_MUSIC_PLAYING:
    case METRIC_MUSIC_TITLE:
    case METRIC_MUSIC_ARTIST:
    case METRIC_MUSIC_ALBUM:
    case METRIC_NOTIF_NAME:
    case METRIC_NOTIF_BODY:
    case METRIC_NOTIF_APP:
    case METRIC_PLUGIN_CONDITION:
    case METRIC_PLUGIN_CONDITION_CODE:
      format_remote_slot(&r, slot, min_val, max_val);
      break;
    default:
      break;
  }
  return r;
}
