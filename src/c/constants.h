#include <pebble.h>
#pragma once

#define PEBBLE_ROUND            PBL_IF_ROUND_ELSE(true, false)
#define PEBBLE_LARGE            PBL_DISPLAY_WIDTH > 200

// ---------------------------------------------------------------------------
// Layout - All
// ---------------------------------------------------------------------------
#if defined(PBL_PLATFORM_EMERY) 
#define INDICATOR_CORNER_DISTANCE 8
#define EDGE_LEFT               INDICATOR_CORNER_DISTANCE
#define EDGE_TOP                INDICATOR_CORNER_DISTANCE - 4
#define EDGE_BOTTOM             INDICATOR_CORNER_DISTANCE
#define EDGE_RIGHT              INDICATOR_CORNER_DISTANCE
#else 
#define INDICATOR_CORNER_DISTANCE 4
#define EDGE_LEFT               INDICATOR_CORNER_DISTANCE
#define EDGE_TOP                INDICATOR_CORNER_DISTANCE - 2
#define EDGE_BOTTOM             INDICATOR_CORNER_DISTANCE
#define EDGE_RIGHT              INDICATOR_CORNER_DISTANCE
#endif
// Layout - Time
#if defined(PBL_PLATFORM_EMERY) 
#define HOURS_FONT              fonts_get_system_font(FONT_KEY_LECO_60_NUMBERS_AM_PM)
#define HOURS_HEIGHT            60
#define MINUTES_FONT            fonts_get_system_font(FONT_KEY_LECO_60_NUMBERS_AM_PM)
#define MINUTES_HEIGHT          60
#define HOURS_MINS_Y_DELTA      -10
#define TIME_INSET              6
#elif defined(PBL_PLATFORM_GABBRO)
#define HOURS_FONT              fonts_get_system_font(FONT_KEY_LECO_60_NUMBERS_AM_PM)
#define HOURS_HEIGHT            60
#define MINUTES_FONT            fonts_get_system_font(FONT_KEY_LECO_60_NUMBERS_AM_PM)
#define MINUTES_HEIGHT          60
#define HOURS_MINS_Y_DELTA      -10
#define TIME_INSET              6
#else
#define HOURS_FONT              fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS)
#define HOURS_HEIGHT            42
#define MINUTES_FONT            fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS)
#define MINUTES_HEIGHT          42
#define HOURS_MINS_Y_DELTA      -6
#define TIME_INSET              4
#endif

// Layout - Date
#if defined(PBL_PLATFORM_EMERY)
#define WEEKDAY_FONT            fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD)
#define WEEKDAY_HEIGHT          32
#define DATE_FONT               fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD)
#define DATE_HEIGHT             28
#define DATE_INSET              6
#elif defined(PBL_PLATFORM_GABBRO)
#define WEEKDAY_FONT            fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD)
#define WEEKDAY_HEIGHT          36
#define DATE_FONT               fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD)
#define DATE_HEIGHT             28
#define DATE_INSET              8
#else
#define WEEKDAY_FONT            fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD)
#define WEEKDAY_HEIGHT          18
#define DATE_FONT               fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD)
#define DATE_HEIGHT             18
#define DATE_INSET              4
#endif

#define BATTERY_LINE_HEIGHT     2
#define BATTERY_LINE_TOP_PAD    12
#define BATTERY_WIDTH_PERCENTAGE 0.5

// Layout - Indicators
#if defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_GABBRO)
#define INDICATOR_FONT          fonts_get_system_font(FONT_KEY_GOTHIC_24)
#define TEXT_W                  48
#define TEXT_H                  24
#define INDICATOR_Y_OFFSET      -4
#else
#define INDICATOR_FONT          fonts_get_system_font(FONT_KEY_GOTHIC_18)
#define TEXT_W                  40
#define TEXT_H                  18
#define INDICATOR_Y_OFFSET      -3
#endif
#define INDICATOR_TEXT_INSET    7
#define INNER_TEXT_PADDING      4
#define BOTTOM_INDICATOR_FONT   fonts_get_system_font(FONT_KEY_GOTHIC_18)
#define BOTTOM_INDICATOR_HEIGHT 22

// ---------------------------------------------------------------------------
// Themes — runtime color globals (set by theme_apply in pebble-arcs.c)
// ---------------------------------------------------------------------------

extern GColor g_color_background;
extern GColor g_color_bar;
extern GColor g_color_hour;
extern GColor g_color_minute;
extern GColor g_color_indicator;
extern GColor g_color_battery_bg;
extern GColor g_color_battery_fg;

#define BACKGROUND_COLOR      g_color_background
#define BAR_COLOR             g_color_bar
#define HOUR_TEXT_COLOR       g_color_hour
#define MINUTE_TEXT_COLOR     g_color_minute
#define INDICATOR_TEXT_COLOR  g_color_indicator
#define BATTERY_BG_COLOR      g_color_battery_bg
#define BATTERY_FG_COLOR      g_color_battery_fg

// ---------------------------------------------------------------------------
// Utilities
// ---------------------------------------------------------------------------
#ifndef MIN
#define MIN(a, b)           ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b)           ((a) > (b) ? (a) : (b))
#endif
#ifndef CLAMP
#define CLAMP(x, lo, hi)    MIN(MAX((x), (lo)), (hi))
#endif

// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// Defaults — must match DEFAULT_* values in src/pkjs/config.js
// ---------------------------------------------------------------------------
#if PBL_COLOR
#define DEFAULT_ARC_COLOR_NW    GColorPastelYellow
#define DEFAULT_ARC_COLOR_NE    GColorMintGreen
#define DEFAULT_ARC_COLOR_SW    GColorMelon
#define DEFAULT_ARC_COLOR_SE    GColorBabyBlueEyes
#else
#define DEFAULT_ARC_COLOR_NW    GColorWhite
#define DEFAULT_ARC_COLOR_NE    GColorWhite
#define DEFAULT_ARC_COLOR_SW    GColorWhite
#define DEFAULT_ARC_COLOR_SE    GColorWhite
#endif

// ---------------------------------------------------------------------------
// Layout - Complications
// ---------------------------------------------------------------------------
#define ARC_SE_START            110
#define ARC_SE_END              160
#define ARC_SW_START            200
#define ARC_SW_END              250
#define ARC_NE_START            20
#define ARC_NE_END              70
#define ARC_NW_START            290
#define ARC_NW_END              340
//
#if defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_GABBRO)
#define DEFAULT_INDICATOR_WIDTH PBL_IF_ROUND_ELSE(10, 12)
#else
#define DEFAULT_INDICATOR_WIDTH 5
#endif
#define ARC_WIDTH               DEFAULT_INDICATOR_WIDTH
#define ARC_BORDER              3
#define ARC_EDGE                PBL_IF_ROUND_ELSE(8,4)

// ---------------------------------------------------------------------------
// Dot Battery Indicator
// ---------------------------------------------------------------------------
#define DEFAULT_DOT_BATTERY_INDICATOR true
#define DOT_INDICATOR_5_CUTOFF        0.91
#define DOT_INDICATOR_4_CUTOFF        0.71
#define DOT_INDICATOR_3_CUTOFF        0.51
#define DOT_INDICATOR_2_CUTOFF        0.31
// 0.0 ensures a minimum of 1 dot at >= 0%; changing to 0.1 hides all dots below 10%
#define DOT_INDICATOR_1_CUTOFF        0.11

#define DRAW_DOTS_ON_RADIUS           false
#define DOTS_RADIUS_ANGLE_SPACING     5
#if defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_GABBRO)
#define DOTS_HORIZONTAL_SPACING       6
#else
#define DOTS_HORIZONTAL_SPACING       4
#endif

// ---------------------------------------------------------------------------
// Persistent storage keys (non-MESSAGE_KEY_* cached values)
// Centralized here so modules cannot collide on storage keys.
// ---------------------------------------------------------------------------
enum {
  PERSIST_KEY_CACHED_HEART_RATE       = 0xFEF0,
  PERSIST_KEY_CACHED_WEATHER_TEMP     = 0xFEF1,
  PERSIST_KEY_CACHED_WEATHER_COND     = 0xFEF2,
  PERSIST_KEY_CACHED_PHONE_BATTERY    = 0xFEF3,
  PERSIST_KEY_COMPLICATION_PCT_BASE   = 0xFF00, // + slot (1..5 -> 0xFF01..0xFF05)
  PERSIST_KEY_COMPLICATION_LABEL_BASE = 0xFF10, // + slot (1..5 -> 0xFF11..0xFF15)
  PERSIST_KEY_PHONE_STATE_PCT_BASE    = 0xFF20, // + idx (0..2 -> Cell, Wifi, Mobile Data)
  PERSIST_KEY_PHONE_STATE_LABEL_BASE  = 0xFF30, // + idx (0..2)
  PERSIST_KEY_PLUGIN_TEMP_BASE        = 0xFF40, // + idx (0..4 -> Temp, FeelsLike, High, Low, Hourly)
  PERSIST_KEY_EXTRA_PLUGIN_PCT_BASE   = 0xFF50, // + idx (0..6 -> Music 0..3, Notification 4..6)
  PERSIST_KEY_EXTRA_PLUGIN_LABEL_BASE = 0xFF60, // + idx (0..6)
};
