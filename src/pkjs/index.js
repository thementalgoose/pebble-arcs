var cfg = require('./config');
var configPage = require('./config-page');

var STORAGE_KEY = 'arcs-settings';

var INDICATOR_KEYS = cfg.indicators.map(function(ind) { return ind.id; });
var ARC_KEYS = cfg.indicators.filter(function(ind) { return ind.hasColor; }).map(function(ind) { return ind.id; });

function loadSettings() {
  var saved = {};
  try {
    // Fall back to settings previously saved by Clay so users keep their config
    saved = JSON.parse(localStorage.getItem(STORAGE_KEY) || localStorage.getItem('clay-settings') || '{}');
  } catch (e) {}
  var s = {};
  for (var k in cfg.defaults) {
    s[k] = (saved[k] !== undefined && saved[k] !== null) ? saved[k] : cfg.defaults[k];
  }
  // Clay stored colours as ints/hex strings; normalise to 6-digit hex
  INDICATOR_KEYS.forEach(function(q) {
    var c = s[q + '_Colour'];
    if (typeof c === 'number') c = ('000000' + c.toString(16)).slice(-6);
    s[q + '_Colour'] = String(c).replace('#', '');
    var opt = parseInt(s[q + '_Option'], 10);
    var b = cfg.indicatorBounds[String(opt)] || { min: 0, max: 100 };
    if (saved[q + '_Min'] === undefined || saved[q + '_Min'] === null) s[q + '_Min'] = b.min;
    if (saved[q + '_Max'] === undefined || saved[q + '_Max'] === null) s[q + '_Max'] = b.max;
  });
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
  INDICATOR_KEYS.forEach(function(q) {
    intKeys.push(q + '_Option', q + '_Min', q + '_Max');
  });
  intKeys.forEach(function(k) {
    m[k] = parseInt(s[k], 10);
  });
  ARC_KEYS.forEach(function(q) {
    m[q + '_Colour'] = parseInt(s[q + '_Colour'], 16);
  });
  return m;
}

// ---------------------------------------------------------------------------
// Plugin data sources (Pebble Plugins preview, mobile app 2.0.0+)
// ---------------------------------------------------------------------------

var comps = require('./complications');

var OPTION_COMPLICATION_BASE = 11;   // slot n has option value 11 + n
var SLOT_COUNT = 5;
var TEMP_UNAVAILABLE = -999;
var DEDICATED_GROUPS = [
  {
    id: 'phone_state',
    category: 'phone',
    item: 'phone_state',
    entries: [
      { option: 11, prop: 'battery_level', type: 'battery' },
      { option: 17, prop: 'cell',          type: 'display', key: 'PhoneCell' },
      { option: 18, prop: 'wifi',          type: 'display', key: 'PhoneWifi' },
      { option: 19, prop: 'mobile_data',   type: 'display', key: 'PhoneMobileData' }
    ]
  },
  {
    id: 'weather_location',
    category: 'weather',
    item: 'location',
    entries: [
      { option: 20, prop: 'temperature',        type: 'temp', key: 'PluginWeather_Temp' },
      { option: 21, prop: 'feels_like',         type: 'temp', key: 'PluginWeather_FeelsLike' },
      { option: 22, prop: 'high',               type: 'temp', key: 'PluginWeather_High' },
      { option: 23, prop: 'low',                type: 'temp', key: 'PluginWeather_Low' },
      { option: 24, prop: 'hourly_temperature', type: 'temp',    key: 'PluginWeather_HourlyTemp' },
      { option: 32, prop: 'condition',          type: 'display', key: 'PluginWeather_Condition' },
      { option: 33, prop: 'condition_code',     type: 'display', key: 'PluginWeather_ConditionCode' }
    ]
  },
  {
    id: 'music_track',
    category: 'music',
    item: 'track',
    entries: [
      { option: 25, prop: 'playing', type: 'display', key: 'MusicPlaying' },
      { option: 26, prop: 'title',   type: 'display', key: 'MusicTitle' },
      { option: 27, prop: 'artist',  type: 'display', key: 'MusicArtist' },
      { option: 28, prop: 'album',   type: 'display', key: 'MusicAlbum' }
    ]
  },
  {
    id: 'notification_notifications',
    category: 'notification',
    item: 'notifications',
    entries: [
      { option: 29, prop: 'name', type: 'display', key: 'NotificationName' },
      { option: 30, prop: 'body', type: 'display', key: 'NotificationBody' },
      { option: 31, prop: 'app',  type: 'display', key: 'NotificationApp' }
    ]
  }
];
var groupSubs = {};
var slotSubs = {};
var lastSent = {};

// Permission a complication's source category needs (others need none)
var CATEGORY_PERMISSION = { weather: 'Location', calendar: 'Calendar', music: 'ReadMusic' };

function pluginsSupported() {
  return typeof Pebble.subscribeToSource === 'function';
}

function sendPhoneBattery(value) {
  Pebble.sendAppMessage({ PhoneBattery: value },
    function() { console.log('Phone battery sent: ' + value); },
    function(e) { console.log('Phone battery send failed: ' + JSON.stringify(e)); });
}

function emitDisplay(prefix, display) {
  var cacheKey = prefix + ':' + display.percent + '|' + display.label;
  if (lastSent[prefix] === cacheKey) return;
  lastSent[prefix] = cacheKey;
  var msg = {};
  msg[prefix + '_Percent'] = display.percent;
  msg[prefix + '_Label'] = display.label;
  Pebble.sendAppMessage(msg,
    function() { console.log(prefix + ' sent: ' + cacheKey); },
    function(e) { delete lastSent[prefix]; console.log(prefix + ' send failed: ' + JSON.stringify(e)); });
}

function emitTemp(key, tempC) {
  if (lastSent[key] === tempC) return;
  lastSent[key] = tempC;
  var msg = {};
  msg[key] = tempC;
  Pebble.sendAppMessage(msg,
    function() { console.log(key + ' sent: ' + tempC); },
    function(e) { delete lastSent[key]; console.log(key + ' send failed: ' + JSON.stringify(e)); });
}

function extractBatteryLevel(prop) {
  var level = -1;
  if (prop && prop.numericValue && typeof prop.numericValue.value === 'number') {
    level = Math.round(prop.numericValue.value);
  } else if (prop && prop.shortText && prop.shortText.text) {
    level = parseInt(prop.shortText.text, 10);
    if (isNaN(level)) level = -1;
  }
  return level;
}

function extractCelsius(prop) {
  if (!prop || typeof prop !== 'object') return TEMP_UNAVAILABLE;
  var val = null;
  var isFahrenheit = false;
  if (prop.numericValue && typeof prop.numericValue.value === 'number' && isFinite(prop.numericValue.value)) {
    val = prop.numericValue.value;
    if (prop.numericValue.unit && /f/i.test(prop.numericValue.unit)) isFahrenheit = true;
  } else if (prop.shortText && typeof prop.shortText.text === 'string') {
    var parsed = parseFloat(prop.shortText.text);
    if (!isNaN(parsed) && isFinite(parsed)) {
      val = parsed;
      if (/f\s*$/i.test(prop.shortText.text)) isFahrenheit = true;
    }
  }
  if (val === null) return TEMP_UNAVAILABLE;
  if (isFahrenheit) val = (val - 32) * 5 / 9;
  return Math.round(val);
}

// Send a slot's display value, but only when it differs from the last one sent
function emitSlot(n, display) {
  emitDisplay('Complication' + n, display);
}

function slotEntry(update, n) {
  var instances = (update && update.instances) || [];
  for (var i = 0; i < instances.length; i++) {
    if (String(instances[i].instanceId) === String(n)) {
      var p = instances[i].properties || {};
      var text = function(x) { return p[x] && p[x].shortText && p[x].shortText.text; };
      var idx = p.index && p.index.numericValue ? p.index.numericValue.value : 0;
      if (!text('category') || !text('item') || !text('property')) return null;
      return { category: text('category'), item: text('item'), property: text('property'), index: idx };
    }
  }
  return null;
}

function startSlot(n, fullLabel, bounds) {
  var boundsKey = (bounds && bounds.max > bounds.min) ? (bounds.min + ':' + bounds.max) : '';
  if (slotSubs[n] && slotSubs[n].fullLabel === !!fullLabel && slotSubs[n].boundsKey === boundsKey) return;
  stopSlot(n);
  var inner = null;
  var innerKey = null;
  function stopInner() { if (inner) { inner.unsubscribe(); inner = null; } innerKey = null; }

  var outer = Pebble.subscribeToSource({
    category: 'preferences',
    item: 'complications',
    onData: function(update) {
      var e = slotEntry(update, n);
      if (!e) { stopInner(); emitSlot(n, comps.UNSUPPORTED); return; }
      var key = [e.category, e.item, e.property, e.index].join('/');
      if (key === innerKey) return;
      stopInner();
      innerKey = key;
      inner = Pebble.subscribeToSource({
        category: e.category,
        item: e.item,
        properties: [e.property],
        onData: function(u) {
          var inst = u && u.instances && u.instances[e.index];
          emitSlot(n, comps.toDisplay(inst && inst.properties && inst.properties[e.property], !!fullLabel, e.property, bounds));
        },
        onError: function(err) {
          console.log('Complication ' + n + ' error: ' + (err && err.code));
          emitSlot(n, err && err.code === 'PERMISSION_DENIED' ? comps.NO_PERMISSION : comps.UNSUPPORTED);
        }
      });
    },
    onError: function() { emitSlot(n, comps.UNSUPPORTED); }
  });
  slotSubs[n] = { fullLabel: !!fullLabel, boundsKey: boundsKey, stop: function() { stopInner(); outer.unsubscribe(); delete lastSent['Complication' + n]; } };
}

function stopSlot(n) {
  if (slotSubs[n]) { slotSubs[n].stop(); delete slotSubs[n]; }
}

function stopGroup(id) {
  if (groupSubs[id]) {
    groupSubs[id].sub.unsubscribe();
    groupSubs[id].entries.forEach(function(e) { if (e.key) delete lastSent[e.key]; });
    delete groupSubs[id];
  }
}

function syncDedicatedGroup(group, used, bottomOpt) {
  var active = group.entries.filter(function(e) { return used[e.option]; });
  var propsKey = active.map(function(e) {
    return e.prop + (e.option === bottomOpt ? ':full' : '');
  }).join(',');
  if (groupSubs[group.id] && groupSubs[group.id].propsKey === propsKey) return;
  stopGroup(group.id);
  if (active.length === 0) return;

  var sub = Pebble.subscribeToSource({
    category: group.category,
    item: group.item,
    properties: active.map(function(e) { return e.prop; }),
    onData: function(update) {
      var inst = update && update.instances && update.instances[0];
      var props = (inst && inst.properties) || {};
      active.forEach(function(e) {
        var prop = props[e.prop];
        if (e.type === 'battery') {
          sendPhoneBattery(extractBatteryLevel(prop));
        } else if (e.type === 'display') {
          emitDisplay(e.key, comps.toDisplay(prop, e.option === bottomOpt, e.prop));
        } else if (e.type === 'temp') {
          emitTemp(e.key, extractCelsius(prop));
        }
      });
    },
    onError: function(err) {
      console.log(group.id + ' error: ' + (err && err.code) + ' ' + (err && err.message));
      var errDisplay = (err && err.code === 'PERMISSION_DENIED') ? comps.NO_PERMISSION : comps.UNSUPPORTED;
      active.forEach(function(e) {
        if (e.type === 'battery') sendPhoneBattery(-1);
        else if (e.type === 'display') emitDisplay(e.key, errDisplay);
        else if (e.type === 'temp') emitTemp(e.key, TEMP_UNAVAILABLE);
      });
    }
  });
  groupSubs[group.id] = { sub: sub, propsKey: propsKey, entries: active };
}

function syncPluginSubscriptions(settings) {
  var used = {};
  INDICATOR_KEYS.forEach(function(q) { used[parseInt(settings[q + '_Option'], 10)] = true; });

  if (!pluginsSupported()) {
    console.log('Plugins not supported by this Pebble app');
    DEDICATED_GROUPS.forEach(function(group) {
      group.entries.forEach(function(e) {
        if (!used[e.option]) return;
        if (e.type === 'battery') sendPhoneBattery(-1);
        else if (e.type === 'display') emitDisplay(e.key, comps.UNSUPPORTED);
        else if (e.type === 'temp') emitTemp(e.key, TEMP_UNAVAILABLE);
      });
    });
    for (var s = 1; s <= SLOT_COUNT; s++) {
      if (used[OPTION_COMPLICATION_BASE + s]) emitSlot(s, comps.UNSUPPORTED);
    }
    return;
  }

  var bottomOpt = parseInt(settings.Bottom_Option, 10);
  var boundsByOpt = {};
  INDICATOR_KEYS.forEach(function(q) {
    var o = parseInt(settings[q + '_Option'], 10);
    var mn = parseInt(settings[q + '_Min'], 10);
    var mx = parseInt(settings[q + '_Max'], 10);
    if (!isNaN(mn) && !isNaN(mx) && mx > mn) {
      boundsByOpt[o] = { min: mn, max: mx };
    }
  });
  DEDICATED_GROUPS.forEach(function(group) { syncDedicatedGroup(group, used, bottomOpt); });

  for (var n = 1; n <= SLOT_COUNT; n++) {
    var opt = OPTION_COMPLICATION_BASE + n;
    if (used[opt]) startSlot(n, opt === bottomOpt, boundsByOpt[opt]); else stopSlot(n);
  }
}

// ---------------------------------------------------------------------------
// Config page: which plugin options can be selected right now?
// Result: { "<optionValue>": { enabled, reason, detail } }
// ---------------------------------------------------------------------------

function readComplicationEntries(cb) {
  var done = false;
  var sub = null;
  function finish(entries) {
    if (done) return;
    done = true;
    try { if (sub) sub.unsubscribe(); } catch (e) {}
    cb(entries);
  }
  setTimeout(function() { finish(null); }, 2000);
  try {
    sub = Pebble.subscribeToSource({
      category: 'preferences',
      item: 'complications',
      onData: function(update) {
        var entries = {};
        for (var n = 1; n <= SLOT_COUNT; n++) entries[n] = slotEntry(update, n);
        finish(entries);
      },
      onError: function() { finish(null); }
    });
  } catch (e) { finish(null); }
}

function queryPermission(name) {
  if (!name || !Pebble.permissions || typeof Pebble.permissions.query !== 'function') {
    return Promise.resolve('granted');
  }
  return Promise.resolve(Pebble.permissions.query(name)).catch(function() { return 'granted'; });
}

function getPluginStatus(cb) {
  var status = {};
  if (!pluginsSupported()) {
    var reason = "Plugins aren't supported by your Pebble app (needs version 2.0.0 or later).";
    DEDICATED_GROUPS.forEach(function(group) {
      group.entries.forEach(function(e) { status[e.option] = { enabled: false, reason: reason }; });
    });
    for (var s = 1; s <= SLOT_COUNT; s++) status[OPTION_COMPLICATION_BASE + s] = { enabled: false, reason: reason };
    cb(status);
    return;
  }

  var groupPermChecks = DEDICATED_GROUPS.map(function(group) {
    var perm = CATEGORY_PERMISSION[group.category];
    if (!perm) return Promise.resolve();
    return queryPermission(perm).then(function(state) {
      if (state === 'denied') {
        var reason = perm + ' permission is denied for this watchface. Allow it in the Pebble app to use this reading.';
        group.entries.forEach(function(e) { status[e.option] = { enabled: false, reason: reason }; });
      }
    });
  });

  readComplicationEntries(function(entries) {
    var pending = groupPermChecks.slice();
    if (entries) {
      for (var n = 1; n <= SLOT_COUNT; n++) {
        (function(n) {
          var e = entries[n];
          var opt = OPTION_COMPLICATION_BASE + n;
          if (!e) {
            status[opt] = { enabled: false, reason: 'Slot ' + n + ' has no reading. Set one in the Pebble app under Settings \u2192 Plugins \u2192 Complications.' };
            return;
          }
          var detail = e.category + ' \u00b7 ' + e.property;
          var perm = CATEGORY_PERMISSION[e.category];
          status[opt] = { enabled: true, detail: detail };
          pending.push(queryPermission(perm).then(function(state) {
            if (state === 'denied') {
              status[opt] = { enabled: false, detail: detail,
                reason: perm + ' permission is denied for this watchface. Allow it in the Pebble app to use this reading.' };
            }
          }));
        })(n);
      }
    }
    Promise.all(pending).then(function() { cb(status); }, function() { cb(status); });
  });
}

Pebble.addEventListener('ready', function() {
  syncPluginSubscriptions(loadSettings());
});

Pebble.addEventListener('showConfiguration', function() {
  getPluginStatus(function(status) {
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
  localStorage.setItem(STORAGE_KEY, JSON.stringify(settings));
  Pebble.sendAppMessage(toWire(loadSettings()),
    function() { console.log('Config sent'); },
    function(err) { console.log('Config send failed: ' + JSON.stringify(err)); });
  syncPluginSubscriptions(loadSettings());
});

// ---------------------------------------------------------------------------
// XHR helper
// ---------------------------------------------------------------------------

function xhrRequest(url, type, callback) {
  var xhr = new XMLHttpRequest();
  xhr.onload = function() {
    callback(this.responseText);
  };
  xhr.open(type, url);
  xhr.send();
}

// ---------------------------------------------------------------------------
// WMO weather code → condition index (0=CLR, 1=CLOU, 2=OVER, 3=FOG,
//                                     4=DRZZ, 5=RAIN, 6=SNOW, 7=STRM)
// ---------------------------------------------------------------------------

function weatherCodeToCondition(code) {
  console.log(`Weather code: ${code}`);
  if (code === 0)  return 0;  // CLR  - Clear
  if (code === 1)  return 0;  // CLR  - Mainly Clear
  if (code === 2)  return 1;  // CLOU - Cloudy
  if (code === 3)  return 2;  // OVER - Overcast
  if (code <= 48)  return 3;  // FOG  - Fog
  if (code <= 57)  return 4;  // DRZZ - Drizzle / Freezing Drizzle
  if (code <= 67)  return 5;  // RAIN - Rain / Freezing Rain
  if (code <= 77)  return 6;  // SNOW - Snow
  if (code <= 82)  return 5;  // RAIN - Showers
  if (code <= 86)  return 6;  // SNOW - Snow Showers
  return 7;                   // STRM - Thunderstorm
}

// ---------------------------------------------------------------------------
// Weather fetch
// ---------------------------------------------------------------------------

function locationError(err) {
  console.log('Location error: ' + err.message);
}

function locationSuccess(pos) {
  var url = 'https://api.open-meteo.com/v1/forecast' +
    '?latitude=' + pos.coords.latitude +
    '&longitude=' + pos.coords.longitude +
    '&current=temperature_2m,weather_code';

  xhrRequest(url, 'GET', function(responseText) {
    console.log('Weather response: ' + responseText);
    var json = JSON.parse(responseText);
    var temperature = Math.round(json.current.temperature_2m);
    var condition = weatherCodeToCondition(json.current.weather_code);

    var message = {};
    message[('WeatherTemperature')] = temperature;
    message[('WeatherCondition')] = condition;

    Pebble.sendAppMessage(message,
      function() { console.log('Weather sent: ' + temperature + ' ' + condition); },
      function(e) { console.log('Weather send failed: ' + JSON.stringify(e)); }
    );
  });
}

function getWeather() {

  console.log('Fetching weather...');
  navigator.geolocation.getCurrentPosition(locationSuccess, locationError,
    { timeout: 15000, maximumAge: 60000 });
}

// ---------------------------------------------------------------------------
// Pebble event listeners
// ---------------------------------------------------------------------------

Pebble.addEventListener('appmessage', function(e) {
  if (e.payload.WeatherRequestUpdate) {
    getWeather();
  }
});
