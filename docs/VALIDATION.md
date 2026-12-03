# Validation record

v0.5.0 alpha, original SX1262 Pager target. The update has been installed and flash segments independently verified. The NOAA image gallery has been downloaded, decoded, displayed and cached on the device. Saved home-network authentication still needs owner confirmation.

Completed automated checks:

- SGP4 Vanguard reference positions at epoch and +360 minutes match Vallado vectors within 0.0001 km.
- ISS topocentric azimuth/elevation and range agree with an independent Skyfield check within 0.02 degrees and 1 km, using historical 2026-12-02 elements and a public Greenwich observer.
- UTC parser rejects invalid calendar dates, non-finite seconds and trailing data.
- Pass search validates rise/set threshold crossings, bounded work and a pass already underway.
- GNSS geometry and BLE lab tests are included in the native suite.

Limits: geometric pass prediction does not calculate optical visibility, guarantee reception or certify orbital accuracy. Indoor GNSS cold starts may have signals without a position fix; unavailable sky angles are not drawn as real positions. No complete Hak5/Marauder parity or all-peripheral hardware certification is claimed.

## Observed on the Pager

- Successful startup with the expected hardware probe mask.
- USB import of a real CelesTrak ISS CSV, with catalog/date validation and SD caching.
- Five upcoming passes computed for a public Greenwich test observer; all rise/set and peak elevations independently checked with Skyfield within 0.02 degrees.
- Live sky view, longitude/latitude track grid, pass list, gallery menu and Back navigation captured from the real framebuffer.
- The orbit parser stack overflow found during initial device testing was fixed by moving temporary parser objects to allocated storage; the successful retest reported stack margin remaining.
- The saved home profile reported a security-handshake timeout. A separate temporary WPA2 hotspot successfully validated the HTTPS gallery.

The screenshots use a public test observer. Set your own GPS/manual observer for useful local pass predictions. Actual future-pass haptic delivery and satellite reception are not established by the numerical checks.

## Connection and USB diagnostics

- An unread USB debug sink was reproduced as a source of long stalls. Debug output now drops when its queue is full; explicit command replies and file/framebuffer exports have bounded waits.
- The native backpressure check passes for a full host queue, complete framebuffer export, timeout and clock wrap.
- A live 25-second test with the USB reader closed measured a maximum main-loop cycle of 178 ms.
- A temporary WPA2 hotspot connection succeeded. The saved home profile still reported a four-way security handshake timeout after the owner checked its password. Multiple same-name APs were found, and an active background spectrum sweep can block a new test. The owner selected a separate IoT network; its saved profile subsequently connected successfully and the owner confirmed the issue was solved. The timeout alone does not establish a broken radio or a wrong password.
- An internal-memory TLS baseline reproduced X509 allocation failure. External RAM allocation is enabled. Releasing the idle Bluetooth controller during exclusive Wi-Fi jobs increased pre-TLS free internal memory from about 10 KB to 72 KB. All three global image sources then returned HTTP 200, decoded and cached successfully; the Bluetooth controller reported successful restoration after each job.
- The haptic driver accepted a Strong Buzz preview. Physical vibration still needs owner confirmation; driver acknowledgment alone does not prove motor movement.

- NOAA GOES-West and GOES-East produced visible Earth images on the Pager (339 × 339 source pixels). NASA GIBS returned a valid 512 × 256 JPEG; the requested previous-day composite was largely blank. Successful transport does not guarantee provider coverage.
- All four native checks passed locally; GitHub source/secret validation passed for commit d39636f. The hosted firmware build is recorded separately in Actions.
- A passive BLE survey completed after the Wi-Fi jobs and found nearby advertisers. All three global image caches reopened after a restart with the hotspot off. The 60-second screen timeout was restored and verified.

## USB wake refinement

- Five native checks pass, including the wake lease's expiry, timer rollover, release, renewal and USB-removal behavior.
- Clean hosted firmware build and packaging passed for source commit `06c1cefb2398c4b735599a507093368f973037d3`. Package hashes, app/factory consistency and the unchanged partition-table hash were verified before flashing the original target; all written segments verified and startup reported the expected hardware mask.
- On the Pager, screen and keyboard blanking worked while the hold was active; the USB command restored the display. A one-second hold expired, an out-of-range duration was rejected, and the PC helper received acknowledgment. The saved 60-second screen timeout remained unchanged.
- With the screen off and USB reader closed for 70 seconds, USB remained reachable beyond the normal 60-second deep-sleep delay. The PC wake helper then restored the screen successfully.
- Physical unplug behavior is covered by the native lease test; a PC command cannot reach the Pager once deep sleep has removed its USB interface.

- Final home-network checkpoint: the selected IoT profile obtained an IP address, the connection test reported success, and the owner confirmed resolution. Password visibility remains hidden by default with an explicit wheel-selected Show/Hide action.

## Discovery Alpha preview

Firmware source `893e3b9` passed the clean SX1262 build and all nine native tests. The new core covers typed matching, linked-identifier conflicts, bounded fields, full128-device capacity, CSV corruption/truncation detection, monotonic IDs, JSON encoding, and RSSI freshness. On the development Pager, four flash segments verified, startup retained its hardware mask, the SD catalog survived restart, and the selected owned AP produced three fresh finder samples. Pause/resume, Stop, CSV/JSON round trips, Overview/Wi-Fi/BLE entry routes, passive BLE reception, and idle cleanup passed. The observed list is volatile; only explicitly named assets persist.

Physical keyboard text entry, BLE finder reception against a controlled owned beacon, NFC tagging, import/recovery fault injection on actual media, companion links, and extended field/battery testing remain pending. These results do not establish Beta readiness or universal RF decoding. The public screenshot contains no saved owner identifiers.

A follow-up HTTPS regression check fetched NASA imagery successfully both after a clean start and after a passive BLE survey (HTTP200, first attempt, radio off afterward). A NOAA fetch timed out on all three attempts while the cached image remained usable. The same NOAA endpoint answered the PC. This does not establish the cause of the intermittent Pager/CDN failure, and it remains a field-validation issue. No PC hotspot was used.
