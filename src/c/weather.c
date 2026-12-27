#include <pebble.h>
#include "weather.h"
#include "constants.h"

static bool   s_has_temperature_data = false;
static bool   s_has_condition_data   = false;
static int    s_temperature = 0;
static int    s_condition   = -1;
static time_t s_last_fetch_time = 0;

bool weather_has_data(void) {
  return s_has_temperature_data || s_has_condition_data;
}

bool weather_is_stale(int interval_minutes) {
  if (!weather_has_data()) return true;
  if (interval_minutes <= 0) return false;
  if (s_last_fetch_time <= 0) return true;
  return (time(NULL) - s_last_fetch_time) >= (time_t)interval_minutes * 60;
}

static void record_fetch_time(void) {
  s_last_fetch_time = time(NULL);
  persist_write_int(PERSIST_KEY_CACHED_WEATHER_TIME, (int)s_last_fetch_time);
}

bool weather_set_temperature(int temp) {
  record_fetch_time();
  if (s_has_temperature_data && s_temperature == temp) return false;
  s_temperature = temp;
  s_has_temperature_data = true;
  persist_write_int(PERSIST_KEY_CACHED_WEATHER_TEMP, temp);
  return true;
}

bool weather_set_condition(int cond) {
  record_fetch_time();
  if (s_has_condition_data && s_condition == cond) return false;
  s_condition = cond;
  s_has_condition_data = true;
  persist_write_int(PERSIST_KEY_CACHED_WEATHER_COND, cond);
  return true;
}

bool weather_has_temperature_data(void) {
  return s_has_temperature_data;
}

bool weather_has_condition_data(void) {
  return s_has_condition_data;
}

void weather_restore_cached_data(void) {
  if (persist_exists(PERSIST_KEY_CACHED_WEATHER_TEMP)) {
    s_temperature = persist_read_int(PERSIST_KEY_CACHED_WEATHER_TEMP);
    s_has_temperature_data = true;
  }
  if (persist_exists(PERSIST_KEY_CACHED_WEATHER_COND)) {
    int cond = persist_read_int(PERSIST_KEY_CACHED_WEATHER_COND);
    if (cond >= 0 && cond <= 7) {
      s_condition = cond;
      s_has_condition_data = true;
    }
  }
  if (persist_exists(PERSIST_KEY_CACHED_WEATHER_TIME)) {
    s_last_fetch_time = (time_t)persist_read_int(PERSIST_KEY_CACHED_WEATHER_TIME);
  }
}

int weather_get_temperature(void) {
  return s_temperature;
}

int weather_get_condition(void) {
  return s_condition;
}
