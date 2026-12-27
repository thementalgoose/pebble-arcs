#include <pebble.h>
#include <message_keys.auto.h>
#include "settings.h"
#include "constants.h"
#include "utils/utils.h"

GColor g_color_background;
GColor g_color_bar;
GColor g_color_hour;
GColor g_color_minute;
GColor g_color_indicator;
GColor g_color_battery_bg;
GColor g_color_battery_fg;

static struct {
  bool dark_theme;
  bool quiet_time_indicator;
  bool disconnect_indicator;
  bool outlined_arcs;
  bool show_indicator_text;
  bool animate_indicators;
  bool standalone_battery;
  bool dot_battery;
  int  indicator_width;
  bool weather_use_celsius;
  int  weather_update_interval;
} s_cfg;

static void apply_theme_colors(bool dark) {
  if (dark) {
    g_color_background = GColorBlack;
    g_color_bar        = GColorWhite;
    g_color_hour       = GColorWhite;
    g_color_minute     = GColorLightGray;
    g_color_indicator  = GColorWhite;
    g_color_battery_bg = GColorDarkGray;
    g_color_battery_fg = GColorLightGray;
  } else {
    g_color_background = GColorWhite;
    g_color_bar        = GColorBlack;
    g_color_hour       = GColorBlack;
    g_color_minute     = GColorDarkGray;
    g_color_indicator  = GColorBlack;
    g_color_battery_bg = GColorLightGray;
    g_color_battery_fg = GColorDarkGray;
  }
}

static int sanitize_width(int width) {
  return (width < 1 || width >= 25) ? DEFAULT_INDICATOR_WIDTH : width;
}

void settings_load(void) {
  s_cfg.dark_theme              = persist_read_bool_default(MESSAGE_KEY_DarkTheme, true);
  s_cfg.quiet_time_indicator    = persist_read_bool_default(MESSAGE_KEY_QuietTimeIndicator, true);
  s_cfg.disconnect_indicator    = persist_read_bool_default(MESSAGE_KEY_DisconnectIndicator, true);
  s_cfg.outlined_arcs           = persist_read_bool_default(MESSAGE_KEY_OutlinedArcs, PBL_IF_COLOR_ELSE(false, true));
  s_cfg.show_indicator_text     = persist_read_bool_default(MESSAGE_KEY_ShowIndicatorText, true);
  s_cfg.animate_indicators      = persist_read_bool_default(MESSAGE_KEY_AnimateIndicators, false);
  s_cfg.standalone_battery      = persist_read_bool_default(MESSAGE_KEY_STANDALONE_BATTERY_INDICATOR, false);
  s_cfg.dot_battery             = persist_read_bool_default(MESSAGE_KEY_DOT_BATTERY_INDICATOR, DEFAULT_DOT_BATTERY_INDICATOR);
  s_cfg.indicator_width         = sanitize_width(persist_read_int_default(MESSAGE_KEY_IndicatorWidth, DEFAULT_INDICATOR_WIDTH));
  s_cfg.weather_use_celsius     = persist_read_bool_default(MESSAGE_KEY_WeatherUseCelsius, true);
  s_cfg.weather_update_interval = persist_read_int_default(MESSAGE_KEY_WeatherUpdateInterval, 60);

  apply_theme_colors(s_cfg.dark_theme);
}

typedef struct {
  uint32_t key;
  bool    *field;
  uint32_t flag;
} BoolSettingDef;

uint32_t settings_handle_inbox(DictionaryIterator *iter) {
  uint32_t changed = SETTINGS_CHANGED_NONE;

  const BoolSettingDef bool_defs[] = {
    { MESSAGE_KEY_DarkTheme,                    &s_cfg.dark_theme,           SETTINGS_CHANGED_THEME        },
    { MESSAGE_KEY_QuietTimeIndicator,           &s_cfg.quiet_time_indicator, SETTINGS_CHANGED_INDICATORS   },
    { MESSAGE_KEY_DisconnectIndicator,          &s_cfg.disconnect_indicator, SETTINGS_CHANGED_INDICATORS   },
    { MESSAGE_KEY_OutlinedArcs,                 &s_cfg.outlined_arcs,        SETTINGS_CHANGED_INDICATORS   },
    { MESSAGE_KEY_ShowIndicatorText,            &s_cfg.show_indicator_text,  SETTINGS_CHANGED_INDICATORS   },
    { MESSAGE_KEY_AnimateIndicators,            &s_cfg.animate_indicators,   SETTINGS_CHANGED_NONE         },
    { MESSAGE_KEY_STANDALONE_BATTERY_INDICATOR, &s_cfg.standalone_battery,   SETTINGS_CHANGED_BATTERY      },
    { MESSAGE_KEY_DOT_BATTERY_INDICATOR,        &s_cfg.dot_battery,          SETTINGS_CHANGED_DESIGN       },
    { MESSAGE_KEY_WeatherUseCelsius,            &s_cfg.weather_use_celsius,  SETTINGS_CHANGED_WEATHER_UNIT },
  };

  for (size_t i = 0; i < sizeof(bool_defs) / sizeof(bool_defs[0]); i++) {
    Tuple *t = dict_find(iter, bool_defs[i].key);
    if (t) {
      bool val = (tuple_to_int(t) != 0);
      if (*bool_defs[i].field != val) {
        *bool_defs[i].field = val;
        persist_write_bool(bool_defs[i].key, val);
        changed |= bool_defs[i].flag;
      }
    }
  }

  if (changed & SETTINGS_CHANGED_THEME) {
    apply_theme_colors(s_cfg.dark_theme);
  }

  Tuple *t = dict_find(iter, MESSAGE_KEY_IndicatorWidth);
  if (t) {
    int width = sanitize_width(tuple_to_int(t));
    if (s_cfg.indicator_width != width) {
      s_cfg.indicator_width = width;
      persist_write_int(MESSAGE_KEY_IndicatorWidth, width);
      changed |= SETTINGS_CHANGED_INDICATORS | SETTINGS_CHANGED_DESIGN;
    }
  }

  t = dict_find(iter, MESSAGE_KEY_WeatherUpdateInterval);
  if (t) {
    int interval = tuple_to_int(t);
    if (s_cfg.weather_update_interval != interval) {
      s_cfg.weather_update_interval = interval;
      persist_write_int(MESSAGE_KEY_WeatherUpdateInterval, interval);
    }
  }

  return changed;
}

bool settings_dark_theme(void)            { return s_cfg.dark_theme; }
bool settings_quiet_time_indicator(void)  { return s_cfg.quiet_time_indicator; }
bool settings_disconnect_indicator(void)  { return s_cfg.disconnect_indicator; }
bool settings_outlined_arcs(void)         { return s_cfg.outlined_arcs; }
bool settings_show_indicator_text(void)   { return s_cfg.show_indicator_text; }
bool settings_animate_indicators(void)    { return s_cfg.animate_indicators; }
bool settings_standalone_battery(void)    { return s_cfg.standalone_battery; }
bool settings_dot_battery(void)           { return s_cfg.dot_battery; }
int  settings_indicator_width(void)       { return s_cfg.indicator_width; }
bool settings_weather_use_celsius(void)   { return s_cfg.weather_use_celsius; }
int  settings_weather_update_interval(void) { return s_cfg.weather_update_interval; }

int settings_indicator_border(void) {
  int border = (s_cfg.indicator_width * ARC_BORDER + DEFAULT_INDICATOR_WIDTH / 2) / DEFAULT_INDICATOR_WIDTH;
  return (border < 1) ? 1 : border;
}
