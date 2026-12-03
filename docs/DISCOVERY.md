# Discovery — development preview

Discovery adds a private, user-named device catalog to the existing Pager interface. This is an Alpha preview. Native tests and on-device Wi-Fi finding, catalog save/restart, export, menu routes, and passive BLE reception have passed. BLE finding, physical NFC tagging, keyboard text entry, companion links, and broader field use still need validation before Beta.

## Names that follow your devices

Open **Device tools → Discovery**, or the Discovery entry in Wi-Fi/Bluetooth tools. Run a passive survey, choose **Recently observed**, then enter a name, optional group/tag, and notes. Save a new entry or explicitly link the identifier to an existing entry. Names never replace the raw identifier used by the radio or connection logic.

The catalog holds up to 128 entries, each with four typed identifiers. Supported identity types are Wi-Fi AP BSSID, observed Wi-Fi client address, BLE address, iBeacon UUID/major/minor, NFC UID, and explicitly decoded LoRa/companion IDs. A matching broadcast name alone never joins entries. Address randomization, spoofing, and shared beacon IDs can prevent reliable identification; these names are labels, not proof of identity.

## Finding an item

Select a saved device and its Wi-Fi AP or BLE identifier, then choose **Find**. The Pager takes passive samples and shows smoothed signal strength, stronger/weaker trend, and observation age. Pause, resume, or stop with the wheel. A session ends after three minutes, with no continuing background scan. Optional reacquisition vibration follows the global alert setting.

RSSI does not provide accurate distance or direction. The Pager has no UWB precision-finding hardware. GPS observations describe where the Pager was when it received the signal, not where the transmitter is now. NFC needs a nearby tag; GPS receivers do not broadcast their location merely by receiving satellites.

## Your private catalog

Files live in `/DreadPagerAlpha/discovery/` on microSD:

| File | Purpose |
|---|---|
| `devices.csv` | Canonical catalog with schema and integrity footer |
| `devices.previous.csv` | Previous valid catalog |
| `devices.export.csv` / `.json` | User-requested portable exports |
| `import.csv` | Explicit replacement import; preview and confirm on device |

Saves write a temporary file, flush, reopen, parse, and compare the serialized result before promoting it. Damaged catalogs are retained rather than cleared. Imports validate all entries before replacement. The footer detects accidental corruption and truncation; it is not a cryptographic signature. Keep catalogs and exports out of public repositories because they can contain addresses, names, and observation coordinates.

CSV schema 1 has one row per identifier, with repeated metadata for linked identifiers:

```text
schema,asset_id,name,tag,notes,kind,identifier,hint,receiver,last_seen_utc,rssi,latitude,longitude,position_utc,hdop
```

Kind numbers are Wi-Fi AP `0`, client `1`, BLE address `2`, iBeacon `3`, NFC `4`, LoRa ID `5`, companion ID `6`. Hint numbers describe observed/unverified `0`, public address `1`, local address `2`, rotating address `3`, or protocol ID `4`. Times are UTC Unix seconds; zero means unknown. Position fields are optional. User labels accept printable ASCII with limits of 32/24/48 characters for name/tag/notes and reject spreadsheet formula prefixes. JSON exports use `dreadpager.assets.v1`.

## Companion radios

M1 and Flipper integration is planned, not connected in this preview. Weather stations, TPMS, and meters require a compatible frequency, modulation, decoder, and stable protocol identifier. Raw RF activity is not a unique device identity. Companion observations must retain which receiver measured them; their RSSI must never be presented as a measurement made by the Pager. No blanket protocol or hardware support is implied by the catalog types.
