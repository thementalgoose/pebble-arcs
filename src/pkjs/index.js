var cfg = require('./config');
var configPage = require('./config-page');
var plugins = require('./plugins');
var weather = require('./weather');

var STORAGE_KEY = 'arcs-settings';
var MAX_BOTTOM_INDICATORS = 4;
var INDICATOR_KEYS = cfg.indicators.map(function(ind) { return ind.id; });
var ARC_KEYS = cfg.indicators.filter(function(ind) { return ind.hasColor; }).map(function(ind) { return ind.id; });

function normalizeBottomOptions(raw, legacyOpt) {
  var list = [];
  if (Array.isArray(raw)) {
    list = raw;
  } else if (typeof raw === 'string' && raw.trim() !== '') {
    list = raw.split(',');
  } else if (raw === undefined && legacyOpt !== undefined && legacyOpt !== null) {
    var legacy = parseInt(legacyOpt, 10);
    if (!isNaN(legacy) && legacy >= 0) list = [legacy];
  }
  var out = [];
  var seen = {};
  for (var i = 0; i < list.length && out.length < MAX_BOTTOM_INDICATORS; i++) {
    var n = parseInt(list[i], 10);
    if (!isNaN(n) && n >= 0 && !seen[n]) {
      seen[n] = true;
      out.push(n);
    }
  }
  return out;
}

function loadSettings() {
  var saved = {};
  try {
    saved = JSON.parse(localStorage.getItem(STORAGE_KEY) || localStorage.getItem('clay-settings') || '{}');
  } catch (e) {}
  var s = {};
  for (var k in cfg.defaults) {
    s[k] = (saved[k] !== undefined && saved[k] !== null) ? saved[k] : cfg.defaults[k];
  }
  ARC_KEYS.forEach(function(q) {
    var c = s[q + '_Colour'];
    if (typeof c === 'number') c = ('000000' + c.toString(16)).slice(-6);
    s[q + '_Colour'] = String(c).replace('#', '');
    var opt = parseInt(s[q + '_Option'], 10);
    var b = cfg.indicatorBounds[String(opt)] || { min: 0, max: 100 };
    if (saved[q + '_Min'] === undefined || saved[q + '_Min'] === null) s[q + '_Min'] = b.min;
    if (saved[q + '_Max'] === undefined || saved[q + '_Max'] === null) s[q + '_Max'] = b.max;
  });
  s.Bottom_Options = normalizeBottomOptions(saved.Bottom_Options, saved.Bottom_Option);
  s.Bottom_Option = s.Bottom_Options.length ? s.Bottom_Options[0] : -1;
  return s;
}

function toWire(s) {
  var m = {};
  ['DarkTheme', 'QuietTimeIndicator', 'DisconnectIndicator',
   'OutlinedArcs', 'ShowIndicatorText', 'WeatherUseCelsius', 'AnimateIndicators',
   'STANDALONE_BATTERY_INDICATOR', 'DOT_BATTERY_INDICATOR'].forEach(function(k) {
    m[k] = s[k] ? 1 : 0;
  });
  var intKeys = ['IndicatorWidth', 'WeatherUpdateInterval'];
  ARC_KEYS.forEach(function(q) {
    intKeys.push(q + '_Option', q + '_Min', q + '_Max');
  });
  intKeys.forEach(function(k) {
    m[k] = parseInt(s[k], 10);
  });
  ARC_KEYS.forEach(function(q) {
    m[q + '_Colour'] = parseInt(s[q + '_Colour'], 16);
  });
  m.Bottom_Options = (s.Bottom_Options || []).join(',');
  return m;
}

Pebble.addEventListener('ready', function() {
  var s = loadSettings();
  Pebble.sendAppMessage(toWire(s),
    function() { console.log('Initial settings synced'); },
    function(err) { console.log('Initial settings sync failed: ' + JSON.stringify(err)); });
  plugins.sync(s);
});

Pebble.addEventListener('showConfiguration', function() {
  plugins.getStatus(function(status) {
    var html = configPage.build(loadSettings(), status);
    Pebble.openURL('data:text/html;charset=utf-8,' + encodeURIComponent(html));
  });
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) return;
  var settings;
  try { settings = JSON.parse(decodeURIComponent(e.response)); } catch (err) {
    console.log('Bad config response: ' + err.message);
    return;
  }
  if (settings && settings.__refresh) {
    var reopen = settings.__reopen || null;
    localStorage.setItem(STORAGE_KEY, JSON.stringify(settings.settings || {}));
    plugins.getStatus(function(status) {
      var html = configPage.build(loadSettings(), status, reopen);
      Pebble.openURL('data:text/html;charset=utf-8,' + encodeURIComponent(html));
    });
    return;
  }
  localStorage.setItem(STORAGE_KEY, JSON.stringify(settings));
  var loaded = loadSettings();
  Pebble.sendAppMessage(toWire(loaded),
    function() { console.log('Config sent'); },
    function(err) { console.log('Config send failed: ' + JSON.stringify(err)); });
  plugins.sync(loaded);
});

Pebble.addEventListener('appmessage', function(e) {
  if (e.payload.WeatherRequestUpdate) {
    weather.fetch();
  }
});
