let dateOptions = [
  { label: "Weekday",      value: 1 },
  { label: "Month",        value: 2 },
  { label: "Day of month", value: 3 },
  { label: "Week of year", value: 0 },
];
let healthOptions = [
  { label: "Heart Rate",   value: 5 },
  { label: "Steps",        value: 6 },
  { label: "Distance",     value: 7 },
  { label: "Calories",     value: 8 },
];
let watchOptions = [
  { label: "Watch Battery", value: 4 },
];
let weatherOptions = [
  { label: "Temperature",  value: 9 },
  { label: "Weather",      value: 10 },
];
let indicatorOptions = dateOptions.concat(healthOptions, watchOptions, weatherOptions);

// Options backed by Pebble plugin sources (shown under "Plugin Data")
let pluginOptions = [
  { label: "Phone Battery",       value: 11 },
  { label: "Phone Cell",          value: 17 },
  { label: "Phone Wifi",          value: 18 },
  { label: "Phone Mobile Data",   value: 19 },
  { label: "Weather Temp",        value: 20 },
  { label: "Weather Feels Like",  value: 21 },
  { label: "Weather High",        value: 22 },
  { label: "Weather Low",         value: 23 },
  { label: "Weather Hourly Temp",    value: 24 },
  { label: "Weather Condition",      value: 32 },
  { label: "Weather Condition Code", value: 33 },
  { label: "Music Playing",          value: 25 },
  { label: "Music Title",            value: 26 },
  { label: "Music Artist",           value: 27 },
  { label: "Music Album",            value: 28 },
  { label: "Notification Title",     value: 29, hidden: true },
  { label: "Notification Body",      value: 30, hidden: true },
  { label: "Notification App",       value: 31, hidden: true },
];
let complicationOptions = [
  { label: "Complication Slot 1", value: 12 },
  { label: "Complication Slot 2", value: 13 },
  { label: "Complication Slot 3", value: 14 },
  { label: "Complication Slot 4", value: 15 },
  { label: "Complication Slot 5", value: 16 },
];
let options = indicatorOptions.concat(pluginOptions, complicationOptions);

let DEFAULT_DARK_THEME = true;

const activeWatchInfo = (typeof Pebble !== 'undefined' && Pebble.getActiveWatchInfo)
  ? Pebble.getActiveWatchInfo()
  : {};
const platform = (activeWatchInfo && activeWatchInfo.platform) ? activeWatchInfo.platform : '';
const isColorWatch = !!activeWatchInfo && activeWatchInfo.platform && activeWatchInfo.platform !== 'aplite';

let DEFAULT_INDICATOR_WIDTH = 5;
if (platform === 'emery') {
  DEFAULT_INDICATOR_WIDTH = 12;
} else if (platform === 'gabbro') {
  DEFAULT_INDICATOR_WIDTH = 10;
}

let INDICATORS = [
  { id: "TopLeft",     label: "Top Left",     cardClass: "tl", hasColor: true,  allowUnset: false, defaultOption: 3,  defaultColour: isColorWatch ? "ffff00" : "ffffff" },
  { id: "TopRight",    label: "Top Right",    cardClass: "tr", hasColor: true,  allowUnset: false, defaultOption: 1,  defaultColour: isColorWatch ? "00ff00" : "ffffff" },
  { id: "BottomLeft",  label: "Bottom Left",  cardClass: "bl", hasColor: true,  allowUnset: false, defaultOption: 4,  defaultColour: isColorWatch ? "ff0000" : "ffffff" },
  { id: "BottomRight", label: "Bottom Right", cardClass: "br", hasColor: true,  allowUnset: false, defaultOption: 0,  defaultColour: isColorWatch ? "00ffff" : "ffffff" },
  { id: "Bottom",      label: "Bottom",       cardClass: "",   hasColor: false, allowUnset: true,  defaultOption: -1, defaultColour: "ffffff" },
];

let DEFAULT_OUTLINED_ARCS = isColorWatch ? false : true;

let boundsData = require('./indicators.json');
let indicatorBounds = boundsData.indicators || {};
let complicationBounds = boundsData.complications || {};

let DEFAULT_WEATHER_UPDATE_INTERVAL = 60;
let DEFAULT_WEATHER_USE_CELSIUS = true;

function defaultBound(opt, key) {
  var b = indicatorBounds[String(opt)];
  return b ? b[key] : (key === 'min' ? 0 : 100);
}

let COLOR_LAYOUT = [
  [false,    "000000", false,    "FFFFFF", false   ],
  ["FFFF00", "AAAA00", "FFAA00", "FFAA55", "FF5500"],
  ["FF0000", "AA0000", "FF0055", "FF55AA", "AA0055"],
  ["FF00AA", "FF00FF", "AA00FF", "AA00AA", "FF55FF"],
  ["5500AA", "5500FF", "0000FF", "0055AA", "00AAFF"],
  ["00FFFF", "00AAAA", "55AAAA", "00FF00", "00AA00"],
  ["00AA55", "55FF00", "55AA00", "55AA55", false   ]
]

let abbreviations = [
  "☀️ \u2192 Sun",
  "☀️ \u2192 Clear",
  "☀️ \u2192 Mostly Clear",
  "⛅ \u2192 Partly Cloudy",
  "⛅ \u2192 Mostly Cloudy",
  "☁️ \u2192 Cloudy",
  "☁️ \u2192 Overcast",
  "🌫️ \u2192 Fog",
  "🌫️ \u2192 Mist",
  "🌫️ \u2192 Haze",
  "💨 \u2192 Windy",
  "🌦️ \u2192 Drizzle",
  "🌦️ \u2192 Freezing Drizzle",
  "🌧️ \u2192 Light Rain",
  "🌧️ \u2192 Rain",
  "🌧️ \u2192 Showers",
  "🌧️ \u2192 Heavy Rain",
  "🌧️ \u2192 Freezing Rain",
  "❄️ \u2192 Light Snow",
  "❄️ \u2192 Snow",
  "🌨️ \u2192 Snow Showers",
  "🌨️ \u2192 Heavy Snow",
  "🌧️❄️ \u2192 Rain & Snow",
  "🌧️❄️ \u2192 Sleet",
  "🧊 \u2192 Hail",
  "⚡🌧️ \u2192 Thunderstorm",
  "- \u2192 Unknown"
]
let batteryDots = [
  "5 dots: 100% - 91%",
  "4 dots: 90% - 71%",
  "3 dots: 70% - 51%",
  "2 dots: 50% - 31%",
  "1 dot: 30% - 11%",
  "0 dots: 10% - 0%"
]


let defaults = {
  DarkTheme: DEFAULT_DARK_THEME,
  QuietTimeIndicator: true,
  DisconnectIndicator: true,
  OutlinedArcs: DEFAULT_OUTLINED_ARCS,
  ShowIndicatorText: true,
  AnimateIndicators: false,
  STANDALONE_BATTERY_INDICATOR: false,
  DOT_BATTERY_INDICATOR: true,
  IndicatorWidth: DEFAULT_INDICATOR_WIDTH,
  WeatherUpdateInterval: DEFAULT_WEATHER_UPDATE_INTERVAL,
  WeatherUseCelsius: DEFAULT_WEATHER_USE_CELSIUS,
};
INDICATORS.forEach(function(ind) {
  defaults[ind.id + '_Colour'] = ind.defaultColour;
  defaults[ind.id + '_Option'] = ind.defaultOption;
  defaults[ind.id + '_Min'] = defaultBound(ind.defaultOption, 'min');
  defaults[ind.id + '_Max'] = defaultBound(ind.defaultOption, 'max');
});
defaults.Bottom_Options = [];

let indicatorSections = [
  { title: "Date",          options: dateOptions },
  { title: "Health",        options: healthOptions },
  { title: "Watch",         options: watchOptions },
  { title: "Plugin Data",   options: pluginOptions },
  { title: "Complications", id: "complications", options: complicationOptions },
  { title: "Weather",       subtitle: "Legacy setting \u2014 using Plugin Data options is preferred.", options: weatherOptions },
];

module.exports = {
  options: options,
  indicators: INDICATORS,
  indicatorOptions: indicatorOptions,
  indicatorSections: indicatorSections,
  pluginOptions: pluginOptions,
  indicatorBounds: indicatorBounds,
  complicationBounds: complicationBounds,
  colorLayout: COLOR_LAYOUT,
  abbreviations: abbreviations,
  batteryDots: batteryDots,
  isColorWatch: isColorWatch,
  defaults: defaults,
};
