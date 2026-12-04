# T3CAN-P4-PROMAX Firmware

[Chinese README](README.zh-CN.md)

> This repository is a dedicated hardware adaptation for the T3CAN-P4-PROMAX
> custom PCB. It is not a generic P4-CAN firmware package.

## T3CAN-P4-PROMAX hardware target

The target board uses the **Waveshare ESP32-P4-Module-32MB** (SKU 32604),
the ordinary non-`-U` module. It has an integrated ESP32-C6. The board's
three CAN transceivers are wired as follows:

```text
CAN1 / BODY     TX GPIO20  RX GPIO21
CAN2 / CHASSIS  TX GPIO22  RX GPIO23
CAN3 / PARTY    TX GPIO26  RX GPIO27
```

The C6 Hosted/SDIO wiring is internal to the module. See
[`T3CAN-P4-PROMAX-HARDWARE.md`](T3CAN-P4-PROMAX-HARDWARE.md) and
[`T3CAN-P4-PROMAX-VERIFICATION.md`](T3CAN-P4-PROMAX-VERIFICATION.md) for
the hardware evidence and first-article checks.

**Do not use this project with the `-U` module, an ESP32-C5 companion, a
16 MB flash board, MCP2515 hardware, or Flipper Zero hardware.**

## X179 wiring

Connect only the six CAN signal wires:

| PCB `J_CAN` | Bus | Tesla X179 vehicle-side pin | Signal |
|---:|---|---:|---|
| 1 | CAN1 / BODY | 9 | Body CAN_H |
| 2 | CAN1 / BODY | 10 | Body CAN_L |
| 3 | CAN2 / CHASSIS | 13 | Chassis CAN_H |
| 4 | CAN2 / CHASSIS | 14 | Chassis CAN_L |
| 5 | CAN3 / PARTY | 2 | Party CAN_H |
| 6 | CAN3 / PARTY | 3 | Party CAN_L |
| 7 | Optional GND reference | X179 pin 20 (GND) | Optional experimental path |
| 8 | Optional LV_RAW input | X179 pin 1 (+12V) | Do not use for normal operation |

![J_CAN to X179 wiring](docs/T3CAN-P4-PROMAX-X179-WIRING.svg)

J_CAN 7/8 are optional ground and low-voltage input paths, not CAN signals.
Do not use the vehicle 12V path for normal operation: it may damage the
vehicle HVAC/body power system and create unknown risks. This PCB is designed
to be powered through USB-C 5V. Only qualified personnel should consider a
closed-bench experiment after checking the complete PCB protection path; leave
J_CAN 7/8 disconnected by default. Read the X179 diagram from the vehicle-side
orientation shown and disconnect vehicle and PCB power before changing the harness.

The firmware is based on `P4can-universal-noreboot-plus` 3.35.3.10. See the acknowledgements below for upstream credits.

While adding new lighting, networking, and diagnostic capabilities, **TLSSC Anti-Reboot (`0x331` via `tlssc_norestart.h`) strictly retains the highest TX and task priority** on CAN-B (`P4_TLSSC_NR_PRIORITY_YIELD`). This repository builds the integrated ESP32-C6 target used by T3CAN-P4-PROMAX.

> **v3.35.3.10 Updates** (synced from upstream):
> - Polished the dashboard UI (English & zh-CN).
> - Fixed intermittent Wi-Fi connection failures on C6 boards: 802.11ax now defaults off, high-compatibility 11b/g/n HT20 AP, modem sleep disabled.
> - Fixed Wi-Fi not reconnecting after the relay (repeater) uplink dropped, without kicking connected hotspot clients.
> - Added experimental passenger seat adjustment / seat memory (still being refined; observe-only on Model YL).

## Dashboard preview

The screenshots show the Wireless and Diagnostics pages rendered from the Simplified Chinese firmware's embedded dashboard. These are offline captures: the device is disconnected, and values shown are interface defaults or placeholders, not hardware readings.

<p align="center">
  <img src="docs/images/firmware-wireless-zh-CN.png" alt="Chinese firmware dashboard offline: Wireless settings" width="340" />
  <img src="docs/images/firmware-diagnostics-zh-CN.png" alt="Chinese firmware dashboard offline: Diagnostics categories" width="340" />
</p>

---

## Key New Highlights

### 1. Horn-to-High-Beam Flash & Extended Lighting (`lighting/`)
Reads the physical steering-wheel horn switch directly on the BODY CAN bus (`0x3C2` MUX0 bit 2, `VCLEFT_hornSwitchPressed`) so Walk-Away Lock or Sentry Mode horn chirps do **not** trigger accidental flashes:
- **Tap Horn**: Triggers **2 quick high-beam flashes** (70 ms half-period).
- **Hold Horn**: Continuously strobes high beam until released, then issues an automatic release frame (with a 600 ms stale-input safety timeout).
- **Stalk & Non-Stalk Support**: Uses `0x249` on stalk vehicles (`TURN_SIGNAL_STALK`) and safely falls back to `0x3E9` on stalkless vehicles, yielding immediately whenever `0x331` Anti-Reboot is active.
- **Full Lighting Suite**: Also includes AP forced high beam, high-beam strobe, dynamic brake light, rear fog pilot mode, and reverse gear rear fog assist.

> Note: Unverified or BLE-only items (such as cabin ambient lighting or BLE seat/HVAC controls without verified CAN bus frames) are intentionally **not** fabricated on CAN to protect vehicle bus stability.

### 2. Wi-Fi Repeater Mode with Fixed DNS & NAPT (`p4_uplink.h`, `p4_network.h`)
Turn your P4-CAN module into an internet-sharing **AP + STA NAPT repeater** so phones or laptops connected to the `P4-CAN` Wi-Fi AP can access the internet through a nearby 2.4 GHz router or phone hotspot:
- Fixed ESP-IDF / Arduino DHCPS DNS forwarding by setting `ESP_NETIF_DNS_MAIN/BACKUP` via `esp_netif_set_dns_info()` and properly passing `dhcps_offer_t` (`OFFER_DNS`) to `esp_netif_dhcps_option()` (instead of raw IPv4 bytes), plus initial AP DNS (`223.5.5.5`) configured at AP boot.
- Enforces `WiFi.STA.setDefault()` + `WiFi.AP.enableNAPT(true)` when the uplink joins, and flags `subnet-conflict` cleanly if the upstream hotspot uses `192.168.4.0/24` (same subnet as P4's default AP `192.168.4.1`).
- The dashboard shows AP DNS, NAPT status, RSSI, gateway/DNS, and station count.

### 3. ESP32-C6 Wi-Fi 6 & access address (`192.168.4.1` / `100.100.1.1`)
- The integrated C6 provides 2.4 GHz Wi-Fi 6 through the module's internal Hosted/SDIO link.
- The dashboard can use `192.168.4.1` by default or the optional `100.100.1.1` access address.
- C5-only dual-band options and the C5 binary patch are not part of this board target.

### 4. Top-Right MCU Temp / Uptime & CAN GPIO diagnostics
- **Live MCU Temp & Uptime (`#topSysMeta`)**: Samples ESP32-P4's internal thermal sensor (`temperatureRead()`, cached every 2 s) and streams `chipTempC` + `uptimeS` across snapshot endpoints to the global top-right status header.
- **CAN GPIO diagnostics**: The dashboard exposes the configured mapping, while this board's production defaults remain fixed at GPIO20/21, GPIO22/23 and GPIO26/27.

## Core Inherited Features
- **TLSSC Anti-Reboot (`0x331`)**: Single-shot NVS frame caching, 60 s / 10 Hz / 600-frame replay window on power-up, bus recovery, and >15 s head-unit silence (`wakeRearms`), yielding immediately once vehicle `0x331` resumes.
- **Auto Blinker / NAG Suppression (Mode H & TSL9)**, **R79 Summon Timing Fix**, **SmartShift (Beta)**, **Battery Preheating (Beta)**, **Continuous AP**, **Service Mode**, **FSD Visualisation**, **S3XY BLE Button Integration**, and **PSRAM Packet Capture** (CSV export).

---

## Downloads and flashing

> **Only the T3CAN-P4-PROMAX board target is supported:** Waveshare ESP32-P4-Module-32MB (SKU 32604), integrated ESP32-C6, 32 MB Flash, PSRAM enabled, and `app5M_fat24M_32MB`. Do not flash a C5 build, a `-U` build, a 16 MB image, or an image meant for another P4 board.

The [bench-v0.1.0 prerelease](https://github.com/i520e3e4/T3CAN-P4-PROMAX/releases/tag/bench-v0.1.0) provides two USB full-flash images. Both use Arduino-ESP32 Core `3.3.12` and provide USB serial diagnostics, C6 Wi-Fi checks, and three listen-only CAN channels. They have been compiled but not tested on physical hardware. There is currently no downloadable dashboard or OTA image; the dashboard screenshots above are a preview.

### Flash from the browser (no install)

Open <https://flash.686423.xyz> in desktop Chrome or Edge. The page reads the P4 chip revision and flash size over USB Web Serial, picks the matching `prev3` or `postv3` image from the latest GitHub release, verifies its SHA-256, and writes the full 32 MB image compressed over the wire. It refuses to continue if the chip is not an ESP32-P4, the flash is not 32 MB, Secure Boot or Secure Download is enabled, or the checksum does not match. The page lists new releases automatically, so no rebuild is needed when a firmware tag is published. Firefox, Safari, and mobile browsers do not support Web Serial.

Both the browser flasher and the manual esptool path write the same release assets. Because the images are full-flash merges starting at `0x0`, they also replace the NVS partition, which clears any stale `p4gpio/map` GPIO mapping left by an older firmware.

### Choose the ESP32-P4 revision before flashing

The browser flasher identifies the chip and selects the image automatically. When
flashing manually, the flash tool does not choose between the two image files.
With an esptool 5.x installation, run the read-only check below,
replacing `COMx` with the actual port. Verify the chip type, revision, and 32 MB
detected flash size before selecting an image.

```powershell
esptool --chip esp32p4 --port COMx flash-id
```

| Detected P4 revision | Arduino-ESP32 3.3.12 `ChipVariant` | Download from Releases |
| --- | --- | --- |
| Before `v3.00`, including `v1.x` and `v2.x` | `prev3` | `T3CANBench-C6-prev3-FULLFLASH.merged.bin` |
| `v3.00` or newer | `postv3` | `T3CANBench-C6-postv3-FULLFLASH.merged.bin` |

Choose by P4 silicon revision. Both downloads are USB full-flash images for bench testing; neither supports OTA. The release page includes SHA-256 checksums.

A mismatched image may still write successfully but fail to boot, reboot
repeatedly, or show peripheral failures. The variants use different low-level
chip configurations and default CPU clocks. If the wrong image was written,
disconnect the vehicle harness, enter P4 ROM download mode, and recover via USB
with a matching full image. Do not guess or force the flash if identification fails.

---

## Acknowledgements

This project is a hardware adaptation of
[`VictorHall6055/P4can-universal-noreboot-plus`](https://github.com/VictorHall6055/P4can-universal-noreboot-plus),
adapted for the T3CAN-P4-PROMAX PCB. Thanks to its authors and contributors.

Additional upstream acknowledgements:
- **[CARyanChan/P4can-universal-noreboot](https://github.com/CARyanChan/P4can-universal-noreboot)** - Anti-Reboot and supporting architecture.
- **[i520e3e4/p4can-unlock-more](https://github.com/i520e3e4/p4can-unlock-more)** - CAN/TSL research and feature references.
- **[06066060606060/P4can-universal-unlock](https://github.com/06066060606060/P4can-universal-unlock)**, **[baicyber/P4can-No-Reboot](https://github.com/baicyber/P4can-No-Reboot)**, and **[kl79613/P4Can-automatic-shifting](https://github.com/kl79613/P4Can-automatic-shifting)** - upstream components and references.

---

## Risk Warning and Disclaimer

> [!CAUTION]
> 1. **Private / Closed-Course Testing Only**: Modifying or injecting CAN bus frames alters vehicle lighting, Autopilot/Summon prompts, and drivetrain/shift behaviors. **Never** test unverified configurations or strobe/high-beam/rear-fog features on public roads; always comply with local traffic regulations.
> 2. **Hardware & Flash Compatibility**: Flash only the C6 build produced for the T3CAN-P4-PROMAX target: ordinary Waveshare ESP32-P4-Module-32MB (SKU 32604), 32 MB Flash, PSRAM enabled, and the `20/21`, `22/23`, `26/27` CAN mapping. A C5, `-U`, 16 MB, or other-board image can prevent boot or misroute CAN. **Always disconnect vehicle power before changing CAN wiring or GPIO assignments.**
> 3. **No Warranty / No Affiliation**: Provided "AS IS" under **GPL-3.0-or-later** (see [LICENSE](LICENSE) and [THIRD_PARTY.md](THIRD_PARTY.md)). This project is **not** affiliated with or endorsed by Tesla, Inc. All risks related to vehicle safety, warranty, insurance, or regulatory compliance rest solely with the user.
