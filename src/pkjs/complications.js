// Converts a Pebble Plugin property into raw slot data for the watch.
// The watch handles unit conversion (°C/°F), range percentage, and label formatting.
var SLOT_DATA = {
  UNAVAILABLE:   0,
  NO_PERMISSION: 1,
  NUMBER:        2,
  TEMP_C:        3,
  PERCENT:       4,
  BOOL:          5
};

var UNSUPPORTED   = { type: SLOT_DATA.UNAVAILABLE,   value: 0, text: '-' };
var NO_PERMISSION = { type: SLOT_DATA.NO_PERMISSION, value: 0, text: '-' };
var TEXT_MAX = 63;

var TEMP_PROPS = {
  temperature: true,
  feels_like: true,
  high: true,
  low: true,
  hourly_temperature: true
};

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

function trimText(s) {
  var str = String(s || '');
  return str.length > TEXT_MAX ? str.slice(0, TEXT_MAX) : str;
}

function lookupConditionCode(val) {
  if (typeof val === 'number' && isFinite(val)) {
    var mapped = NUMERIC_CONDITION_CODES[Math.round(val)];
    var entry = mapped ? CONDITION_CODES[mapped] : null;
    return entry ? { label: entry.label, percent: entry.percent } : null;
  }
  if (typeof val === 'string' && val.trim() !== '') {
    var trimmed = val.trim();
    if (/^\d+$/.test(trimmed)) {
      var numMapped = NUMERIC_CONDITION_CODES[parseInt(trimmed, 10)];
      var numEntry = numMapped ? CONDITION_CODES[numMapped] : null;
      if (numEntry) return { label: numEntry.label, percent: numEntry.percent };
    }
    var key = trimmed.toLowerCase().replace(/[\s-]+/g, '_');
    var strEntry = CONDITION_CODES[key];
    return strEntry ? { label: strEntry.label, percent: strEntry.percent } : null;
  }
  return null;
}

function extractTempC(prop) {
  if (!prop || typeof prop !== 'object') return null;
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
  if (val === null) return null;
  if (isFahrenheit) val = (val - 32) * 5 / 9;
  return Math.round(val);
}

function isTemperatureProp(prop, propName) {
  if (TEMP_PROPS[propName]) return true;
  var unit = prop.numericValue && prop.numericValue.unit;
  if (unit && /^[°\s]?[cf]$/i.test(String(unit).trim())) return true;
  return false;
}

function toRawData(prop, propName) {
  if (!prop || typeof prop !== 'object') return UNSUPPORTED;
  var shortText = prop.shortText && typeof prop.shortText.text === 'string'
    ? prop.shortText.text : null;

  if (shortText !== null) {
    var cond = lookupConditionCode(shortText);
    if (cond) {
      return { type: SLOT_DATA.PERCENT, value: cond.percent, text: cond.label };
    }
  }

  var n = prop.numericValue;
  if (propName === 'condition_code' && n && typeof n.value === 'number' && isFinite(n.value)) {
    var numCond = lookupConditionCode(n.value);
    if (numCond) {
      return { type: SLOT_DATA.PERCENT, value: numCond.percent, text: numCond.label };
    }
  }

  if (isTemperatureProp(prop, propName)) {
    var tempC = extractTempC(prop);
    if (tempC !== null) {
      return { type: SLOT_DATA.TEMP_C, value: tempC, text: '' };
    }
  }

  if (n && typeof n.value === 'number' && isFinite(n.value)) {
    return {
      type: SLOT_DATA.NUMBER,
      value: Math.round(n.value),
      text: trimText(n.unit || '')
    };
  }

  var b = prop.boolean;
  if (b && typeof b.value === 'boolean') {
    var boolText = (shortText !== null && !isPlaceholder(shortText))
      ? shortText : (b.value ? 'On' : 'Off');
    return {
      type: SLOT_DATA.BOOL,
      value: b.value ? 1 : 0,
      text: trimText(boolText)
    };
  }

  if (shortText !== null && !isPlaceholder(shortText)) {
    return {
      type: SLOT_DATA.PERCENT,
      value: 50,
      text: trimText(shortText)
    };
  }

  return UNSUPPORTED;
}

module.exports = {
  SLOT_DATA: SLOT_DATA,
  UNSUPPORTED: UNSUPPORTED,
  NO_PERMISSION: NO_PERMISSION,
  toRawData: toRawData
};
