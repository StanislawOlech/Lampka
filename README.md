# Lampka

To enable Wi-Fi time synchronization, set `WIFI_SSID` and `WIFI_PASSWORD` in
`include/secrets.hpp` using `include/secrets.example.hpp` as a template. Set
`TZ_INFO` to the POSIX timezone string for your location (the default is UTC).
The firmware uses SNTP to obtain time; if Wi-Fi or time synchronization
is unavailable, the daylight LEDs remain off until time becomes available.
At startup, daylight mode downloads dawn, sunrise, sunset, and dusk from
sunrise-sunset.org for Kraków (50.06143, 19.93658). Solar times and the clock
are compared in UTC, and the LED display is updated once per minute.

## Future improvements
- Add rest of modes
- Make mode a class
- Add namespaces