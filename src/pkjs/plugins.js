var cfg = require('./config');
var comps = require('./complications');

var ARC_KEYS = cfg.indicators.filter(function(ind) { return ind.hasColor; }).map(function(ind) { return ind.id; });
var BOTTOM_BASE_SLOT = ARC_KEYS.length;
var MAX_BOTTOM_ITEMS = 4;
var OPTION_COMPLICATION_BASE = 11; // slot n (1..5) has option value 11 + n
var SLOT_COUNT = 5;

var DEDICATED_SOURCES = {
  11: { category: 'phone',        item: 'phone_state',   prop: 'battery_level'      },
  17: { category: 'phone',        item: 'phone_state',   prop: 'cell'               },
  18: { category: 'phone',        item: 'phone_state',   prop: 'wifi'               },
  19: { category: 'phone',        item: 'phone_state',   prop: 'mobile_data'        },
  20: { category: 'weather',      item: 'location',      prop: 'temperature'        },
  21: { category: 'weather',      item: 'location',      prop: 'feels_like'         },
  22: { category: 'weather',      item: 'location',      prop: 'high'               },
  23: { category: 'weather',      item: 'location',      prop: 'low'                },
  24: { category: 'weather',      item: 'location',      prop: 'hourly_temperature' },
  25: { category: 'music',        item: 'track',         prop: 'playing'            },
  26: { category: 'music',        item: 'track',         prop: 'title'              },
  27: { category: 'music',        item: 'track',         prop: 'artist'             },
  28: { category: 'music',        item: 'track',         prop: 'album'              },
  29: { category: 'notification', item: 'notifications', prop: 'name'               },
  30: { category: 'notification', item: 'notifications', prop: 'body'               },
  31: { category: 'notification', item: 'notifications', prop: 'app'                },
  32: { category: 'weather',      item: 'location',      prop: 'condition'          },
  33: { category: 'weather',      item: 'location',      prop: 'condition_code'     }
};

var CATEGORY_PERMISSION = { weather: 'Location', calendar: 'Calendar', music: 'ReadMusic' };

var slotSubs = {};
var lastSent = {};
var compSub = null;
var cachedCompEntries = null;
var compWatchers = {};
var compWaiters = [];

function pluginsSupported() {
  return typeof Pebble.subscribeToSource === 'function';
}

function isComplicationOption(opt) {
  return opt >= OPTION_COMPLICATION_BASE + 1 && opt <= OPTION_COMPLICATION_BASE + SLOT_COUNT;
}

function sendSlotData(slotIdx, raw) {
  var slotNum = slotIdx + 1;
  var cacheVal = raw.type + ':' + raw.value + '|' + raw.text;
  if (lastSent[slotIdx] === cacheVal) return;
  lastSent[slotIdx] = cacheVal;

  var msg = {};
  msg['Slot' + slotNum + '_Type'] = raw.type;
  msg['Slot' + slotNum + '_Value'] = raw.value;
  msg['Slot' + slotNum + '_Text'] = raw.text;
  Pebble.sendAppMessage(msg,
    function() { console.log('Slot' + slotNum + ' sent: ' + cacheVal); },
    function(e) { delete lastSent[slotIdx]; console.log('Slot' + slotNum + ' send failed: ' + JSON.stringify(e)); });
}

function stopSlotSub(slotIdx) {
  if (slotSubs[slotIdx]) {
    slotSubs[slotIdx].stop();
    delete slotSubs[slotIdx];
  }
}

function complicationEntry(update, compSlot) {
  var instances = (update && update.instances) || [];
  for (var i = 0; i < instances.length; i++) {
    if (String(instances[i].instanceId) === String(compSlot)) {
      var p = instances[i].properties || {};
      var text = function(x) { return p[x] && p[x].shortText && p[x].shortText.text; };
      var idx = p.index && p.index.numericValue ? p.index.numericValue.value : 0;
      if (!text('category') || !text('item') || !text('property')) return null;
      return { category: text('category'), item: text('item'), property: text('property'), index: idx };
    }
  }
  return null;
}

function subscribeDedicated(slotIdx, src) {
  var sub = Pebble.subscribeToSource({
    category: src.category,
    item: src.item,
    properties: [src.prop],
    onData: function(update) {
      var inst = update && update.instances && update.instances[0];
      var prop = inst && inst.properties && inst.properties[src.prop];
      var raw = comps.toRawData(prop, src.prop);
      if (src.prop === 'battery_level' && raw.type === comps.SLOT_DATA.NUMBER && !raw.text) {
        raw.text = '%';
      }
      sendSlotData(slotIdx, raw);
    },
    onError: function(err) {
      console.log('Slot ' + (slotIdx + 1) + ' error: ' + (err && err.code));
      sendSlotData(slotIdx, err && err.code === 'PERMISSION_DENIED' ? comps.NO_PERMISSION : comps.UNSUPPORTED);
    }
  });
  return {
    opt: null,
    stop: function() { sub.unsubscribe(); delete lastSent[slotIdx]; }
  };
}

function flushCompWaiters(entries) {
  if (!compWaiters.length) return;
  var cbs = compWaiters.slice();
  compWaiters = [];
  for (var i = 0; i < cbs.length; i++) cbs[i](entries);
}

function ensureComplicationsSub() {
  if (!pluginsSupported()) return false;
  if (compSub) return true;
  compSub = {}; // guard against synchronous onData before subscribeToSource returns
  try {
    var sub = Pebble.subscribeToSource({
      category: 'preferences',
      item: 'complications',
      onData: function(update) {
        var entries = {};
        for (var n = 1; n <= SLOT_COUNT; n++) entries[n] = complicationEntry(update, n);
        cachedCompEntries = entries;
        flushCompWaiters(entries);
        Object.keys(compWatchers).forEach(function(k) {
          compWatchers[k](entries);
        });
      },
      onError: function() {
        flushCompWaiters(cachedCompEntries);
      }
    });
    compSub = sub || {};
    return true;
  } catch (e) {
    compSub = null;
    flushCompWaiters(null);
    return false;
  }
}

function subscribeComplication(slotIdx, compSlot) {
  var inner = null;
  var innerKey = null;
  function stopInner() { if (inner) { inner.unsubscribe(); inner = null; } innerKey = null; }

  function applyEntries(entries) {
    var e = entries && entries[compSlot];
    if (!e) { stopInner(); sendSlotData(slotIdx, comps.UNSUPPORTED); return; }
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
        var prop = inst && inst.properties && inst.properties[e.property];
        sendSlotData(slotIdx, comps.toRawData(prop, e.property));
      },
      onError: function(err) {
        console.log('Complication ' + compSlot + ' error: ' + (err && err.code));
        sendSlotData(slotIdx, err && err.code === 'PERMISSION_DENIED' ? comps.NO_PERMISSION : comps.UNSUPPORTED);
      }
    });
  }

  ensureComplicationsSub();
  compWatchers[slotIdx] = applyEntries;
  if (cachedCompEntries !== null) {
    applyEntries(cachedCompEntries);
  }

  return {
    opt: null,
    stop: function() { delete compWatchers[slotIdx]; stopInner(); delete lastSent[slotIdx]; }
  };
}

function syncSlotSub(slotIdx, opt) {
  var src = DEDICATED_SOURCES[opt];
  var isComp = isComplicationOption(opt);

  if (!src && !isComp) {
    stopSlotSub(slotIdx);
    return;
  }

  if (!pluginsSupported()) {
    stopSlotSub(slotIdx);
    sendSlotData(slotIdx, comps.UNSUPPORTED);
    return;
  }

  if (slotSubs[slotIdx] && slotSubs[slotIdx].opt === opt) return;
  stopSlotSub(slotIdx);

  slotSubs[slotIdx] = isComp
    ? subscribeComplication(slotIdx, opt - OPTION_COMPLICATION_BASE)
    : subscribeDedicated(slotIdx, src);
  slotSubs[slotIdx].opt = opt;
}

function syncSubscriptions(settings) {
  ensureComplicationsSub();
  for (var i = 0; i < ARC_KEYS.length; i++) {
    syncSlotSub(i, parseInt(settings[ARC_KEYS[i] + '_Option'], 10));
  }
  var bottomOpts = Array.isArray(settings.Bottom_Options) ? settings.Bottom_Options : [];
  for (var b = 0; b < MAX_BOTTOM_ITEMS; b++) {
    var opt = b < bottomOpts.length ? parseInt(bottomOpts[b], 10) : -1;
    syncSlotSub(BOTTOM_BASE_SLOT + b, opt);
  }
}

// ---------------------------------------------------------------------------
// Config page: which plugin options can be selected right now?
// ---------------------------------------------------------------------------

function refreshComplicationsSub() {
  if (compSub && typeof compSub.unsubscribe === 'function') {
    try { compSub.unsubscribe(); } catch (e) {}
  }
  compSub = null;
  return ensureComplicationsSub();
}

function readComplicationEntries(cb) {
  var done = false;
  function onReady(entries) {
    if (done) return;
    done = true;
    cb(entries);
  }
  compWaiters.push(onReady);
  setTimeout(function() {
    if (done) return;
    var idx = compWaiters.indexOf(onReady);
    if (idx !== -1) compWaiters.splice(idx, 1);
    onReady(cachedCompEntries);
  }, 800);
  if (!refreshComplicationsSub()) {
    onReady(cachedCompEntries);
  }
}

function queryPermission(name) {
  if (!name || !Pebble.permissions || typeof Pebble.permissions.query !== 'function') {
    return Promise.resolve('granted');
  }
  return Promise.resolve(Pebble.permissions.query(name)).catch(function() { return 'granted'; });
}

function getStatus(cb) {
  var status = {};
  if (!pluginsSupported()) {
    var reason = "Plugins aren't supported by your Pebble app (needs version 2.0.0 or later).";
    Object.keys(DEDICATED_SOURCES).forEach(function(opt) {
      status[opt] = { enabled: false, reason: reason };
    });
    for (var s = 1; s <= SLOT_COUNT; s++) {
      status[OPTION_COMPLICATION_BASE + s] = { enabled: false, reason: reason };
    }
    cb(status);
    return;
  }

  var permChecks = Object.keys(CATEGORY_PERMISSION).map(function(cat) {
    var perm = CATEGORY_PERMISSION[cat];
    return queryPermission(perm).then(function(state) {
      if (state === 'denied') {
        var reason = perm + ' permission is denied for this watchface. Allow it in the Pebble app to use this reading.';
        Object.keys(DEDICATED_SOURCES).forEach(function(opt) {
          if (DEDICATED_SOURCES[opt].category === cat) {
            status[opt] = { enabled: false, reason: reason };
          }
        });
      }
    });
  });

  readComplicationEntries(function(entries) {
    var pending = permChecks.slice();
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
              status[opt] = {
                enabled: false,
                detail: detail,
                reason: perm + ' permission is denied for this watchface. Allow it in the Pebble app to use this reading.'
              };
            }
          }));
        })(n);
      }
    }
    Promise.all(pending).then(function() { cb(status); }, function() { cb(status); });
  });
}

module.exports = {
  sync: syncSubscriptions,
  getStatus: getStatus
};
