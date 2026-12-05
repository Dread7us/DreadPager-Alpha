<div align="center">

# DreadPager Alpha
### A pocket field console for the LilyGO T-LoRa Pager

**Graphite. Amber. Built to explore.**

[![Version](https://img.shields.io/badge/alpha-v0.6.0-FFB52E?style=flat-square)](docs/SATELLITES.md)
[![Hardware](https://img.shields.io/badge/LilyGO-T--LoRa_Pager-29313B?style=flat-square)](docs/HARDWARE.md)
[![Checks](https://github.com/Dread7us/DreadPager-Alpha/actions/workflows/validate.yml/badge.svg)](https://github.com/Dread7us/DreadPager-Alpha/actions)
[![Firmware](https://github.com/Dread7us/DreadPager-Alpha/actions/workflows/firmware.yml/badge.svg)](https://github.com/Dread7us/DreadPager-Alpha/actions/workflows/firmware.yml)
[![License](https://img.shields.io/badge/license-GPL--3.0--or--later-67D9A4?style=flat-square)](LICENSE)

<img src="docs/assets/dreadpager-hero.svg" alt="Original DreadPager illustration in graphite and amber" width="850">

*Original project illustration. See actual device framebuffer captures below.*

[On the device](#on-the-device) &middot; [Features](#features) &middot; [Build](#build-and-install) &middot; [Satellites](docs/SATELLITES.md) &middot; [Discovery](docs/DISCOVERY.md) &middot; [Customize](docs/CONFIGURATION.md) &middot; [Recovery](docs/RECOVERY.md)

</div>

DreadPager is custom ESP32-S3 firmware that brings surveys, radio diagnostics, GNSS visuals, satellite predictions, and SD tools into one wheel-driven interface. The keyboard, rotary control, power menu, and consistent Back navigation keep it practical on a small screen.

This is an independent project. It is not Hak5 firmware, a WiFi Pineapple clone with feature parity, or a complete ESP32 Marauder port. Selected Marauder modules and adaptations are credited in [third-party notices](THIRD_PARTY_NOTICES.md).

## On the device

Actual framebuffer captures from a LilyGO T-LoRa Pager. Sample observer coordinates in satellite validation are a public Greenwich reference, not a maintainer location.

<table>
<tr><td align="center"><img src="docs/assets/overview.png" width="480" alt="DreadPager system overview"><br><b>Overview</b><br>Hardware status and a consistent field-console layout.</td><td align="center"><img src="docs/assets/satellites.png" width="480" alt="Satellites menu"><br><b>Satellites</b><br>ISS passes, alerts, observer settings, and image gallery.</td></tr>
<tr><td align="center"><img src="docs/assets/iss-sky.png" width="480" alt="ISS predicted sky view"><br><b>ISS sky view</b><br>North-up predicted pass arc with azimuth and elevation.</td><td align="center"><img src="docs/assets/gallery-earth.png" width="480" alt="Satellite image gallery"><br><b>Earth imagery</b><br>NOAA and NASA downloads with offline microSD caching.</td></tr>
<tr><td align="center"><img src="docs/assets/units-clock.png" width="480" alt="Wheel-driven unit and clock preferences"><br><b>Your units. Your time.</b><br>Imperial, metric, local dates, time zones, and a persistent header clock.</td><td align="center"><img src="docs/assets/nasa-daily.png" width="480" alt="NASA daily composite with formatted observation date"><br><b>Dated satellite imagery</b><br>Observation dates stay visible, including the UTC day of daily composites.</td></tr>
<tr><td colspan="2" align="center"><img src="docs/assets/discovery.png" width="480" alt="Discovery menu on the Pager"><br><b>Discovery preview</b><br>Your named-device catalog, private exports, and passive signal finding.</td></tr>
</table>

## Features

| Area | What is implemented |
|---|---|
| Interface | Native display and keyboard; wheel selection and press actions; Back returns through menus to Overview; configurable wheel direction; bounded single-line text and a two-row status header |
| Wi-Fi | 2.4 GHz AP survey, channel/RSSI views, selected-BSSID passive analysis and PCAP recording |
| Bluetooth | BLE discovery, advertisement inspection, bounded advertising lab presets; disabled at boot |
| Discovery (Alpha preview) | Up to128 named devices with typed identifiers, tags/notes, CSV/JSON export, verified microSD persistence, and a bounded RSSI finder; [support and limits](docs/DISCOVERY.md) |
| Companion link | Paired direct Wi-Fi sharing with a compatible ROOMScope M1: two-way named devices, explicit conflict review, and source-labeled sensor readings; off at boot |
| GNSS | Labeled constellation sky plot, signal bars, fresh-fix handling, SD track logging |
| Satellites | SGP4 ISS position, sky arc and longitude/latitude track grid, up to eight upcoming geometric passes, configurable lead alerts |
| Earth images | GOES-East/West GeoColor and NASA MODIS daily composites; verified HTTPS, bounded automatic retries, and offline cache |
| LoRa | SX1262 receive diagnostics, RSSI sweep and waterfall, tunable signal-strength tone and volume |
| NFC | Native reader diagnostics and tag summaries; no universal credential cloning claim |
| Storage | Session/survey/track exports; read-only local Wi-Fi file sharing with a fresh access password |
| Preferences | Imperial/metric presets; independent distance, altitude, speed and temperature; local date/time formats, time zones and manual clock entry |
| Power | Hold middle BOOT for Restart / Power off / Screen off; keyboard follows display; battery idle sleep; USB standby stays reachable without a diagnostic lease |
| Battery | Stock 1500 mAh gauge capacity support and charging diagnostics |

The LoRa sweep is a stepped RSSI tool, not an SDR or calibrated laboratory spectrum analyzer. Its audio is a signal-strength tone, not demodulated radio audio. The SX1262 does not receive ISS voice, SSTV, video, or satellite weather images. The gallery uses internet imagery. Use radio testing only on equipment and networks you are authorized to test.

## Build and install

**Supported target:** original LilyGO T-LoRa Pager with SX1262, 16 MB flash and 8 MB QSPI PSRAM. Other Pager/radio revisions are not validated by this project. Choose radio frequencies legally for your region; the development unit is US 915 MHz.

Install Git, Python 3.11+ and PlatformIO Core, then:

```sh
python -m pip install platformio==6.1.19
python tools/prepare_vendor.py
pio run -e tlora_pager_sx1262
```

The setup script fetches the official LilyGoLib at an immutable commit and applies two checksum-guarded overlays. The build pins the tested platform and library versions. On Windows, use a short checkout path if toolchain paths become too long.

**Before any first flash, identify your exact hardware, make a complete flash backup, and verify its checksum.** Keep the SD card backed up separately. See [hardware](docs/HARDWARE.md) and [recovery](docs/RECOVERY.md). Once those checks pass, upload your build to the explicitly selected port:

```sh
pio run -e tlora_pager_sx1262 -t upload --upload-port YOUR_PORT
```

No owner-specific firmware dump, recovery image, saved Wi-Fi profile, or preconfigured network target is distributed here.

## Controls

| Control | Action |
|---|---|
| Thumbwheel | Move selection; adjust an active value |
| Wheel press | Open, select, or toggle |
| Keyboard Back | Return one level; eventually Overview |
| Hold middle bottom BOOT | Power menu |
| Leftmost bottom RST | Hardware reset |
| Rightmost bottom POWER | Wake from full battery-powered shutdown; hold about one second |

USB-powered automatic standby keeps the serial connection available while the screen and keyboard turn off. On battery, automatic idle sleep can wake for an enabled upcoming ISS alert. Explicit Power off still enters shutdown/sleep, disconnects USB, and does not arm satellite wake alarms; wake it using the hardware button.

## Configure it your way

Device settings persist locally. Wi-Fi credentials are entered on the Pager and remain in private device storage. Start with [the configuration guide](docs/CONFIGURATION.md) for theme, timing, source endpoints, cache limits, and user settings. Copy `config/AppLocal.example.h` to ignored `src/AppLocal.h` for build overrides.

## Validation

[Validation notes](docs/VALIDATION.md) distinguish automated calculations, device checks, and limitations. Alpha firmware is evolving; a successful build does not prove every peripheral or reception scenario.

```sh
cmake -S tests -B build/native
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --output-on-failure
python tools/audit_public.py
```

## Project layout

```text
src/          UI, device services, radio tools, power control
lib/          Selected Marauder modules and SGP4 orbit engine
patches/      Reviewed official-library overlays and checksums
tests/        Native BLE, GNSS geometry, and orbit checks
tools/        Reproducible vendor setup and publication audit
config/       Safe local configuration example
docs/         Hardware, satellites, recovery, configuration
```

## Credits and licensing

Original DreadPager work is GPL-3.0-or-later. Third-party code retains its own license. Thanks to [LilyGO / Lewis He](https://github.com/Xinyuan-LilyGO/LilyGoLib), [ESP32 Marauder / Just Call Me Koko](https://github.com/justcallmekoko/ESP32Marauder), [aholinch / SGP4](https://github.com/aholinch/sgp4), RadioLib, LVGL, NimBLE, and the upstream hardware/audio libraries.

Orbit data: [CelesTrak](https://celestrak.org/). Earth imagery: [NOAA STAR](https://www.star.nesdis.noaa.gov/GOES/) and [NASA GIBS](https://nasa-gibs.github.io/gibs-api-docs/). Provider timestamps, data age, cloud cover, and coverage limits matter. See [third-party notices](THIRD_PARTY_NOTICES.md) for provenance and license details.
