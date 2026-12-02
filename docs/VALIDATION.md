# Validation record

v0.5.0 alpha, original SX1262 Pager target. The update has been installed and flash segments independently verified. Gallery networking checks and final tuning are still in progress; they are not claimed as completed below.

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
- Saved system Wi-Fi profile did not connect. A configured network is required before on-device HTTPS image downloading can be verified.

The screenshots use a public test observer. Set your own GPS/manual observer for useful local pass predictions. Actual future-pass haptic delivery and satellite reception are not established by the numerical checks.
