#pragma once
// Public defaults. Optional AppLocal.h is ignored by Git; never put credentials here.
#if __has_include("AppLocal.h")
#include "AppLocal.h"
#endif
#ifndef DREAD_VERSION
#define DREAD_VERSION "0.5.0"
#endif
#ifndef DREAD_BRAND
#define DREAD_BRAND "DREADPAGER"
#endif
#ifndef DREAD_BACKGROUND
#define DREAD_BACKGROUND 0x0B0E12
#endif
#ifndef DREAD_PANEL
#define DREAD_PANEL 0x151A21
#endif
#ifndef DREAD_ACCENT
#define DREAD_ACCENT 0xFFB52E
#endif
#ifndef DREAD_DEFAULT_BRIGHTNESS
#define DREAD_DEFAULT_BRIGHTNESS 12
#endif
#ifndef DREAD_DEFAULT_AUTO_SCREEN_SECONDS
#define DREAD_DEFAULT_AUTO_SCREEN_SECONDS 60
#endif
#ifndef DREAD_DEFAULT_REVERSE_WHEEL
#define DREAD_DEFAULT_REVERSE_WHEEL true
#endif
#ifndef DREAD_ORBIT_URL
#define DREAD_ORBIT_URL "https://celestrak.org/NORAD/elements/gp.php?CATNR=25544&FORMAT=CSV"
#endif
#ifndef DREAD_ORBIT_REFRESH_SECONDS
#define DREAD_ORBIT_REFRESH_SECONDS 21600
#endif
#ifndef DREAD_ORBIT_EXPIRE_SECONDS
#define DREAD_ORBIT_EXPIRE_SECONDS 604800
#endif
#ifndef DREAD_ORBIT_ALERT_MAX_AGE_SECONDS
#define DREAD_ORBIT_ALERT_MAX_AGE_SECONDS 172800
#endif
#ifndef DREAD_IMAGE_REFRESH_SECONDS
#define DREAD_IMAGE_REFRESH_SECONDS 1800
#endif
#ifndef DREAD_NETWORK_TIMEOUT_SECONDS
#define DREAD_NETWORK_TIMEOUT_SECONDS 45
#endif
#ifndef DREAD_IMAGE_MAX_BYTES
#define DREAD_IMAGE_MAX_BYTES 262144
#endif
#ifndef DREAD_PASS_MIN_ELEVATION
#define DREAD_PASS_MIN_ELEVATION 10
#endif
#ifndef DREAD_PASS_SEARCH_HOURS
#define DREAD_PASS_SEARCH_HOURS 36
#endif
#ifndef DREAD_GOES_WEST_URL
#define DREAD_GOES_WEST_URL "https://cdn.star.nesdis.noaa.gov/GOES18/ABI/FD/GEOCOLOR/339x339.jpg"
#endif
#ifndef DREAD_GOES_EAST_URL
#define DREAD_GOES_EAST_URL "https://cdn.star.nesdis.noaa.gov/GOES19/ABI/FD/GEOCOLOR/339x339.jpg"
#endif
#ifndef DREAD_GIBS_WMS_URL
#define DREAD_GIBS_WMS_URL "https://gibs.earthdata.nasa.gov/wms/epsg4326/best/wms.cgi"
#endif
#ifndef DREAD_GIBS_LAYER
#define DREAD_GIBS_LAYER "MODIS_Terra_CorrectedReflectance_TrueColor"
#endif
#ifndef DREAD_SPACE_USER_AGENT
#define DREAD_SPACE_USER_AGENT "DreadPager-Alpha/" DREAD_VERSION " (+https://github.com/Dread7us/DreadPager-Alpha)"
#endif

#ifndef DREAD_PASS_SAMPLES_PER_TICK
#define DREAD_PASS_SAMPLES_PER_TICK 8
#endif

#ifndef DREAD_WIFI_CONNECT_TIMEOUT_SECONDS
#define DREAD_WIFI_CONNECT_TIMEOUT_SECONDS 45
#endif

#ifndef DREAD_TLS_USE_PSRAM
#define DREAD_TLS_USE_PSRAM true
#endif

#ifndef DREAD_GIBS_LAG_DAYS
#define DREAD_GIBS_LAG_DAYS 2
#endif

#ifndef DREAD_TLS_HANDSHAKE_TIMEOUT_SECONDS
#define DREAD_TLS_HANDSHAKE_TIMEOUT_SECONDS 45
#endif
