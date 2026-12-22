// The web services (none needs a key). Each call gets JSON, or an error message.
.pragma library

function get(url, done) {
    const xhr = new XMLHttpRequest()
    xhr.onreadystatechange = function () {
        if (xhr.readyState !== XMLHttpRequest.DONE) return
        if (xhr.status >= 200 && xhr.status < 300) {
            try { done(JSON.parse(xhr.responseText), "") }
            catch (e) { done(null, "Unreadable answer from " + url.split("/")[2]) }
        } else {
            done(null, xhr.status ? "HTTP " + xhr.status + " from " + url.split("/")[2]
                                  : "No connection to " + url.split("/")[2])
        }
    }
    xhr.open("GET", url)
    xhr.setRequestHeader("Accept", "application/json")
    xhr.send()
}

function geocodeUrl(name) {
    return "https://geocoding-api.open-meteo.com/v1/search?name=" + encodeURIComponent(name) + "&count=8&language=en&format=json"
}

function forecastUrl(p) {
    return "https://api.open-meteo.com/v1/forecast?latitude=" + p.lat.toFixed(4) + "&longitude=" + p.lon.toFixed(4)
        + "&current=temperature_2m,apparent_temperature,relative_humidity_2m,dew_point_2m,is_day,weather_code,wind_speed_10m,wind_direction_10m,wind_gusts_10m,pressure_msl,precipitation,visibility,uv_index"
        + "&hourly=temperature_2m,precipitation_probability,weather_code,is_day,pressure_msl"
        + "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,precipitation_sum,sunrise,sunset,uv_index_max,wind_speed_10m_max,wind_gusts_10m_max"
        + "&timezone=auto&forecast_days=8"
}

function airUrl(p) {
    return "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=" + p.lat.toFixed(4) + "&longitude=" + p.lon.toFixed(4) + "&current=us_aqi,pm2_5"
}

function archiveUrl(p, start, end) {
    return "https://archive-api.open-meteo.com/v1/archive?latitude=" + p.lat.toFixed(4) + "&longitude=" + p.lon.toFixed(4)
        + "&start_date=" + start + "&end_date=" + end + "&daily=temperature_2m_max,temperature_2m_min&timezone=auto"
}

function nwsAlertsUrl(p) { return "https://api.weather.gov/alerts/active?point=" + p.lat.toFixed(4) + "," + p.lon.toFixed(4) }
function metarUrl(ids) { return "https://aviationweather.gov/api/data/metar?ids=" + encodeURIComponent(ids) + "&format=json" }
function tafUrl(ids) { return "https://aviationweather.gov/api/data/taf?ids=" + encodeURIComponent(ids) + "&format=json" }
const radarIndexUrl = "https://api.rainviewer.com/public/weather-maps.json"
