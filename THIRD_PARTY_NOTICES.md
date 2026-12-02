# Third-party notices

DreadPager original application code is GPL-3.0-or-later, copyright 2026 Dread7us and contributors. Redistribution of firmware must include the corresponding source and required notices. No proprietary Hak5 code, trademarks as project branding, or firmware images are included.

| Component | Source / pin | License / notes |
|---|---|---|
| LilyGoLib | Xinyuan-LilyGO/LilyGoLib `99938360c944eb69a2c75937187b5d80b7d27f9b` | MIT; official hardware library fetched by setup; two documented overlays retain upstream notice |
| ESP32 Marauder selected modules | justcallmekoko/ESP32Marauder `d9197cf063cede379104ca8673c2d952d66575a3` | MIT; `lib/MarauderCore/LICENSE`, provenance and import hashes retained |
| SGP4 | aholinch/sgp4 `552cb1489a52c3023ae70cb6c7e239e84c5950fe` | Unlicense; SGP4.c renamed SGP4.cpp, private modulo helper renamed to avoid overriding the C math intrinsic; wrapper is new GPL application code |
| ESP8266Audio 2.4.1 | earlephilhower/ESP8266Audio | Includes GPL-3.0-or-later code, notably AudioOutputI2S; reason the combined project uses GPL rather than an incompatible permissive-only label |
| RadioLib 7.7.1 | jgromes/RadioLib | MIT |
| LVGL 9.6.0 | lvgl/lvgl | MIT, includes Tiny JPEG decoder used for gallery |
| NimBLE-Arduino 2.5.1 | h2zero/NimBLE-Arduino | Apache-2.0 |
| IRremoteESP8266 | tonhuisman fork `e7d6b36a1d4a4caac32c0d32da971c68dcf864e3` | LGPL-2.1; compatible C++20 fork required by the official library dependency graph |
| Arduino ESP32 / ESP-IDF | pioarduino 55.03.311, Arduino 3.3.11 / IDF 5.5.5 | Upstream LGPL / Apache and bundled component licenses apply |

Other pinned sensor/Adafruit dependencies retain their upstream licenses in the installed dependency trees. Consult each package's notices when distributing a compiled firmware, including bundled codec licenses. Original `boards/` and `variants/` definitions are derived from the official LilyGO library and retain its MIT license (also supplied as `patches/LICENSE-LilyGoLib`).

The Marauder integration is selected code and adapted packet analysis / advertisement payload logic, not the entire upstream menu or attack suite. See `lib/MarauderCore/PROVENANCE.txt` for exact scope.

Satellite data and imagery: CelesTrak GP CSV; NOAA STAR GOES GeoColor; NASA GIBS MODIS Terra true color. Respect provider policies. Images are credited to NOAA/NASA; no claim of ownership or endorsement. Public CA certificates in `SpaceRoots.h` are trust anchors, not private authentication keys.
