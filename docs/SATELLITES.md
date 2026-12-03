# Satellites

Open **Tools Ã¢â€ â€™ Satellites / ISS**, or **GPS Ã¢â€ â€™ Satellites / ISS**. Use the wheel and press; Back returns through the menu.

1. Set a fresh GPS observer or enter latitude, longitude and optional altitude in your selected altitude unit. Settings â†’ Units / date & time controls local time, date format, and measurement units across the app; the internal hardware clock remains UTC.
2. Configure a 2.4 GHz Wi-Fi profile under Satellites Ã¢â€ â€™ Wi-Fi setup. Password entry is masked, with an optional Show/Hide action on the wheel so you can verify typing directly on the device. Connection occurs only for an update or explicit connection test. The Test row shows Testing, CONNECTED or FAILED; the result line explains failure and confirms that Wi-Fi is turned off after a successful check. The saved network name is visible; the password is not.
3. Choose Update ISS orbit. The app validates the CelesTrak CSV and ISS catalog ID 25544 before replacing its cache.
4. Open Live ISS or Upcoming passes. Sky view is north up; wheel/press switches to a longitude/latitude track grid. A position below the horizon is labeled numerically and not drawn as an overhead satellite.
5. Optionally enable 1, 5, or 10 minute lead alerts and select the minimum elevation. Alerts follow the global haptics setting. These are geometric predictions; sunlight and optical visibility are not calculated.
6. Open Image gallery, select a source, and press to download if uncached. Cached images open without Wi-Fi. Press toggles a larger view; wheel selects another source. Back in the gallery, Refresh selected image explicitly requests a new download, bypassing normal cache age. A one-minute error cooldown prevents repeated requests to a failing source. Existing cached images remain available if the update fails.

## Data and battery

Predictions use Vallado-compatible SGP4. They require a valid UTC clock, observer, and recent orbit elements. Orbit cache expires after seven days; alerts stop using elements older than two days. Default orbit refresh is six hours with a hard two-hour minimum. Image refresh is thirty minutes. Updates are manual, bounded, cancellable, and disconnect Wi-Fi afterward. CelesTrak failures apply a fifteen-minute cooldown; image failures apply a one-minute cooldown for that source. Connection tests remain available during provider cooldowns.

Only the open Live view computes a 1 Hz display position. It respects the configured screen timeout; viewing the ISS does not keep the backlight on indefinitely. Pass search and map trails run in small cooperative steps. Closing Satellites stops prediction work unless alerts are armed. No continuous satellite polling or background image downloads run. Automatic idle sleep can use a timer for the next alert; manual Power off stays off.

The cache is `/DreadPagerAlpha/space-v1/` on microSD. Writes retain one previous generation. Existing card contents are not formatted or removed. Clear observer deletes saved coordinates, prediction cache, and near-observer image cache. Select Use GPS again to resume automatic location.

## What the images mean

- **GOES-West / GOES-East GeoColor:** NOAA full-disk Earth views, with daytime color and nighttime infrared rendering. Provider observation headers and download time are shown when available.
- **NASA daily world / near observer:** MODIS true-color composite through GIBS, using a configurable two-UTC-day lag by default. The requested composite date is displayed. The newer day can exist in provider metadata while imagery is still largely empty; clouds, incomplete coverage, and processing delay are normal. Requesting the near-observer image sends the region bounding box to NASA over HTTPS. GPS tracks are not uploaded.

The image gallery is not an arbitrary live overhead camera. It requires an internet connection for new data. This firmware does not receive RF imagery, ISS audio, or video through its 915 MHz LoRa radio.

HTTPS validates public CA roots. Custom hosts need a trusted chain supported by `src/SpaceRoots.h`; TLS verification is never disabled. Keep roots and endpoints maintained.

## Connection troubleshooting

The Test row reports success or a specific failure. A security-handshake timeout means password verification did not finish. Check the password privately with the entry screen's Show/Hide action, then save and test again. Network names alone do not identify their radio band; choose an access point seen by the device's 2.4 GHz survey. A joined-network/IP timeout is a different problem from rejected credentials.

A handshake timeout alone does not prove a mistyped password; access-point compatibility and multiple radios with the same name also need checking. Trusted USB diagnostics can report credential lengths and the attempted AP address with `:space-wifi-info`, without printing the password. After a passive scan, `:space-wifi-ap INDEX` temporarily selects one AP only when its SSID matches the saved profile. `:space-wifi-auto` restores automatic selection. This override is RAM-only and never changes the saved password or survey target.

Secure downloads prefer PSRAM for TLS working memory, preserving scarce internal memory for the Wi-Fi driver. The radio stays awake only during the bounded connection/download job and is switched off when it finishes. Idle Bluetooth is temporarily deinitialized without deleting its scan/advertising objects, then restored after the exclusive Wi-Fi job. Active Bluetooth tools block these updates. Download errors remain separate from Wi-Fi connection-test results.

## Haptic alerts

Pass alerts offer Soft, Medium and Strong levels, plus Single, Double, Triple and Buzz patterns. Turn the wheel to select an option and press it to change that option. Preview works even when pass warnings are Off or scheduled haptics are muted; it does not arm alerts or change the mute setting. Normal notifications respect the global haptics setting. Patterns use finite hardware effects and stop automatically.

Selecting Use GPS invalidates the previous observer until a fresh position fix is available. A remembered manual position is never presented as a new GPS fix.

## Offline orbit import

If you already obtained a recent CelesTrak ISS CSV on a computer, install pyserial and import that file without making another network request:

```sh
python -m pip install pyserial
python tools/import_orbit.py --port YOUR_PORT --file your-iss-data.csv
```

The Pager checks the ISS ID, epoch, size and cache write before accepting it. This command cannot write arbitrary files. Keep the internal UTC clock correct using Settings â†’ Units / date & time â†’ Set date / time (entered in your selected local zone), or Sync clock from GPS when fresh satellite time is available.


## Weak-link recovery

A requested image/orbit update makes at most **three attempts**, with approximately **3- and 9-second pauses** plus small jitter between attempts. Wi-Fi is fully stopped and its shutdown acknowledged before each pause; idle Bluetooth is restored when the complete job ends. The display shows the attempt count and retry countdown, with the previous cached picture still available. Retries are on demand, not a background polling service.

The job has a shared 180-second scheduling budget, a 60-second maximum body window, and a 20-second no-progress limit. TCP, TLS and header operations also have bounded SDK timeouts, reduced near the end of the job budget; an in-progress DNS/secure-connect operation can finish its own bounded call before cancellation is processed. Body reads check absolute deadlines even if a slow trickle keeps the socket active. Zero-byte reads now raise a stream error when cancelled, stalled or expired instead of bypassing the deadline. Cancel stops future attempts and interrupts retry pauses immediately; partial bodies are discarded and never replace the cache.

Timeouts, connection loss, incomplete bodies, HTTP408 and selected HTTP5xx responses can retry. Explicit authentication rejection, certificate/other non-transient TLS errors, permanent HTTP errors, oversized content and allocation failures stop the job. HTTP429 and503 honor a valid numeric Retry-After minimum; missing/unsupported rate-limit hints use a conservative fifteen-minute cooldown instead of an immediate retry. A failed image job then has at least a one-minute cooldown; the independent connection test remains a single attempt.

USB diagnostics expose `SPACE_ATTEMPT` (attempt number, transferred/expected bytes, result and phase timings), `SPACE_RETRY`, and `SPACE_RETRY_RESULT`. They omit passwords and image-region coordinates. Retries improve intermittent delivery but cannot guarantee service when the radio link is unusable.
