// Converts a plugin property (a map of shapes) into what the watch displays.
// Shape preference: numericValue > boolean > unsupported.
// percent: 0-100, or -1 (unsupported) / -2 (permission not allowed)
var UNSUPPORTED = { percent: -1, label: '-' };
var NO_PERMISSION = { percent: -2, label: '-' };
var LABEL_MAX = 7;

var CONDITION_CODES = {
  // Pebble WeatherType / weather:location condition_code values
  sun:              { label: 'SUN',  percent: 100 },
  partly_cloudy:    { label: 'PCLD', percent: 88 },
  cloudy:           { label: 'CLD',  percent: 75 },
  cloudy_day:       { label: 'CLD',  percent: 75 },
  light_rain:       { label: 'LRN',  percent: 63 },
  heavy_rain:       { label: 'HRN',  percent: 50 },
  light_snow:       { label: 'LSNW', percent: 38 },
  heavy_snow:       { label: 'HSNW', percent: 25 },
  rain_and_snow:    { label: 'RSNW', percent: 13 },
  generic:          { label: '-',    percent: 0 },
  unknown:          { label: '-',    percent: 0 },
  // Common condition aliases & weather provider strings
  clear:            { label: 'SUN',  percent: 100 },
  mostly_clear:     { label: 'SUN',  percent: 100 },
  mainly_clear:     { label: 'SUN',  percent: 100 },
  mostly_cloudy:    { label: 'PCLD', percent: 88 },
  overcast:         { label: 'OVR',  percent: 75 },
  fog:              { label: 'FOG',  percent: 63 },
  mist:             { label: 'FOG',  percent: 63 },
  haze:             { label: 'FOG',  percent: 63 },
  drizzle:          { label: 'DRZZ', percent: 55 },
  freezing_drizzle: { label: 'DRZZ', percent: 55 },
  rain:             { label: 'RAIN', percent: 50 },
  showers:          { label: 'RAIN', percent: 50 },
  freezing_rain:    { label: 'RAIN', percent: 50 },
  snow:             { label: 'SNOW', percent: 30 },
  snow_showers:     { label: 'SNOW', percent: 30 },
  sleet:            { label: 'RSNW', percent: 13 },
  thunderstorm:     { label: 'STRM', percent: 10 },
  storm:            { label: 'STRM', percent: 10 },
  tstorm:           { label: 'STRM', percent: 10 },
  wind:             { label: 'WIND', percent: 75 },
  windy:            { label: 'WIND', percent: 75 },
  hail:             { label: 'HAIL', percent: 20 }
};

// PebbleOS WeatherType enum values for numeric condition_code payloads
var NUMERIC_CONDITION_CODES = {
  0:   'partly_cloudy',
  1:   'cloudy',
  2:   'light_snow',
  3:   'light_rain',
  4:   'heavy_rain',
  5:   'heavy_snow',
  6:   'generic',
  7:   'sun',
  8:   'rain_and_snow',
  255: 'unknown'
};

function isPlaceholder(s) {
  var t = String(s).trim();
  return t === '' || t === '-' || t === '?';
}

function lookupConditionCode(val) {
  if (typeof val === 'number' && isFinite(val)) {
    var mapped = NUMERIC_CONDITION_CODES[Math.round(val)];
    var entry = mapped ? CONDITION_CODES[mapped] : null;
    return entry ? { label: entry.label, percent: entry.percent, raw: mapped } : null;
  }
  if (typeof val === 'string' && val.trim() !== '') {
    var trimmed = val.trim();
    if (/^\d+$/.test(trimmed)) {
      var numMapped = NUMERIC_CONDITION_CODES[parseInt(trimmed, 10)];
      var numEntry = numMapped ? CONDITION_CODES[numMapped] : null;
      if (numEntry) return { label: numEntry.label, percent: numEntry.percent, raw: numMapped };
    }
    var key = trimmed.toLowerCase().replace(/[\s-]+/g, '_');
    var strEntry = CONDITION_CODES[key];
    return strEntry ? { label: strEntry.label, percent: strEntry.percent, raw: trimmed } : null;
  }
  return null;
}

function formatConditionResult(cond, fullLabel, propName) {
  var useRaw = fullLabel && propName === 'condition_code' && cond.label !== '-';
  return {
    percent: cond.percent,
    label: useRaw ? cond.raw : cond.label
  };
}

function clamp(n, lo, hi) { return Math.max(lo, Math.min(hi, n)); }

function formatNumber(v, unit) {
  var s = String(Math.round(v * 10) / 10);
  return unit ? s + unit : s;
}

function trimLabel(s, maxLen) {
  s = String(s);
  if (maxLen === 0) return s;
  var limit = maxLen || LABEL_MAX;
  return s.length > limit ? s.slice(0, limit) : s;
}

function toDisplay(prop, fullLabel, propName, bounds) {
  if (!prop || typeof prop !== 'object') return UNSUPPORTED;
  var shortText = prop.shortText && typeof prop.shortText.text === 'string'
    ? prop.shortText.text : null;

  if (shortText !== null) {
    var cond = lookupConditionCode(shortText);
    if (cond) {
      return formatConditionResult(cond, fullLabel, propName);
    }
  }

  var n = prop.numericValue;
  if (propName === 'condition_code' && n && typeof n.value === 'number' && isFinite(n.value)) {
    var numCond = lookupConditionCode(n.value);
    if (numCond) {
      return formatConditionResult(numCond, fullLabel, propName);
    }
  }

  if (n && typeof n.value === 'number' && isFinite(n.value)) {
    var percent = 50;
    if (bounds && typeof bounds.min === 'number' && typeof bounds.max === 'number' && bounds.max > bounds.min) {
      percent = (n.value - bounds.min) * 100 / (bounds.max - bounds.min);
    } else if (typeof n.min === 'number' && typeof n.max === 'number' && n.max > n.min) {
      percent = (n.value - n.min) * 100 / (n.max - n.min);
    } else if (n.unit === '%') {
      percent = n.value;
    }
    var labelText = (shortText !== null && !isPlaceholder(shortText))
      ? shortText : formatNumber(n.value, n.unit);
    return {
      percent: clamp(Math.round(percent), 0, 100),
      label: trimLabel(labelText, fullLabel ? 0 : LABEL_MAX)
    };
  }

  var b = prop.boolean;
  if (b && typeof b.value === 'boolean') {
    var boolText = (shortText !== null && !isPlaceholder(shortText))
      ? shortText : (b.value ? 'On' : 'Off');
    return {
      percent: b.value ? 100 : 0,
      label: trimLabel(boolText, fullLabel ? 0 : LABEL_MAX)
    };
  }

  if (shortText !== null && !isPlaceholder(shortText)) {
    return {
      percent: 50,
      label: trimLabel(shortText, fullLabel ? 0 : 4)
    };
  }

  return UNSUPPORTED;
}

module.exports = {
  toDisplay: toDisplay,
  UNSUPPORTED: UNSUPPORTED,
  NO_PERMISSION: NO_PERMISSION
};
