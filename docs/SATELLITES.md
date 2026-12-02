# Satellites

Open **Tools → Satellites / ISS**, or **GPS → Satellites / ISS**. Use the wheel and press; Back returns through the menu.

1. Set a fresh GPS observer or enter latitude, longitude and optional altitude in metres. All times are UTC.
2. Configure a 2.4 GHz Wi-Fi profile under Satellites → Wi-Fi setup. Password entry is masked. Connection occurs only for an update or explicit connection test. The Test row shows Testing, CONNECTED or FAILED; the result line explains failure and confirms that Wi-Fi is turned off after a successful check. The saved network name is visible; the password is not.
3. Choose Update ISS orbit. The app validates the CelesTrak CSV and ISS catalog ID 25544 before replacing its cache.
4. Open Live ISS or Upcoming passes. Sky view is north up; wheel/press switches to a longitude/latitude track grid. A position below the horizon is labeled numerically and not drawn as an overhead satellite.
5. Optionally enable 1, 5, or 10 minute lead alerts and select the minimum elevation. Alerts follow the global haptics setting. These are geometric predictions; sunlight and optical visibility are not calculated.
6. Open Image gallery, select a source, and press to download if uncached. Cached images open without Wi-Fi. Press toggles a larger view; wheel selects another source.

## Data and battery

Predictions use Vallado-compatible SGP4. They require a valid UTC clock, observer, and recent orbit elements. Orbit cache expires after seven days; alerts stop using elements older than two days. Default orbit refresh is six hours with a hard two-hour minimum. Image refresh is thirty minutes. Updates are manual, bounded, cancellable, and disconnect Wi-Fi afterward. HTTP failures apply a fifteen-minute provider cooldown.

Only the open Live view computes a 1 Hz display position. It respects the configured screen timeout; viewing the ISS does not keep the backlight on indefinitely. Pass search and map trails run in small cooperative steps. Closing Satellites stops prediction work unless alerts are armed. No continuous satellite polling or background image downloads run. Automatic idle sleep can use a timer for the next alert; manual Power off stays off.

The cache is `/DreadPagerAlpha/space-v1/` on microSD. Writes retain one previous generation. Existing card contents are not formatted or removed. Clear observer deletes saved coordinates, prediction cache, and near-observer image cache. Select Use GPS again to resume automatic location.

## What the images mean

- **GOES-West / GOES-East GeoColor:** NOAA full-disk Earth views, with daytime color and nighttime infrared rendering. Provider observation headers and download time are shown when available.
- **NASA daily world / near observer:** previous-day MODIS true-color composite through GIBS. These are daily composites; clouds, incomplete coverage, and processing delay are normal.

The image gallery is not an arbitrary live overhead camera. It requires an internet connection for new data. This firmware does not receive RF imagery, ISS audio, or video through its 915 MHz LoRa radio.

HTTPS validates public CA roots. Custom hosts need a trusted chain supported by `src/SpaceRoots.h`; TLS verification is never disabled. Keep roots and endpoints maintained.

## Offline orbit import

If you already obtained a recent CelesTrak ISS CSV on a computer, install pyserial and import that file without making another network request:

```sh
python -m pip install pyserial
python tools/import_orbit.py --port YOUR_PORT --file your-iss-data.csv
```

The Pager checks the ISS ID, epoch, size and cache write before accepting it. This command cannot write arbitrary files. Keep the device UTC clock correct; use GPS clock synchronization from the Tools clock menu when available.
