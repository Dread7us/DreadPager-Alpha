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
| DREAD_DEFAULT_BRIGHTNESS | 12 | Initial screen level, 1–16 |
| DREAD_DEFAULT_AUTO_SCREEN_SECONDS | 60 | Initial timeout: 0, 30, 60, 120 |
| DREAD_DEFAULT_REVERSE_WHEEL | true | Initial rotary direction |
| DREAD_ORBIT_URL | CelesTrak ISS CSV | HTTPS orbit source, must resolve to ISS 25544 |
| DREAD_ORBIT_REFRESH_SECONDS | 21600 | Minimum request interval, clamped to at least 7200 |
| DREAD_ORBIT_EXPIRE_SECONDS | 604800 | Maximum model age for display |
| DREAD_ORBIT_ALERT_MAX_AGE_SECONDS | 172800 | Stricter maximum age for alerts |
| DREAD_IMAGE_REFRESH_SECONDS | 1800 | Image cache request interval |
| DREAD_NETWORK_TIMEOUT_SECONDS | 45 | Bounded download duration |
| DREAD_WIFI_CONNECT_TIMEOUT_SECONDS | 30 | Connection window, clamped 5–60 seconds |
| DREAD_TLS_USE_PSRAM | true | Prefer external RAM for secure-connection working memory, with internal fallback |
| DREAD_IMAGE_MAX_BYTES | 262144 | Compressed image limit; baseline JPEG only |
| DREAD_PASS_MIN_ELEVATION | 10 | Initial threshold: 0, 5, 10, 20, 30 degrees |
| DREAD_PASS_SEARCH_HOURS | 36 | Cooperative prediction window |
| DREAD_PASS_SAMPLES_PER_TICK | 8 | Bounded prediction batch, clamped 1–16 |
| DREAD_GOES_WEST_URL / DREAD_GOES_EAST_URL | NOAA small GeoColor images | HTTPS baseline JPEG source |
| DREAD_GIBS_WMS_URL / DREAD_GIBS_LAYER | NASA GIBS / MODIS Terra true color | Daily composite provider |
| DREAD_SPACE_USER_AGENT | project URL and version | Request identification |

Hardware pins and electrical limits are tied to the verified board. Do not treat them as cosmetic settings. CPU remains at the supported 240 MHz; efficiency comes from stopping unused work and sleeping when idle.

No tokens or API keys are needed for the default public satellite sources. If adding authenticated providers, keep credentials in private runtime storage, never source, URLs in screenshots, serial logs, or Git history. Device flash backups can contain credentials even if the source does not. Standard NVS is not a claim of encrypted storage.
