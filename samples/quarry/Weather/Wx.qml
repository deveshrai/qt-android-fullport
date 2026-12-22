// Weather words, icons, colours and units; the summary sentence and the warnings worked
// out from the forecast.
pragma Singleton
import QtQuick

QtObject {
    // Settings (Main binds them to saved settings).
    property int tempUnit: 0      // °C, °F
    property int windUnit: 0      // km/h, mph, m/s, kn
    property int pressureUnit: 0  // hPa, inHg

    function t(c) { return Math.round(tempUnit === 1 ? c * 9 / 5 + 32 : c) + "°" }
    function wind(kmh) {
        const f = [1, 0.621371, 1 / 3.6, 0.539957][windUnit]
        return Math.round(kmh * f) + " " + ["km/h", "mph", "m/s", "kn"][windUnit]
    }
    function pressure(hpa) { return pressureUnit === 1 ? (hpa * 0.02953).toFixed(2) + " inHg" : Math.round(hpa) + " hPa" }

    // Open-Meteo's WMO weather codes: [kind, words]. Kinds pick the icon and the sky.
    function describe(code, day) {
        const c = Number(code)
        if (c <= 1) return [day ? 0 : 1, c === 0 ? qsTr("Clear") : qsTr("Mostly clear")]
        if (c === 2) return [day ? 2 : 3, qsTr("Partly cloudy")]
        if (c === 3) return [4, qsTr("Cloudy")]
        if (c === 45 || c === 48) return [5, qsTr("Fog")]
        if (c >= 51 && c <= 55) return [6, qsTr("Drizzle")]
        if (c === 56 || c === 57) return [10, qsTr("Freezing drizzle")]
        if (c === 61) return [7, qsTr("Light rain")]
        if (c === 63) return [7, qsTr("Rain")]
        if (c === 65) return [7, qsTr("Heavy rain")]
        if (c === 66 || c === 67) return [10, qsTr("Freezing rain")]
        if (c === 71) return [8, qsTr("Light snow")]
        if (c === 73) return [8, qsTr("Snow")]
        if (c === 75) return [8, qsTr("Heavy snow")]
        if (c === 77) return [8, qsTr("Snow grains")]
        if (c === 80) return [7, qsTr("Showers")]
        if (c === 81) return [7, qsTr("Rain showers")]
        if (c === 82) return [7, qsTr("Violent showers")]
        if (c === 85 || c === 86) return [8, qsTr("Snow showers")]
        if (c === 95) return [9, qsTr("Thunderstorms")]
        if (c === 96 || c === 99) return [9, qsTr("Thunderstorms with hail")]
        return [4, qsTr("Cloudy")]
    }
    function icon(kind) { return ["☀️", "🌙", "⛅", "☁️", "☁️", "🌫️", "🌦️", "🌧️", "❄️", "⛈️", "🧊"][kind] || "☁️" }
    // The sky behind the overview: top and bottom of a gradient.
    function sky(kind) {
        switch (kind) {
        case 0: return ["#1d4ed8", "#0c4a6e"]
        case 1: return ["#111c44", "#020617"]
        case 2: return ["#1e40af", "#334155"]
        case 3: return ["#1e2a4a", "#0b1220"]
        case 5: return ["#475569", "#1e293b"]
        case 6: case 7: return ["#1e3a5f", "#0f172a"]
        case 8: case 10: return ["#475569", "#1e3a8a"]
        case 9: return ["#312e81", "#0f172a"]
        default: return ["#334155", "#111827"]
        }
    }
    function compass(deg) { return ["N", "NE", "E", "SE", "S", "SW", "W", "NW"][Math.round(((deg % 360) + 360) % 360 / 45) % 8] }
    function uvLevel(uv) { return uv < 3 ? qsTr("Low") : uv < 6 ? qsTr("Moderate") : uv < 8 ? qsTr("High") : uv < 11 ? qsTr("Very high") : qsTr("Extreme") }
    function aqiLevel(a) { return a <= 50 ? qsTr("Good") : a <= 100 ? qsTr("Moderate") : a <= 150 ? qsTr("Unhealthy for some") : a <= 200 ? qsTr("Unhealthy") : a <= 300 ? qsTr("Very unhealthy") : qsTr("Hazardous") }

    function date(s) { return new Date(s.length <= 10 ? s + "T00:00:00" : s) }
    function daysBetween(a, b) { return Math.round((date(b) - date(a)) / 86400000) }
    function dayName(day, today) {
        const n = daysBetween(today, day)
        return n === 0 ? qsTr("Today") : n === 1 ? qsTr("Tomorrow") : Qt.formatDate(date(day), "dddd")
    }
    function wet(code) {
        const c = Number(code)
        if ((c >= 71 && c <= 77) || c === 85 || c === 86) return qsTr("Snow")
        if (c >= 51 && c <= 67 || (c >= 80 && c <= 82)) return qsTr("Rain")
        if (c >= 95) return qsTr("Thunderstorms")
        return ""
    }

    // "Partly cloudy now. Today: rain, high 18°. Rain likely on Thursday."
    function summary(fc) {
        const now = describe(fc.current.weather_code, fc.current.is_day)[1]
        const hour = date(fc.current.time).getHours()
        const d = fc.daily
        let s = now + " " + qsTr("now")
        const i = hour >= 15 ? 1 : 0
        if (d.time.length > i)
            s += ". " + (hour >= 15 ? qsTr("Tomorrow") : qsTr("Today")) + ": "
                 + describe(d.weather_code[i], true)[1].toLowerCase() + ", " + qsTr("high") + " " + t(d.temperature_2m_max[i])
        const today = fc.current.time.slice(0, 10)
        for (let k = 0; k < Math.min(7, d.time.length); ++k) {
            if (d.precipitation_probability_max[k] >= 60 && wet(d.weather_code[k])) {
                const n = daysBetween(today, d.time[k])
                const when = n === 0 ? qsTr("today") : n === 1 ? qsTr("tomorrow") : qsTr("on %1").arg(Qt.formatDate(date(d.time[k]), "dddd"))
                s += ". " + wet(d.weather_code[k]) + " " + qsTr("likely") + " " + when
                break
            }
        }
        return s + "."
    }

    // Warnings from the forecast, anywhere: [{title, detail, level 1..2}].
    function derivedAlerts(fc) {
        const d = fc.daily, today = fc.current.time.slice(0, 10), out = []
        for (let k = 0; k < Math.min(7, d.time.length); ++k) {
            const name = dayName(d.time[k], today)
            const on = k <= 1 ? name.toLowerCase() : qsTr("on %1").arg(name)
            const code = d.weather_code[k], hi = d.temperature_2m_max[k], lo = d.temperature_2m_min[k]
            const gust = d.wind_gusts_10m_max[k], mm = d.precipitation_sum[k], chance = d.precipitation_probability_max[k]
            if (code >= 95) out.push({ title: qsTr("Thunderstorms %1").arg(on), detail: qsTr("%1% chance; lightning, downpours and gusts possible.").arg(chance), level: 2 })
            if (hi >= 35) out.push({ title: qsTr("Extreme heat %1").arg(on), detail: qsTr("A high of %1: drink water and keep out of the midday sun.").arg(t(hi)), level: 2 })
            else if (hi >= 32) out.push({ title: qsTr("Heat %1").arg(on), detail: qsTr("A high of %1.").arg(t(hi)), level: 1 })
            if (lo <= -10) out.push({ title: qsTr("Severe cold %1").arg(on), detail: qsTr("Down to %1.").arg(t(lo)), level: 2 })
            else if (lo <= 0) out.push({ title: qsTr("Frost %1").arg(on), detail: qsTr("Down to %1: ice on roads and plants at risk.").arg(t(lo)), level: 1 })
            if (gust >= 75) out.push({ title: qsTr("Damaging wind %1").arg(on), detail: qsTr("Gusts up to %1.").arg(wind(gust)), level: 2 })
            else if (gust >= 55) out.push({ title: qsTr("Strong wind %1").arg(on), detail: qsTr("Gusts up to %1.").arg(wind(gust)), level: 1 })
            if (mm >= 20 && code < 95) out.push({ title: qsTr("%1 %2").arg(wet(code) === qsTr("Snow") ? qsTr("Heavy snow") : qsTr("Heavy rain")).arg(on), detail: qsTr("About %1 mm; %2% chance.").arg(Math.round(mm)).arg(chance), level: 1 })
            if (d.uv_index_max[k] >= 8 && k <= 1) out.push({ title: qsTr("Very high UV %1").arg(on), detail: qsTr("UV index %1: sunscreen and shade at midday.").arg(Math.round(d.uv_index_max[k])), level: 1 })
        }
        return out.slice(0, 4)
    }

    // The next 24 hours from now: [{time, temp, chance, code, day}].
    function next24(fc) {
        const h = fc.hourly, now = fc.current.time.slice(0, 13)
        let i = h.time.findIndex(x => x.slice(0, 13) >= now)
        if (i < 0) i = 0
        const out = []
        for (let k = i; k < Math.min(i + 24, h.time.length); ++k)
            out.push({ time: h.time[k], temp: h.temperature_2m[k], chance: h.precipitation_probability[k], code: h.weather_code[k], day: h.is_day[k] })
        return out
    }
    function pressureTrend(fc) {
        const h = fc.hourly, now = fc.current.time.slice(0, 13)
        const i = h.time.findIndex(x => x.slice(0, 13) >= now)
        if (i < 3) return ""
        const diff = h.pressure_msl[i] - h.pressure_msl[i - 3]
        return diff > 1 ? qsTr("rising") : diff < -1 ? qsTr("falling") : qsTr("steady")
    }
}
