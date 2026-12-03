# Backup and recovery

## USB wake and temporary keep-awake

With the Pager still visible as a USB serial device, wake its display and temporarily prevent automatic deep sleep:

```sh
python -m pip install pyserial
python tools/wake.py --port YOUR_PORT --hold-seconds 120
```

The hold is RAM-only and limited to 900 seconds. The normal screen and keyboard lighting timeouts still apply; another wake command turns the display back on. The hold expires automatically, is cleared after USB power is removed, and never changes saved sleep preferences. Explicit Power off and Restart still work. Running jobs shows the remaining hold; Stop all releases it. Release from a computer with `--hold-seconds 0`.

If deep sleep has disconnected USB, a command cannot reach the device. Briefly press BOOT to wake automatic deep sleep. A fully powered-off device may require its physical PWR button. This helper does not reset USB hubs or disturb other connected devices.

Keep recovery files private and off GitHub. A full flash dump can contain Wi-Fi credentials, device keys, personal settings and filesystem data. An SD backup can include location tracks and captured traffic.

Successful main-branch firmware builds retain a downloadable package in GitHub Actions for 30 days. `BUILD.json` records the source commit, SX1262 target, file sizes and SHA-256 hashes; `SHA256SUMS` lists the checksums. These packages contain clean source-built images and symbols, never device readbacks or saved user settings. Match the hardware and verify the package before installation; keep a separate recovery backup.

## Before flashing

1. Verify the exact board and radio variant. Identify the intended serial port; never select another connected ESP32 by guesswork.
2. Install esptool in a local Python environment. Read the chip identity and flash size. For the original 16 MiB target, a full flash backup can be read with:

```sh
python -m esptool --chip esp32s3 --port YOUR_PORT read-flash 0 0x1000000 private-backup.bin
```

3. Read it a second time and compare SHA-256 hashes and lengths. Retain the verified file in two safe locations. If verification fails, stop before flashing.
4. Back up the microSD separately using a card reader. Verify the copied contents or complete card image. Do not format the existing card as an installation step.

## Restore your own complete backup

Use only the backup from the same device and a matching flash layout. Confirm its stored SHA-256 first, then:

```sh
python -m esptool --chip esp32s3 --port YOUR_PORT write-flash 0 private-backup.bin
python -m esptool --chip esp32s3 --port YOUR_PORT verify-flash 0 private-backup.bin
```

If automatic download mode fails, hold the middle BOOT button, briefly press and release the left RST button, then release BOOT. Check the port again. After verification, briefly press RST to start normally.

Do not use erase-flash as a routine troubleshooting step. Keep the microSD untouched during flash recovery. Restoring a raw SD image overwrites the destination card and should only be done after confirming the correct disk and preserving any newer files.
