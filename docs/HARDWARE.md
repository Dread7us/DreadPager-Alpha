# Hardware

Validated development target: original LilyGO T-LoRa Pager, ESP32-S3, 16 MiB flash, 8 MiB QSPI PSRAM, SX1262 radio in the US 915 MHz configuration. See the [official hardware guide](https://github.com/Xinyuan-LilyGO/LilyGoLib/blob/99938360c944eb69a2c75937187b5d80b7d27f9b/docs/hardware/lilygo-t-lora-pager.md).

A USB descriptor proves the MCU interface, not the exact PCB revision or installed radio. Confirm your board/module from markings or reliable purchase records before flashing. LR1121, T-Vibe and other device variants are not covered by the validated build target. No unit-specific MAC address or fixed COM port is embedded in public instructions.

Bottom row, viewed from the front: **RST — BOOT — POWER — SD socket — USB-C**. RST resets; BOOT is used for the power menu and manual download mode; POWER wakes a fully shut-down device when held for about one second. USB power prevents complete electrical shutdown.

The stock battery is 1500 mAh. Do not change battery capacity settings for a different pack without checking the pack and charger specifications. Gauge percentage is an estimate that depends on learning and charge history; setting design capacity alone does not promise laboratory accuracy.
