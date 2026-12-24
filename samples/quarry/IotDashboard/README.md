# IoT Dashboard

A dashboard for the sensors and switches behind an MQTT broker (Mosquitto, EMQX, HiveMQ, Home
Assistant's). A Qt Quick port of PeroxIDE's
[iot-dashboard](https://github.com/deveshrai/perox-tools/tree/main/examples/iot-dashboard).
Tiles in a grid on a desktop, one under another on a phone.

- **Tiles** for a topic: a value with its recent history, a gauge from low to high, a switch
  and a slider that send commands (to the same topic or a command topic such as `…/set`),
  and text. A tile can take one field from a JSON message (`temperature`, `sensor.temp`,
  `values.0`). ✏️ edits, colours, reorders or removes a tile.
- **Alerts**: give a tile limits (above, below). A reading past one shows on the tile, in
  Alerts and as a toast; the alert ends when the reading comes back.
- **Explorer**: every topic the broker sends, live, with message counts and how long ago.
  Pick one to see its last message (indented when it's JSON) and *Make a tile from it*,
  which guesses the kind. Publish to any topic, retained or not.
- **Any broker**: host and port (`mqtts://host` works too), TLS, user name and password,
  client id, the topics to follow (`home/#`, `sensors/+/state`), and a CA file for a
  self-hosted broker. It reconnects by itself after a dropped link, waiting longer between
  tries, and says what went wrong in words.
- **Demo home**: a simulated house (temperatures, humidity, power, solar, a freezer that now
  and then warms up, a door) that obeys its porch light and dimmer, so everything works
  without a broker.
- **Save the dashboard to a file** (without the password) and open one.

The MQTT client (`mqttclient.cpp`) is a small MQTT 3.1.1 implementation on Qt Network
(`QSslSocket`), since Qt MQTT isn't part of every Qt: connect, subscribe and receive at
QoS 0 and 1, publish at QoS 0, keep-alive.

    appIotDashboard --page explorer                                    # open on a page
    appIotDashboard --warm 240                                         # run the demo home 4 minutes ahead
    appIotDashboard --broker test.mosquitto.org --topics '$SYS/broker/uptime'

Its Qt Widgets twin: [IotDashboardWidgets](../IotDashboardWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
