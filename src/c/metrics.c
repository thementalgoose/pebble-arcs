#include <pebble.h>
#include <string.h>
#include "metrics.h"
#include "constants.h"
#include "weather.h"

static int s_cached_heart_rate = -1;
static int s_phone_battery = -1;

static int  s_comp_pct[COMPLICATION_SLOTS + 1];
static char s_comp_label[COMPLICATION_SLOTS + 1][64];

static int  s_phone_state_pct[PHONE_STATE_SLOTS];
static char s_phone_state_label[PHONE_STATE_SLOTS][64];

static int  s_plugin_temp[PLUGIN_TEMP_SLOTS];
static bool s_plugin_temp_valid[PLUGIN_TEMP_SLOTS];

static int  s_extra_plugin_pct[EXTRA_PLUGIN_SLOTS];
static char s_extra_plugin_label[EXTRA_PLUGIN_SLOTS][64];

static void set_display_slot(int *pct_out, char *label_out, size_t label_sz,
                             uint32_t pct_key, uint32_t label_key,
                             int percent, const char *label) {
  if (percent > 100) percent = 100;
  if (percent < COMPLICATION_NO_PERMISSION) percent = COMPLICATION_UNSUPPORTED;
  char buf[64];
  snprintf(buf, sizeof(buf), "%s", label ? label : "");
  if (*pct_out == percent && strcmp(label_out, buf) == 0) return;
  *pct_out = percent;
  snprintf(label_out, label_sz, "%s", buf);
  persist_write_int(pct_key, percent);
  persist_write_string(label_key, buf);
}

void metrics_set_complication(int slot, int percent, const char *label) {
  if (slot < 1 || slot > COMPLICATION_SLOTS) return;
  set_display_slot(&s_comp_pct[slot], s_comp_label[slot], sizeof(s_comp_label[slot]),
                   PERSIST_KEY_COMPLICATION_PCT_BASE + slot,
                   PERSIST_KEY_COMPLICATION_LABEL_BASE + slot,
                   percent, label);
}

void metrics_set_phone_state(int idx, int percent, const char *label) {
  if (idx < 0 || idx >= PHONE_STATE_SLOTS) return;
  set_display_slot(&s_phone_state_pct[idx], s_phone_state_label[idx],
                   sizeof(s_phone_state_label[idx]),
                   PERSIST_KEY_PHONE_STATE_PCT_BASE + idx,
                   PERSIST_KEY_PHONE_STATE_LABEL_BASE + idx,
                   percent, label);
}

void metrics_set_plugin_temperature(int idx, int temp_c) {
  if (idx < 0 || idx >= PLUGIN_TEMP_SLOTS) return;
  bool valid = temp_c > PLUGIN_TEMP_UNAVAILABLE;
  if (s_plugin_temp_valid[idx] == valid && (!valid || s_plugin_temp[idx] == temp_c)) return;
  s_plugin_temp_valid[idx] = valid;
  s_plugin_temp[idx] = valid ? temp_c : PLUGIN_TEMP_UNAVAILABLE;
  persist_write_int(PERSIST_KEY_PLUGIN_TEMP_BASE + idx, s_plugin_temp[idx]);
}

void metrics_set_extra_plugin(int idx, int percent, const char *label) {
  if (idx < 0 || idx >= EXTRA_PLUGIN_SLOTS) return;
  set_display_slot(&s_extra_plugin_pct[idx], s_extra_plugin_label[idx],
                   sizeof(s_extra_plugin_label[idx]),
                   PERSIST_KEY_EXTRA_PLUGIN_PCT_BASE + idx,
                   PERSIST_KEY_EXTRA_PLUGIN_LABEL_BASE + idx,
                   percent, label);
}

void metrics_set_phone_battery(int percent) {
  if (percent > 100) percent = 100;
  if (percent < 0) percent = -1;
  if (percent == s_phone_battery) return;
  s_phone_battery = percent;
  persist_write_int(PERSIST_KEY_CACHED_PHONE_BATTERY, percent);
}

static void metrics_cache_heart_rate(int bpm) {
  if (s_cached_heart_rate != -1 && s_cached_heart_rate == bpm) return;
  s_cached_heart_rate = bpm;
  persist_write_int(PERSIST_KEY_CACHED_HEART_RATE, bpm);
}

static void restore_display_slot(int *pct_out, char *label_out, size_t label_sz,
                                 uint32_t pct_key, uint32_t label_key) {
  *pct_out = COMPLICATION_UNSUPPORTED;
  snprintf(label_out, label_sz, "-");
  if (persist_exists(pct_key) && persist_exists(label_key)) {
    *pct_out = persist_read_int(pct_key);
    persist_read_string(label_key, label_out, label_sz);
  }
}

void metrics_restore_cached_values(void) {
  for (int s = 1; s <= COMPLICATION_SLOTS; s++) {
    restore_display_slot(&s_comp_pct[s], s_comp_label[s], sizeof(s_comp_label[s]),
                         PERSIST_KEY_COMPLICATION_PCT_BASE + s,
                         PERSIST_KEY_COMPLICATION_LABEL_BASE + s);
  }
  for (int i = 0; i < PHONE_STATE_SLOTS; i++) {
    restore_display_slot(&s_phone_state_pct[i], s_phone_state_label[i],
                         sizeof(s_phone_state_label[i]),
                         PERSIST_KEY_PHONE_STATE_PCT_BASE + i,
                         PERSIST_KEY_PHONE_STATE_LABEL_BASE + i);
  }
  for (int i = 0; i < PLUGIN_TEMP_SLOTS; i++) {
    s_plugin_temp_valid[i] = false;
    s_plugin_temp[i] = PLUGIN_TEMP_UNAVAILABLE;
    if (persist_exists(PERSIST_KEY_PLUGIN_TEMP_BASE + i)) {
      int stored = persist_read_int(PERSIST_KEY_PLUGIN_TEMP_BASE + i);
      if (stored > PLUGIN_TEMP_UNAVAILABLE) {
        s_plugin_temp[i] = stored;
        s_plugin_temp_valid[i] = true;
      }
    }
  }
  for (int i = 0; i < EXTRA_PLUGIN_SLOTS; i++) {
    restore_display_slot(&s_extra_plugin_pct[i], s_extra_plugin_label[i],
                         sizeof(s_extra_plugin_label[i]),
                         PERSIST_KEY_EXTRA_PLUGIN_PCT_BASE + i,
                         PERSIST_KEY_EXTRA_PLUGIN_LABEL_BASE + i);
  }
  if (persist_exists(PERSIST_KEY_CACHED_PHONE_BATTERY)) {
    int stored = persist_read_int(PERSIST_KEY_CACHED_PHONE_BATTERY);
    s_phone_battery = (stored >= 0 && stored <= 100) ? stored : -1;
  }
  if (persist_exists(PERSIST_KEY_CACHED_HEART_RATE)) {
    int stored = persist_read_int(PERSIST_KEY_CACHED_HEART_RATE);
    s_cached_heart_rate = (stored > 0) ? stored : -1;
  }
}

// ---------------------------------------------------------------------------
// Health helpers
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

// ---------------------------------------------------------------------------
// Fetch
// ---------------------------------------------------------------------------

static int percent_in_range(int value, int min_val, int max_val) {
  int range = max_val - min_val;
  if (range <= 0) return 0;
  return CLAMP((value - min_val) * 100 / range, 0, 100);
}

static void format_temperature(MetricResult *r, int temp_c, int min_val, int max_val) {
  bool celsius = weather_get_use_celsius();
  int temp = celsius ? temp_c : (temp_c * 9 / 5 + 32);
  snprintf(r->label, sizeof(r->label), "%d%s", temp, celsius ? "°C" : "°F");
  r->percent = percent_in_range(temp, min_val, max_val);
}

MetricResult metrics_fetch(MetricOption option, int min_val, int max_val) {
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
      // Week starts Monday: Mon=1/7 ... Sat=6/7, Sun=7/7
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
    case METRIC_PHONE_BATTERY: {
      if (s_phone_battery >= 0) {
        snprintf(r.label, sizeof(r.label), "%d%%", s_phone_battery);
        r.percent = percent_in_range(s_phone_battery, min_val, max_val);
      }
      break;
    }
    case METRIC_COMPLICATION_1:
    case METRIC_COMPLICATION_2:
    case METRIC_COMPLICATION_3:
    case METRIC_COMPLICATION_4:
    case METRIC_COMPLICATION_5: {
      int slot = (int)option - METRIC_COMPLICATION_1 + 1;
      // Before the first value arrives the label stays "-" with an empty arc
      if (s_comp_label[slot][0] != '\0') {
        snprintf(r.label, sizeof(r.label), "%s", s_comp_label[slot]);
      }
      r.percent = (s_comp_pct[slot] >= 0) ? percent_in_range(s_comp_pct[slot], min_val, max_val) : 0;
      break;
    }
    case METRIC_PHONE_CELL:
    case METRIC_PHONE_WIFI:
    case METRIC_PHONE_MOBILE_DATA: {
      int idx = (int)option - METRIC_PHONE_CELL;
      if (s_phone_state_label[idx][0] != '\0') {
        snprintf(r.label, sizeof(r.label), "%s", s_phone_state_label[idx]);
      }
      r.percent = (s_phone_state_pct[idx] >= 0)
        ? percent_in_range(s_phone_state_pct[idx], min_val, max_val) : 0;
      break;
    }
    case METRIC_MUSIC_PLAYING:
    case METRIC_MUSIC_TITLE:
    case METRIC_MUSIC_ARTIST:
    case METRIC_MUSIC_ALBUM:
    case METRIC_NOTIF_NAME:
    case METRIC_NOTIF_BODY:
    case METRIC_NOTIF_APP: {
      int idx = (int)option - METRIC_MUSIC_PLAYING;
      if (s_extra_plugin_label[idx][0] != '\0') {
        snprintf(r.label, sizeof(r.label), "%s", s_extra_plugin_label[idx]);
      }
      r.percent = (s_extra_plugin_pct[idx] >= 0)
        ? percent_in_range(s_extra_plugin_pct[idx], min_val, max_val) : 0;
      break;
    }
    case METRIC_HEART_RATE: {
      int bpm = health_peek_current(HealthMetricHeartRateBPM);
      if (bpm > 0) {
        metrics_cache_heart_rate(bpm);
      } else if (s_cached_heart_rate > 0) {
        bpm = s_cached_heart_rate;
      }
      bool has_hr = bpm > 0;
      snprintf(r.label, sizeof(r.label), has_hr ? "%d" : "-", bpm);
      r.percent = has_hr ? percent_in_range(bpm, min_val, max_val) : 0;
      break;
    }
    case METRIC_STEPS: {
      int steps = health_sum_today(HealthMetricStepCount);
      if (steps > 9999) {
        snprintf(r.label, sizeof(r.label), "%dk", (steps + 500) / 1000);
      } else {
        snprintf(r.label, sizeof(r.label), "%d", steps);
      }
      r.percent = percent_in_range(steps, min_val, max_val);
      break;
    }
    case METRIC_DISTANCE: {
      int meters = health_sum_today(HealthMetricWalkedDistanceMeters);
      if (meters > 9999) {
        snprintf(r.label, sizeof(r.label), "%dk", (meters + 500) / 1000);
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
      if (kcal > 9999) {
        snprintf(r.label, sizeof(r.label), "%dk", (kcal + 500) / 1000);
      } else {
        snprintf(r.label, sizeof(r.label), "%d", kcal);
      }
      r.percent = percent_in_range(kcal, min_val, max_val);
      break;
    }
    case METRIC_TEMPERATURE: {
      if (weather_has_temperature_data()) {
        format_temperature(&r, weather_get_temperature(), min_val, max_val);
      }
      break;
    }
    case METRIC_PLUGIN_TEMPERATURE:
    case METRIC_PLUGIN_FEELS_LIKE:
    case METRIC_PLUGIN_HIGH:
    case METRIC_PLUGIN_LOW:
    case METRIC_PLUGIN_HOURLY_TEMP: {
      int idx = (int)option - METRIC_PLUGIN_TEMPERATURE;
      if (s_plugin_temp_valid[idx]) {
        format_temperature(&r, s_plugin_temp[idx], min_val, max_val);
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
        } else {
          snprintf(r.label, sizeof(r.label), "-");
          r.percent = 0;
        }
      } else {
        snprintf(r.label, sizeof(r.label), "-");
        r.percent = 0;
      }
      break;
    }
    default:
      break;
  }
  return r;
}
