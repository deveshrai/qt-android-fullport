# Weather

The weather for your places, in a dark design whose sky follows the weather. A Qt Quick
port of PeroxIDE's
[weather-dashboard](https://github.com/deveshrai/perox-tools/tree/main/examples/weather-dashboard),
built and run with Quarry on Android; the same source runs on desktop Qt (CMake).

- **Places**: search any city (Open-Meteo's geocoding), keep as many as you like, each with
  its temperature, sky and local time; remove one with its ×.
- **Overview**: temperature, sky, feels-like and the day's range; a sentence about what's
  coming; the next 24 hours as a line and a strip; the week, each day's range on the week's
  scale with now marked; humidity and dew point, wind and gusts, pressure and its trend, UV
  with sunrise and sunset, visibility, and air quality.
- **Alerts**: official ones from NOAA's National Weather Service for US places, and
  everywhere, warnings worked out from the forecast (thunderstorms, heat, frost, wind,
  heavy rain or snow, very high UV).
- **Radar**: the last two hours of precipitation (RainViewer) over a darkened OpenStreetMap
  map, animated, with a slider to scrub and zoom buttons.
- **Airports**: METARs from aviationweather.gov, decoded (flight category, wind, visibility,
  clouds, temperature, altimeter), with the raw report and the TAF.
- **History**: today's high and low against the same date in each of the last 20 years, the
  records, and the last 30 days against the usual (Open-Meteo's archive).
- **Settings**: °C or °F; km/h, mph, m/s or knots; hPa or inHg; refresh every 10–60 minutes;
  official alerts on or off.
- **Offline**: each place's last forecast is kept, so the app opens with it and says how old
  it is.

No service needs a key. Requests go through `XMLHttpRequest` (and `Image` for tiles) on a
network manager that names the app (OpenStreetMap refuses anonymous clients) and caches on
disk (`main.cpp`).

## Any screen size

Wide: places in a sidebar, pages as tabs. Narrow: Places becomes the first tab. Sizes follow
the font (`FontMetrics`).

## Android

HTTPS needs OpenSSL in the app's package. Quarry provides it; elsewhere, Qt Creator's
Android settings can download Qt's prebuilt OpenSSL (`android_openssl`), which
`CMakeLists.txt` picks up.

Its Qt Widgets twin: [WeatherWidgets](../WeatherWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
