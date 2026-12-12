# T3CAN-P4-PROMAX Firmware

[中文说明](README.zh-CN.md)

T3CAN-P4-PROMAX is a three-channel CAN firmware for one specific board. The board uses a Waveshare ESP32-P4-Module-32MB (SKU 32604, the ordinary non-`-U` module) with an integrated ESP32-C6 for 2.4 GHz Wi-Fi. A single USB-C cable powers it, flashes it, and carries serial logs. The firmware runs three independent TWAI channels and serves an embedded Web panel over Wi-Fi. Bus roles come from the X179 harness group (A/B/C), not from a model-year label. It is not a generic P4-CAN build and does not run on other P4 boards.

Two bench full-flash images are published. Pick `prev3` or `postv3` by the P4 chip revision; the browser flasher does this automatically. The main dashboard firmware lives in this repository, but the current public release is diagnostic-only.

## Identify the X179 harness by Tesla SOP

X179 is a 20-cavity connector. Every variant in this document has **seven terminals fitted**: the six CAN cavities listed below plus cavity 20 (GND). Cavity 1 is empty and has **no +12 V definition**; every cavity not listed is empty. The adapter carries only the six CAN signals. J2 pin 7 is a GND reference on the board but is **left open** by default; do not use it as the car ground.

> [!WARNING]
> Do not choose a firmware profile from the model year, the model name (`Legacy`, `Juniper`, `Model Y L`), the shell colour, or from which pair of holes happens to have terminals. A and B use the same cavities with different bus roles; B7 and C use the same shell with different cavities. Hole presence alone cannot tell them apart.

Use the vehicle's **factory build date**, not its model year:

1. Read the build date and plant from the door-jamb label or the Tesla EPC entry for the VIN.
2. Open the [Tesla Model Y Electrical Reference](https://service.tesla.com/docs/ModelY/ElectricalReference/) and filter by plant and build date. The index gives the matching SOP (SOP1–SOP11). The SOP number is a document generation, not a model year.
3. Match the X179 shell/part number and cavity map in the table below.
4. Only then choose or build a firmware bus-role profile. Preset names are software labels, not vehicle compatibility statements; nothing in this table has been verified on a real car.

A/B/C are document groups, not Tesla trims or firmware presets. B4–B7 are the four sub-variants of group B (SOP4–9). BD/CH/VH/PARTY/BFT are Tesla bus labels, not firmware profile names.

All variants: 20-cavity X179, 7 terminals (six CAN + cavity 20 GND); J2 is the 7-pin `XY-HY2.0-7A21`, pins 1–6 only, pin 7 open. H/L order within each X179 pair: 9=H, 10=L; 13=H, 14=L; 4=H, 5=L; 2=H, 3=L. J2 pairs: 1=H, 2=L; 3=H, 4=L; 5=H, 6=L. J2 order is CAN1H, CAN1L, CAN2H, CAN2L, CAN3H, CAN3L, then GND on pin 7. The board is USB-C powered only.

<p align="center">
  <img src="docs/X179-A.svg" alt="X179-A: SOP1-3, 1042620-02-A, 9/10 BD, 13/14 CH, 2/3 BFT or PARTY" width="32%" />
  <img src="docs/X179-B7.svg" alt="X179-B7: SOP7-9, 1849225-03-B, 9/10 VH, 13/14 CH, 2/3 PARTY" width="32%" />
  <img src="docs/X179-C.svg" alt="X179-C: SOP10-11, same shell as B7, 9/10 VH, 4/5 BD, 2/3 PARTY" width="32%" />
</p>

Three main diagrams: A (SOP1–3), B7 (SOP7–9), C (SOP10–11).

### Six-diagram index and J2 wiring

| Group | Tesla SOP / source | X179 shell / part number | J2 1/2 (CAN1) | J2 3/4 (CAN2) | J2 5/6 (CAN3) | Diagram |
| --- | --- | --- | --- | --- | --- | --- |
| A | [SOP1–3 · prog-52](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-52/connector/x179/) | 1042620-02-A · Sumitomo 6098-5620 | X179 9/10 · **BD** | X179 13/14 · **CH** | X179 2/3 · **BFT or PARTY** | [X179-A.svg](docs/X179-A.svg) |
| B4 | [SOP4 · prog-196](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-196/connector/x179/) | Same shell as A | X179 9/10 · **VH** | X179 13/14 · **CH** | X179 2/3 · **PARTY** | [X179-B4.svg](docs/X179-B4.svg) |
| B5 | [SOP5 · prog-201](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-201/connector/x179/) | 1849225-03-A · KSE K30M31004 | X179 9/10 · **VH** | X179 13/14 · **CH** | X179 2/3 · **PARTY** | [X179-B5.svg](docs/X179-B5.svg) |
| B6 | [SOP6 · prog-202](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-202/connector/x179/) | 1849225-02-A · KSE K30M31003 | X179 9/10 · **VH** | X179 13/14 · **CH** | X179 2/3 · **PARTY** | [X179-B6.svg](docs/X179-B6.svg) |
| B7 | [SOP7–9 · prog-254](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-254/connector/x179/) | 1849225-03-B · KSE K30M31014 | X179 9/10 · **VH** | X179 13/14 · **CH** | X179 2/3 · **PARTY** | [X179-B7.svg](docs/X179-B7.svg) |
| C | [SOP10–11 · prog-289](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-289/connector/x179/) | Same shell as B7 | X179 9/10 · **VH** | X179 **4/5** · **BD** | X179 2/3 · **PARTY** | [X179-C.svg](docs/X179-C.svg) |

A and B share the same cavities but not the same roles: 9/10 is BD on A and VH on B; 2/3 is BFT or PARTY on A and PARTY on B. B7 and C share the same shell but not the same cavities: C moves CAN2 from 13/14 to 4/5. Check the row, then check the car. CAN1/2/3 are physical channels; the BD/CH/VH/PARTY/BFT label in each cell is the bus role. Where a row spans several SOPs, the link after the dot is the Tesla connector page used for this summary; open the exact SOP for the car from the index.

Before connecting: remove vehicle and USB power, then check every cavity with a meter. Read the mating face, not the back of the wires; colours in the diagrams separate channels only and are not actual wire colours. Do not re-pin a live connector. X179 cavity 20 is GND; cavity 1 is empty. J2 pin 7 stays open. This table is compiled from the Tesla connector pages and the harness drawings; it has not been verified on a car.

> **Old R16 boards are different.** R16 used an 8-pin `J_CAN` (six CAN signals, GND on pin 7, `LV_RAW` on pin 8). That connector is history; its pin numbers, harness and power wiring do not apply to the V3.2 FINAL `J2`, and the two must never be mixed.

## Hardware target

| Item | V3.2 FINAL |
| --- | --- |
| Module | Waveshare ESP32-P4-Module-32MB, SKU 32604 (ordinary, non-`-U`) |
| Radio | Integrated ESP32-C6, 2.4 GHz Wi-Fi over the module-internal Hosted/SDIO link |
| Memory | 32 MB flash, PSRAM enabled |
| CAN | 3 × TJA1051T/3, 5 V supply, 3.3 V I/O |
| Power | USB-C 5 V only; no vehicle 12 V input and no dual-source switch |
| PCB | 4 layers, 82 × 42 mm |
| Harness connector | J2, XY-HY2.0-7A21, 7-pin 2.0 mm right-angle with latch, square pad = pin 1 |

| Channel | P4 TX / RX | U0 pads | Transceiver | J2 pins |
| --- | --- | --- | --- | --- |
| CAN1 | GPIO20 / GPIO21 | 29 / 30 | U2 | 1H / 2L |
| CAN2 | GPIO22 / GPIO23 | 31 / 32 | U3 | 3H / 4L |
| CAN3 | GPIO26 / GPIO27 | 53 / 54 | U4 | 5H / 6L |

GPIO numbers are not U0 pad numbers (U0 pad 31 is GPIO22). CAN1/2/3 are physical channels, not bus names; the bus role is set by the X179 harness group (A/B/C) above. A firmware preset is a separate software choice, and its name does not certify the car. Pin mapping, power and first-article checks are in [T3CAN-P4-PROMAX-HARDWARE.md](T3CAN-P4-PROMAX-HARDWARE.md).

## Firmware and Web panel

- Three independent TWAI channels. Each listens or transmits depending on the enabled feature.
- Vehicle profile: the panel selects a software bus-role map; the preset names are not vehicle certifications. Match the car's SOP and harness row first.
- Embedded Web panel: join the board's Wi-Fi AP (`P4-CAN`), then open `192.168.4.1` or `100.100.1.1`. It shows live bus status, diagnostics, the CAN GPIO map, MCU temperature and uptime, and settings.
- Wi-Fi AP + STA repeater with DNS forwarding and NAPT. If the uplink uses `192.168.4.0/24`, the panel reports a subnet conflict instead of silently breaking the AP.
- TLSSC anti-reboot (`0x331`) with NVS frame caching and a 60 s / 10 Hz / 600-frame replay window. It yields as soon as the vehicle's `0x331` returns.
- Lighting (`lighting/`): horn-to-high-beam flash, AP high beam, strobe, dynamic brake light, rear fog pilot and reverse rear-fog assist. A horn tap gives two flashes; a hold strobes until release, then sends a release frame with a 600 ms stale-input timeout. Stalk and stalkless cars use `0x249` or `0x3E9` respectively, and the feature yields while `0x331` is active.
- Auto blinker / NAG suppression, R79 summon timing, SmartShift (beta), battery preheating (beta), continuous AP, service mode, FSD visualisation, S3XY BLE buttons, and PSRAM packet capture with CSV export.
- The V3.2 FINAL board adds a status LED on GPIO28 (heartbeat / CAN activity).

Dashboard screenshots (offline captures, default settings; the board is disconnected, so values are defaults or placeholders):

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
> 2. **Wiring and flash compatibility**: Use only the V3.2 FINAL `J2` pinout and the A/B/C row for the car's SOP. The old R16 8-pin `J_CAN` is not interchangeable. X179 cavity 1 is empty (no +12 V); cavity 20 is GND; J2 pin 7 stays open — do not bridge cavity 20 to J2 7. If the harness does not match the table, stop; misreading a cavity or re-pinning can put GND or the wrong bus onto a CAN transceiver. Do not pick a profile from the model year or the shell alone. Flash only the C6 build for this board; a C5, `-U`, 16 MB, or other-board image can prevent boot or misroute CAN. Disconnect vehicle and USB power before changing CAN wiring or GPIO assignments.
> 3. **No warranty / no affiliation**: Provided "AS IS" under **GPL-3.0-or-later** (see [LICENSE](LICENSE) and [THIRD_PARTY.md](THIRD_PARTY.md)). This project is not affiliated with or endorsed by Tesla, Inc. All risks related to vehicle safety, warranty, insurance, or regulatory compliance rest solely with the user.
