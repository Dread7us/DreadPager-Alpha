# Discovery — development preview

Discovery adds a private, user-named device catalog to the existing Pager interface. This is an Alpha preview. Native tests and on-device Wi-Fi finding, catalog save/restart, export, menu routes, and passive BLE reception have passed. BLE finding, physical NFC tagging, keyboard text entry and broader field use still need validation before Beta.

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

## Direct companion sharing

DreadPager v0.6.0 supports a paired, direct Wi-Fi link to a compatible ROOMScope M1. First-time trusted USB provisioning installs a unique private network key and a separate link key on both devices. No PC or router is needed during sharing.

1. On the Pager, open **Discovery → M1 link / sensor readings → Connect / disconnect** and start the private link.
2. On the paired M1, open **DreadPager Link → Sync names + readings**.
3. Review the sent/received totals. For conflicting edits, choose which name to keep on the M1; neither side silently overwrites a changed name.
4. Use **Share weather live** on the M1 to forward supported decoded readings. Back stops sharing and turns its radio off.

Named records retain typed identifiers, tags and notes. The Pager stores up to 128 entries; the companion exchange supports 32 shared entries on the tested M1. Shared names support 32 characters; longer names remain intact even when a companion's older native label field is shorter. Removing a local copy does not delete the other device's copy.

The link is disabled at boot, supports one paired station, and ends after 15 minutes or five minutes without activity. It temporarily uses the Pager's Wi-Fi radio, so stop other Wi-Fi activities before starting it. Saved router credentials remain separate. Treat pairing details and device catalogs as private.

### Sensor readings and limits

Open **Received sensor readings** in Discovery to inspect companion readings. Values retain their receiver, stable protocol identifier, sample age, and sequence. An M1 RSSI reading describes reception at the M1; it is not a Pager measurement or a direction/distance estimate. The displayed values follow the Pager's unit preferences.

Readings are held in memory until restart; enabled session logging can retain received events on microSD. Named-device catalogs persist independently. A label beginning **TEST DATA** is a transport test, not an RF reception.

On-device validation passed two-way transfer of existing saved entries, a repeated sync without duplicate entries, and an explicitly labeled synthetic sensor payload over the direct radio link. Back stopped the live worker and disconnected its radio. Real weather-station reception still requires a compatible transmitter and decoder; this test does not establish TPMS, meter, or universal sensor support.

### Other companion radios

Flipper integration remains planned. Weather stations, TPMS, and meters require a compatible frequency, modulation, decoder, and stable protocol identifier. Raw RF activity is not a unique device identity. No blanket protocol or hardware support is implied by the catalog types.
