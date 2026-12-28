#include <pebble.h>
#include <message_keys.auto.h>
#include "constants.h"
#include "layers/date.h"
#include "layers/design.h"
#include "layers/indicators.h"
#include "metrics.h"
#include "migration.h"
#include "quadrants.h"
#include "settings.h"
#include "layers/time.h"
#include "utils/utils.h"
#include "weather.h"

static Window *s_window;
static bool    s_health_sub  = false;
static bool    s_battery_sub = false;
static bool    s_conn_sub    = false;

static void tick_handler(struct tm *tick_time, TimeUnits units_changed);
static void battery_handler(BatteryChargeState state);
static void bluetooth_handler(bool connected);
static void health_handler(HealthEventType event, void *context);

static void sync_service_subscriptions(void) {
  bool need_health = quadrants_has_health_metric();
  if (need_health && !s_health_sub) {
    health_service_events_subscribe(health_handler, NULL);
    s_health_sub = true;
  } else if (!need_health && s_health_sub) {
    health_service_events_unsubscribe();
    s_health_sub = false;
  }

  bool need_battery = quadrants_has_battery_metric() ||
                      settings_standalone_battery() ||
                      settings_dot_battery();
  if (need_battery && !s_battery_sub) {
    battery_state_service_subscribe(battery_handler);
    s_battery_sub = true;
  } else if (!need_battery && s_battery_sub) {
    battery_state_service_unsubscribe();
    s_battery_sub = false;
  }

  bool need_conn = settings_disconnect_indicator();
  if (need_conn && !s_conn_sub) {
    connection_service_subscribe((ConnectionHandlers){
      .pebble_app_connection_handler = bluetooth_handler,
    });
    s_conn_sub = true;
  } else if (!need_conn && s_conn_sub) {
    connection_service_unsubscribe();
    s_conn_sub = false;
  }
}

static GRect effective_bounds(Layer *root) {
  GRect bounds = layer_get_unobstructed_bounds(root);
  if (quadrants_has_bottom_indicator() && bounds.size.h > BOTTOM_INDICATOR_HEIGHT) {
    bounds.size.h -= BOTTOM_INDICATOR_HEIGHT;
  }
  return bounds;
}

static void relayout_layers(Layer *root, bool animate_bottom) {
  if (!root) return;
  GRect unobstructed = layer_get_unobstructed_bounds(root);
  GRect bounds = effective_bounds(root);
  design_layer_resize(bounds);
  indicators_layer_resize(bounds);
  date_layer_resize(bounds);
  time_layer_resize(bounds);
  indicators_bottom_resize(unobstructed, quadrants_has_bottom_indicator(), animate_bottom);
}

static void render_and_relayout(uint32_t category_mask, bool allow_anim) {
  bool had_bottom = quadrants_has_bottom_indicator();
  quadrants_render_category(category_mask);
  if (had_bottom != quadrants_has_bottom_indicator() && s_window && window_is_loaded(s_window)) {
    relayout_layers(window_get_root_layer(s_window), allow_anim && quadrants_has_bottom_indicator());
  }
}

static void apply_theme_to_window(void) {
  if (!s_window || !window_is_loaded(s_window)) return;
  window_set_background_color(s_window, g_color_background);
  time_layer_apply_theme();
  date_layer_apply_theme();
  design_layer_apply_theme();
  indicators_layer_apply_theme();
}

// ---------------------------------------------------------------------------
// Weather helpers
// ---------------------------------------------------------------------------

static bool weather_should_update(void) {
  return settings_weather_update_interval() > 0 && quadrants_has_weather_metric();
}

static void weather_request_update(void) {
  if (!connection_service_peek_pebble_app_connection()) return;
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) == APP_MSG_OK) {
    dict_write_uint8(iter, MESSAGE_KEY_WeatherRequestUpdate, 1);
    app_message_outbox_send();
  }
}

// ---------------------------------------------------------------------------
// AppMessage
// ---------------------------------------------------------------------------

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  uint32_t changed = settings_handle_inbox(iter);
  uint32_t render_mask = 0;

  if (changed & SETTINGS_CHANGED_THEME) {
    apply_theme_to_window();
  } else {
    if (changed & SETTINGS_CHANGED_INDICATORS) indicators_layer_apply_theme();
    if (changed & SETTINGS_CHANGED_DESIGN)     design_layer_apply_theme();
    if (changed & SETTINGS_CHANGED_BATTERY)    date_layer_update_battery();
  }
  if (changed & SETTINGS_CHANGED_WEATHER_UNIT) {
    render_mask |= QUAD_CAT_WEATHER | QUAD_CAT_REMOTE;
  }

  // Indicator 1–4 configuration (options, colours, range bounds)
  {
    const struct {
      uint32_t opt_key;
      uint32_t col_key;
      uint32_t min_key;
      uint32_t max_key;
    } k_slot_cfg[INDICATOR_ARC_COUNT] = {
      { MESSAGE_KEY_TopLeft_Option,     MESSAGE_KEY_TopLeft_Colour,     MESSAGE_KEY_TopLeft_Min,     MESSAGE_KEY_TopLeft_Max     },
      { MESSAGE_KEY_TopRight_Option,    MESSAGE_KEY_TopRight_Colour,    MESSAGE_KEY_TopRight_Min,    MESSAGE_KEY_TopRight_Max    },
      { MESSAGE_KEY_BottomLeft_Option,  MESSAGE_KEY_BottomLeft_Colour,  MESSAGE_KEY_BottomLeft_Min,  MESSAGE_KEY_BottomLeft_Max  },
      { MESSAGE_KEY_BottomRight_Option, MESSAGE_KEY_BottomRight_Colour, MESSAGE_KEY_BottomRight_Min, MESSAGE_KEY_BottomRight_Max },
    };
    for (int i = 0; i < INDICATOR_ARC_COUNT; i++) {
      IndicatorSlot slot = (IndicatorSlot)i;
      Tuple *t = dict_find(iter, k_slot_cfg[i].opt_key);
      if (t && quadrants_set_option(slot, tuple_to_int(t))) render_mask |= QUAD_CAT_ALL;
      t = dict_find(iter, k_slot_cfg[i].col_key);
      if (t && quadrants_set_color(slot, GColorFromHEX(t->value->int32))) render_mask |= QUAD_CAT_ALL;
      t = dict_find(iter, k_slot_cfg[i].min_key);
      if (t && quadrants_set_min(slot, tuple_to_int(t))) render_mask |= QUAD_CAT_ALL;
      t = dict_find(iter, k_slot_cfg[i].max_key);
      if (t && quadrants_set_max(slot, tuple_to_int(t))) render_mask |= QUAD_CAT_ALL;
    }
  }

  // Indicator 5 (Bottom) multi-value configuration
  {
    Tuple *bt = dict_find(iter, MESSAGE_KEY_Bottom_Options);
    if (bt && bt->type == TUPLE_CSTRING) {
      if (quadrants_set_bottom_options(bt->value->cstring)) render_mask |= QUAD_CAT_ALL;
    } else {
      Tuple *legacy = dict_find(iter, MESSAGE_KEY_Bottom_Option);
      if (legacy) {
        char buf[16];
        int v = tuple_to_int(legacy);
        if (v >= 0) snprintf(buf, sizeof(buf), "%d", v);
        else buf[0] = '\0';
        if (quadrants_set_bottom_options(buf)) render_mask |= QUAD_CAT_ALL;
      }
    }
  }

  // Raw remote data for slots 1–8 (1–4 arcs, 5–8 bottom items)
  {
    const struct {
      uint32_t type_key;
      uint32_t val_key;
      uint32_t text_key;
    } k_slot_data_keys[REMOTE_SLOT_COUNT] = {
      { MESSAGE_KEY_Slot1_Type, MESSAGE_KEY_Slot1_Value, MESSAGE_KEY_Slot1_Text },
      { MESSAGE_KEY_Slot2_Type, MESSAGE_KEY_Slot2_Value, MESSAGE_KEY_Slot2_Text },
      { MESSAGE_KEY_Slot3_Type, MESSAGE_KEY_Slot3_Value, MESSAGE_KEY_Slot3_Text },
      { MESSAGE_KEY_Slot4_Type, MESSAGE_KEY_Slot4_Value, MESSAGE_KEY_Slot4_Text },
      { MESSAGE_KEY_Slot5_Type, MESSAGE_KEY_Slot5_Value, MESSAGE_KEY_Slot5_Text },
      { MESSAGE_KEY_Slot6_Type, MESSAGE_KEY_Slot6_Value, MESSAGE_KEY_Slot6_Text },
      { MESSAGE_KEY_Slot7_Type, MESSAGE_KEY_Slot7_Value, MESSAGE_KEY_Slot7_Text },
      { MESSAGE_KEY_Slot8_Type, MESSAGE_KEY_Slot8_Value, MESSAGE_KEY_Slot8_Text },
    };
    for (int i = 0; i < REMOTE_SLOT_COUNT; i++) {
      Tuple *tt = dict_find(iter, k_slot_data_keys[i].type_key);
      if (tt) {
        Tuple *vt = dict_find(iter, k_slot_data_keys[i].val_key);
        Tuple *st = dict_find(iter, k_slot_data_keys[i].text_key);
        int val = vt ? tuple_to_int(vt) : 0;
        const char *txt = (st && st->type == TUPLE_CSTRING) ? st->value->cstring : "";
        if (metrics_set_slot_data(i, (SlotDataType)tuple_to_int(tt), val, txt)) {
          render_mask |= QUAD_CAT_REMOTE;
        }
      }
    }
  }

  // Legacy Open-Meteo weather data
  Tuple *t = dict_find(iter, MESSAGE_KEY_WeatherTemperature);
  if (t && weather_set_temperature(tuple_to_int(t))) {
    render_mask |= QUAD_CAT_WEATHER;
  }

  t = dict_find(iter, MESSAGE_KEY_WeatherCondition);
  if (t && weather_set_condition(tuple_to_int(t))) {
    render_mask |= QUAD_CAT_WEATHER;
  }

  sync_service_subscriptions();

  if (weather_should_update() && !weather_has_data()) {
    weather_request_update();
  }

  if (render_mask != 0) {
    render_and_relayout(render_mask, true);
  }
}

// ---------------------------------------------------------------------------
// Event handlers
// ---------------------------------------------------------------------------

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  time_layer_update(tick_time);
  if (units_changed & DAY_UNIT) {
    date_layer_update(tick_time);
    render_and_relayout(QUAD_CAT_DATE, false);
  }
  int interval = settings_weather_update_interval();
  if (interval > 0 && tick_time->tm_min % interval == 0 && weather_should_update()) {
    weather_request_update();
  }
}

static void battery_handler(BatteryChargeState state) {
  if (quadrants_has_battery_metric()) {
    render_and_relayout(QUAD_CAT_BATTERY, true);
  }
  if (settings_standalone_battery()) {
    date_layer_update_battery();
  }
  if (settings_dot_battery()) {
    design_layer_update_battery();
  }
}

static void bluetooth_handler(bool connected) {
  indicators_layer_mark_dirty();
}

static void health_handler(HealthEventType event, void *context) {
  if (event == HealthEventHeartRateUpdate) {
    render_and_relayout(QUAD_CAT_HEALTH_HR, true);
  } else if (event == HealthEventMovementUpdate) {
    render_and_relayout(QUAD_CAT_HEALTH_ACTIVITY, true);
  } else if (event == HealthEventSignificantUpdate) {
    render_and_relayout(QUAD_CAT_HEALTH, true);
  }
}

// ---------------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------------

#ifndef PBL_PLATFORM_APLITE
static void unobstructed_change(AnimationProgress progress, void *context) {
  if (s_window && window_is_loaded(s_window)) {
    relayout_layers(window_get_root_layer(s_window), false);
  }
}
#endif

static void window_load(Window *window) {
  window_set_background_color(window, g_color_background);

  Layer *root = window_get_root_layer(window);
  design_layer_create(root);
  indicators_layer_create(root);
  date_layer_create(root);
  time_layer_create(root);

#ifndef PBL_PLATFORM_APLITE
  UnobstructedAreaHandlers handlers = {
    .change = unobstructed_change,
  };
  unobstructed_area_service_subscribe(handlers, NULL);
#endif

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  time_layer_update(t);
  date_layer_update(t);

  quadrants_render_all();
  relayout_layers(root, false);
}

static void window_unload(Window *window) {
#ifndef PBL_PLATFORM_APLITE
  unobstructed_area_service_unsubscribe();
#endif
  time_layer_destroy();
  date_layer_destroy();
  design_layer_destroy();
  indicators_layer_destroy();
}

// ---------------------------------------------------------------------------
// Init / deinit
// ---------------------------------------------------------------------------

static void init(void) {
  migration_run();
  settings_load();
  quadrants_load();
  weather_restore_cached_data();
  metrics_restore_cached_values();

  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(MIN(1024, (int)app_message_inbox_size_maximum()),
                   MIN(128,  (int)app_message_outbox_size_maximum()));

  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load   = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  if (weather_should_update() && weather_is_stale(settings_weather_update_interval())) {
    weather_request_update();
  }

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  sync_service_subscriptions();
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  if (s_battery_sub) battery_state_service_unsubscribe();
  if (s_health_sub)  health_service_events_unsubscribe();
  if (s_conn_sub)    connection_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
