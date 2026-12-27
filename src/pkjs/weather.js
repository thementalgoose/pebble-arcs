function xhrRequest(url, type, callback) {
  var xhr = new XMLHttpRequest();
  xhr.onload = function() {
    if (this.status >= 200 && this.status < 300) {
      callback(this.responseText);
    } else {
      console.log('Weather HTTP error: ' + this.status);
    }
  };
  xhr.onerror = function() {
    console.log('Weather network error');
  };
  xhr.open(type, url);
  xhr.send();
}

// WMO weather code -> condition index (0=CLR, 1=CLD, 2=OVR, 3=FOG, 4=DRZZ, 5=RAIN, 6=SNOW, 7=STRM)
function weatherCodeToCondition(code) {
  console.log('Weather code: ' + code);
  if (code <= 1)  return 0;
  if (code === 2) return 1;
  if (code === 3) return 2;
  if (code <= 48) return 3;
  if (code <= 57) return 4;
  if (code <= 67) return 5;
  if (code <= 77) return 6;
  if (code <= 82) return 5;
  if (code <= 86) return 6;
  return 7;
}

function locationSuccess(pos) {
  var url = 'https://api.open-meteo.com/v1/forecast' +
    '?latitude=' + pos.coords.latitude +
    '&longitude=' + pos.coords.longitude +
    '&current=temperature_2m,weather_code';

  xhrRequest(url, 'GET', function(responseText) {
    var json;
    try {
      json = JSON.parse(responseText);
    } catch (e) {
      console.log('Weather JSON parse error: ' + e.message);
      return;
    }
    if (!json || !json.current) return;
    var temperature = Math.round(json.current.temperature_2m);
    var condition = weatherCodeToCondition(json.current.weather_code);

    Pebble.sendAppMessage(
      { WeatherTemperature: temperature, WeatherCondition: condition },
      function() { console.log('Weather sent: ' + temperature + ' ' + condition); },
      function(e) { console.log('Weather send failed: ' + JSON.stringify(e)); }
    );
  });
}

function locationError(err) {
  console.log('Location error: ' + err.message);
}

function fetchWeather() {
  console.log('Fetching weather...');
  navigator.geolocation.getCurrentPosition(locationSuccess, locationError,
    { timeout: 15000, maximumAge: 300000 });
}

module.exports = {
  fetch: fetchWeather
};
