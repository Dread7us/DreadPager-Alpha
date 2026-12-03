# Configuration

## On the Pager

Settings include wheel direction, screen brightness, keyboard lighting, automatic screen timeout, idle sleep, haptic alerts and battery warning threshold. Each tool exposes its applicable range, timing, recording or volume controls. Satellite settings include observer source, coordinates, minimum elevation, lead time, and internet profile. These are stored in private NVS, not in this repository.

Keyboard lighting can turn off after inactivity, stay on while the display is on, or remain off. Screen off also turns off keyboard lighting. Active recording or radio work prevents automatic deep sleep.

## Build defaults

Copy `config/AppLocal.example.h` to `src/AppLocal.h` (ignored). Include only the overrides you need. Existing saved preferences take priority over defaults.

| Macro | Default | Purpose |
|---|---|---|
| DREAD_VERSION / DREAD_BRAND | 0.5.0 / DREADPAGER | Build metadata and display brand |
| DREAD_BACKGROUND / DREAD_PANEL / DREAD_ACCENT | graphite / graphite panel / amber | Theme colors |
| DREAD_DEFAULT_BRIGHTNESS | 12 | Initial screen level, 1ÃƒÂ¢Ã¢â€šÂ¬Ã¢â‚¬Å“16 |
| DREAD_DEFAULT_AUTO_SCREEN_SECONDS | 60 | Initial timeout: 0, 30, 60, 120 |
| DREAD_DEFAULT_REVERSE_WHEEL | true | Initial rotary direction |
| DREAD_ORBIT_URL | CelesTrak ISS CSV | HTTPS orbit source, must resolve to ISS 25544 |
| DREAD_ORBIT_REFRESH_SECONDS | 21600 | Minimum request interval, clamped to at least 7200 |
| DREAD_ORBIT_EXPIRE_SECONDS | 604800 | Maximum model age for display |
| DREAD_ORBIT_ALERT_MAX_AGE_SECONDS | 172800 | Stricter maximum age for alerts |
| DREAD_IMAGE_REFRESH_SECONDS | 1800 | Image cache request interval |
| DREAD_NETWORK_TIMEOUT_SECONDS | 60 | Bounded body-transfer duration |
| DREAD_WIFI_CONNECT_TIMEOUT_SECONDS | 30 | Connection window, clamped 5â€“60 seconds |
| DREAD_TLS_USE_PSRAM | true | Prefer external RAM for secure-connection working memory, with internal fallback |
| DREAD_IMAGE_MAX_BYTES | 262144 | Compressed image limit; baseline JPEG only |
| DREAD_PASS_MIN_ELEVATION | 10 | Initial threshold: 0, 5, 10, 20, 30 degrees |
| DREAD_PASS_SEARCH_HOURS | 36 | Cooperative prediction window |
| DREAD_PASS_SAMPLES_PER_TICK | 8 | Bounded prediction batch, clamped 1ÃƒÂ¢Ã¢â€šÂ¬Ã¢â‚¬Å“16 |
| DREAD_GOES_WEST_URL / DREAD_GOES_EAST_URL | NOAA small GeoColor images | HTTPS baseline JPEG source |
| DREAD_GIBS_WMS_URL / DREAD_GIBS_LAYER | NASA GIBS / MODIS Terra true color | Daily composite provider |
| DREAD_GIBS_LAG_DAYS | 2 | NASA composite lag in UTC days, clamped 1ÃƒÂ¢Ã¢â€šÂ¬Ã¢â‚¬Å“14, to allow processing time; displayed image records its requested date |
| DREAD_SPACE_USER_AGENT | project URL and version | Request identification |

Hardware pins and electrical limits are tied to the verified board. Do not treat them as cosmetic settings. CPU remains at the supported 240 MHz; efficiency comes from stopping unused work and sleeping when idle.

No tokens or API keys are needed for the default public satellite sources. If adding authenticated providers, keep credentials in private runtime storage, never source, URLs in screenshots, serial logs, or Git history. Device flash backups can contain credentials even if the source does not. Standard NVS is not a claim of encrypted storage.


## Units, local dates, and clock

Open **Settings Ã¢â€ â€™ Units / date & time**. Turn the wheel to select a row and press to change it. The Imperial/Metric preset sets distance, altitude, speed and temperature together; each can then be customized. Choices are stored on the device and used by GPS, ISS views, battery temperature, image timestamps, the header clock, and newly created GPS CSV files. A running GPS track rolls into a new file when preferences change, so one file never mixes unit schemas. Existing files remain unchanged. Radio frequency, signal strength, electrical values, orbital calculations and raw protocol data retain their standard scientific units.

Choose MM/DD/YYYY, DD/MM/YYYY or YYYY-MM-DD; 12-hour or 24-hour clock; UTC, a US time zone with automatic daylight saving, or a fixed UTC offset. Fixed offsets support 15-minute steps from UTCÃ¢Ë†â€™12 to UTC+14 and do not apply daylight saving. Mountain with auto DST follows the US Mountain rule; choose a fixed offset for Arizona or other exceptions. A new installation defaults to Imperial, MM/DD/YYYY, 12-hour time, and US Pacific.

**Set date / time** accepts the format displayed on screen, for example `12/03/2026 7:30 PM` or `2026-12-03 19:30`. Seconds are optional. Type on the keyboard; wheel-select Save, Clear, or Cancel. Invalid dates and skipped spring DST times are rejected. A repeated fall DST hour selects standard time. Supported years are 2020Ã¢â‚¬â€œ2099. GPS synchronization remains available as a separate row. The hardware clock stays in UTC internally so satellite calculations and secure connections remain consistent.

The two-row header preserves brand, version, US915 band, uptime and battery while adding local time and date/zone. Its original font sizes are preserved. Single-line fields have a fixed line height and ellipsis overflow; longer headings use a readable 14-point font rather than wrapping into content. Multi-line detail panels explicitly opt in to wrapping. Connection status has a wider reserved slot.

NASA composite dates refer to a whole UTC observation day: their date order follows your preference without shifting that day into a different local date. NOAA observation timestamps and download timestamps use your selected time zone. Machine-readable caches retain canonical timestamps.


### USB standby and automatic sleep

When external USB power is detected, automatic deep sleep is blocked so the serial connection remains reachable. The screen and keyboard still turn off normally, and active services continue at full CPU performance. This applies even with no host connection or diagnostic wake lease, avoiding a reset after inactivity. Charger state is read at most once a second while evaluating the idle deadline. After unplugging USB, normal idle sleep resumes on battery. The explicit Power off command and timed sleep diagnostics still work and can intentionally disconnect USB; wake those with the hardware button.


### Download retry overrides

| Option | Default | Behavior |
|---|---|---|
| DREAD_NETWORK_MAX_ATTEMPTS | 3 | Clamped1–3; satellite/orbit GET jobs only |
| DREAD_NETWORK_RETRY_BUDGET_SECONDS | 180 | Shared scheduling budget, clamped60–300 seconds |
| DREAD_NETWORK_TIMEOUT_SECONDS | 60 | Absolute body window, clamped5–120 seconds and remaining job time |
| DREAD_NETWORK_IDLE_TIMEOUT_SECONDS | 20 | No-progress body limit, clamped5–30 seconds |
| DREAD_HTTP_CONNECT_TIMEOUT_SECONDS | 15 | TCP connect cap, clamped5–30 seconds and remaining time |

The remaining job budget is shared between connection stages. Existing TLS certificate validation stays enabled. Retry pauses turn Wi-Fi off and keep the interface responsive. These controls are build overrides; normal users simply select Refresh and see automatic retry progress.
