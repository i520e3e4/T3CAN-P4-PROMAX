# T3CAN-P4-PROMAX Firmware

[中文说明](README.zh-CN.md)

T3CAN-P4-PROMAX is a three-channel CAN firmware for one specific board. The board uses a Waveshare ESP32-P4-Module-32MB (SKU 32604, the ordinary non-`-U` module) with an integrated ESP32-C6 for 2.4 GHz Wi-Fi. A single USB-C cable powers it, flashes it, and carries serial logs. The firmware runs three independent TWAI channels and serves an embedded Web panel over Wi-Fi. It supports the standard three-bus vehicles and the refreshed Model Y (Model Y L profile). It is not a generic P4-CAN build and does not run on other P4 boards.

Two bench full-flash images are published. Pick `prev3` or `postv3` by the P4 chip revision; the browser flasher does this automatically. The main dashboard firmware lives in this repository, but the current public release is diagnostic-only.

## Identify the X179 harness

Power the board from USB-C only. The X179 harness carries six CAN signals and nothing else.

Look at which pair has terminals first: 13/14 or 4/5. If both pairs or neither pair has terminals, stop and check the harness. Read the holes on the harness mating face, not the back of the wires; colours in the diagrams separate channels only and are not actual wire colours. Match the holes, not the model year.

![Standard Model Y X179 harness to J2](docs/X179-Y.svg)

![Refreshed Model Y (Model Y L) X179 harness to J2](docs/X179-YL.svg)

Sources: [Tesla X179 · Model Y SOP10](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-289/connector/x179/index.html) · [J2 · XY-HY2.0-7A21](https://item.szlcsc.com/datasheet/XY-HY2.0-7A21/20540873.html). SOP10 applies to the refreshed example only.

| J2 pin | Standard / legacy Model Y | Refreshed Model Y (Model Y L profile) | Channel |
| --- | --- | --- | --- |
| 1 / 2 | 9 / 10 | 9 / 10 | CAN1 — BODY on Standard; VH on refreshed Y |
| 3 / 4 | 13 / 14 | 4 / 5 | CAN2 — CHASSIS on Standard; BD (BODY) on refreshed Y |
| 5 / 6 | 2 / 3 | 2 / 3 | CAN3 — PARTY |
| 7 | — | — | GND reference; leave open |

In each pair the first hole is H (P) and the second is L (N): 9=H, 10=L; 13=H, 14=L; 4=H, 5=L; 2=H, 3=L. On a refreshed Y, holes 13/14 are empty.

- Use the 13/14 vs 4/5 check to pick the column. If it is not clear, stop; do not re-pin a live connector or guess by year.
- Check every hole with a meter before connecting. Reading the wrong hole, or repinning, can put X179 +12 V or ground onto a CAN pin.
- This table comes from the harness diagrams and the firmware profiles. It has not been verified on a car.

The V3.2 FINAL board uses `J2 = XY-HY2.0-7A21`: 7 pins, 2.0 mm pitch, right-angle, with a latch. Pin 1 is the square pad. The order is CAN1H, CAN1L, CAN2H, CAN2L, CAN3H, CAN3L, then GND reference on pin 7. Only pins 1–6 are used. Leave pin 7 open. X179 pin 1 is +12 V on the legacy diagram and unoccupied on the refreshed diagram; do not connect it in either case. Do not connect X179 pin 20 (GND) either.

> **Old R16 boards are different.** R16 used an 8-pin `J_CAN` (six CAN signals, GND on pin 7, `LV_RAW` on pin 8). That connector is history. Its pin numbers, harness and power wiring do not apply to the V3.2 FINAL `J2`, and the two must never be mixed.

## Hardware target

| Item | V3.2 FINAL |
| --- | --- |
| Module | Waveshare ESP32-P4-Module-32MB, SKU 32604 (ordinary, non-`-U`) |
| Radio | Integrated ESP32-C6, 2.4 GHz Wi-Fi over the module-internal Hosted/SDIO link |
| Memory | 32 MB flash, PSRAM enabled |
| CAN | 3 × TJA1051T/3, 5 V supply, 3.3 V I/O |
| Power | USB-C 5 V only; no vehicle 12 V input and no dual-source switch |
| PCB | 4 layers, 82 × 42 mm |
| Harness connector | J2, XY-HY2.0-7A21, 7-pin 2.0 mm, square pad = pin 1 |

| Channel | P4 TX / RX | U0 pads | Transceiver | Standard profile | Model Y L profile |
| --- | --- | --- | --- | --- | --- |
| CAN1 | GPIO20 / GPIO21 | 29 / 30 | U2 | BODY | VH (VEHICLE) |
| CAN2 | GPIO22 / GPIO23 | 31 / 32 | U3 | CHASSIS | BODY |
| CAN3 | GPIO26 / GPIO27 | 53 / 54 | U4 | PARTY | PARTY |

GPIO numbers are not U0 pad numbers (U0 pad 31 is GPIO22). The bus role changes with the profile; do not treat BODY or CHASSIS as a fixed name for a physical channel. Pin mapping, power and first-article checks are in [T3CAN-P4-PROMAX-HARDWARE.md](T3CAN-P4-PROMAX-HARDWARE.md).

## Firmware and Web panel

- Three independent TWAI channels. Each listens or transmits depending on the enabled feature.
- Embedded Web panel: join the board's Wi-Fi AP (`P4-CAN`), then open `192.168.4.1` or `100.100.1.1`. It shows live bus status, diagnostics, the CAN GPIO map, MCU temperature and uptime, and settings.
- Wi-Fi AP + STA repeater with DNS forwarding and NAPT. If the uplink uses `192.168.4.0/24`, the panel reports a subnet conflict instead of silently breaking the AP.
- TLSSC anti-reboot (`0x331`) with NVS frame caching and a 60 s / 10 Hz / 600-frame replay window. It yields as soon as the vehicle's `0x331` returns. The route is enabled for the standard profile only; on Model Y L the controls stay disabled.
- Lighting (`lighting/`): horn-to-high-beam flash, AP high beam, strobe, dynamic brake light, rear fog pilot and reverse rear-fog assist. A horn tap gives two flashes; a hold strobes until release, then sends a release frame with a 600 ms stale-input timeout. Stalk and stalkless cars use `0x249` or `0x3E9` respectively, and the feature yields while `0x331` is active.
- Auto blinker / NAG suppression, R79 summon timing, SmartShift (beta), battery preheating (beta), continuous AP, service mode, FSD visualisation, S3XY BLE buttons, and PSRAM packet capture with CSV export.
- The V3.2 FINAL board adds a status LED on GPIO28 (heartbeat / CAN activity).

Dashboard screenshots (offline captures, standard-profile defaults; the board is disconnected, so values are defaults or placeholders):

<p align="center">
  <img src="docs/images/firmware-wireless.png" alt="English firmware dashboard offline: Wireless settings" width="340" />
  <img src="docs/images/firmware-diagnostics.png" alt="English firmware dashboard offline: Diagnostics categories" width="340" />
</p>

Some features are experimental. Check [CHANGELOG.md](CHANGELOG.md) and [VALIDATION.md](VALIDATION.md) before enabling them.

## Downloads and flashing

> **Only the T3CAN-P4-PROMAX target is supported:** Waveshare ESP32-P4-Module-32MB (SKU 32604), integrated ESP32-C6, 32 MB flash, PSRAM enabled, and `app5M_fat24M_32MB`. Do not flash a C5 build, a `-U` build, a 16 MB image, or an image meant for another P4 board.

The [bench-v0.1.0 prerelease](https://github.com/i520e3e4/T3CAN-P4-PROMAX/releases/tag/bench-v0.1.0) provides two USB full-flash images. Both use Arduino-ESP32 Core `3.3.12` and provide USB serial diagnostics, C6 Wi-Fi checks, and three listen-only CAN channels. They have been compiled but not tested on physical hardware. They do not include the Web panel or OTA; the screenshots above are a preview of the main firmware.

### Flash from the browser (no install)

Open <https://flash.686423.xyz> in desktop Chrome or Edge. The page reads the P4 chip revision and flash size over USB Web Serial, picks the matching `prev3` or `postv3` image from the latest GitHub release, verifies its SHA-256, and writes the full 32 MB image compressed over the wire. It refuses to continue if the chip is not an ESP32-P4, the flash is not 32 MB, Secure Boot or Secure Download is enabled, or the checksum does not match. The page lists new releases automatically, so no rebuild is needed when a firmware tag is published. Firefox, Safari, and mobile browsers do not support Web Serial.

Both the browser flasher and the manual esptool path write the same release assets. Because the images are full-flash merges starting at `0x0`, they also replace the NVS partition, which clears any stale `p4gpio/map` GPIO mapping left by an older firmware.

### Choose the ESP32-P4 revision before flashing

The browser flasher identifies the chip and selects the image automatically. When flashing manually, the flash tool does not choose between the two image files. With an esptool 5.x installation, run the read-only check below, replacing `COMx` with the actual port. Verify the chip type, revision, and 32 MB detected flash size before selecting an image.

```powershell
esptool --chip esp32p4 --port COMx flash-id
```

| Detected P4 revision | Arduino-ESP32 3.3.12 `ChipVariant` | Download from Releases |
| --- | --- | --- |
| Before `v3.00`, including `v1.x` and `v2.x` | `prev3` | `T3CANBench-C6-prev3-FULLFLASH.merged.bin` |
| `v3.00` or newer | `postv3` | `T3CANBench-C6-postv3-FULLFLASH.merged.bin` |

Choose by P4 silicon revision. Both downloads are USB full-flash images for bench testing; neither supports OTA. The release page includes SHA-256 checksums.

A mismatched image may still write successfully but fail to boot, reboot repeatedly, or show peripheral failures. The variants use different low-level chip configurations and default CPU clocks. If the wrong image was written, disconnect the vehicle harness, enter P4 ROM download mode, and recover via USB with a matching full image. Do not guess or force the flash if identification fails.

## Risks

> [!CAUTION]
> 1. **Private / closed-course testing only**: Modifying or injecting CAN frames alters vehicle lighting, Autopilot/Summon prompts, and drivetrain/shift behaviour. Never test unverified configurations or strobe/high-beam/rear-fog features on public roads; always follow local traffic regulations.
> 2. **Wiring and flash compatibility**: Use only the V3.2 FINAL `J2` pinout above. The old R16 8-pin `J_CAN` is not interchangeable. If the harness does not match the table, stop; misreading a hole or repinning can feed +12 V or ground into a CAN transceiver. Flash only the C6 build for this board; a C5, `-U`, 16 MB, or other-board image can prevent boot or misroute CAN. Disconnect vehicle and USB power before changing CAN wiring or GPIO assignments.
> 3. **No warranty / no affiliation**: Provided "AS IS" under **GPL-3.0-or-later** (see [LICENSE](LICENSE) and [THIRD_PARTY.md](THIRD_PARTY.md)). This project is not affiliated with or endorsed by Tesla, Inc. All risks related to vehicle safety, warranty, insurance, or regulatory compliance rest solely with the user.
