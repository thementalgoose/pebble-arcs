// Converts a plugin property (a map of shapes) into what the watch displays.
// Shape preference: numericValue > boolean > unsupported.
// percent: 0-100, or -1 (unsupported) / -2 (permission not allowed)
var UNSUPPORTED = { percent: -1, label: '-' };
var NO_PERMISSION = { percent: -2, label: '-' };
var LABEL_MAX = 7;

var CONDITION_CODES = {
  sun:           { label: 'SUN',  percent: 100 },
  partly_cloudy: { label: 'PCLD', percent: 88 },
  cloudy:        { label: 'CLD',  percent: 75 },
  light_rain:    { label: 'LRN',  percent: 63 },
  heavy_rain:    { label: 'HRN',  percent: 50 },
  light_snow:    { label: 'LSNW', percent: 38 },
  heavy_snow:    { label: 'HSNW', percent: 25 },
  rain_and_snow: { label: 'RSNW', percent: 13 },
  unknown:       { label: '-',    percent: 0 }
};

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

function toDisplay(prop, fullLabel) {
  if (!prop || typeof prop !== 'object') return UNSUPPORTED;
  var shortText = prop.shortText && typeof prop.shortText.text === 'string'
    ? prop.shortText.text : null;

  var n = prop.numericValue;
  if (n && typeof n.value === 'number' && isFinite(n.value)) {
    var percent = 50;
    if (typeof n.min === 'number' && typeof n.max === 'number' && n.max > n.min) {
      percent = (n.value - n.min) * 100 / (n.max - n.min);
    } else if (n.unit === '%') {
      percent = n.value;
    }
    return {
      percent: clamp(Math.round(percent), 0, 100),
      label: trimLabel(shortText !== null ? shortText : formatNumber(n.value, n.unit), fullLabel ? 0 : LABEL_MAX)
    };
  }

  var b = prop.boolean;
  if (b && typeof b.value === 'boolean') {
    return {
      percent: b.value ? 100 : 0,
      label: trimLabel(shortText !== null ? shortText : (b.value ? 'On' : 'Off'), fullLabel ? 0 : LABEL_MAX)
    };
  }

  if (shortText !== null && shortText.trim() !== '') {
    var key = shortText.toLowerCase().trim().replace(/[\s-]+/g, '_');
    if (CONDITION_CODES[key]) {
      return {
        percent: CONDITION_CODES[key].percent,
        label: CONDITION_CODES[key].label
      };
    }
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
