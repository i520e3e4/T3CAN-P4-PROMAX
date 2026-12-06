#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>

// SRU (Summon Range Unlimited) pure logic.
//
// Written locally from the reverse-engineered specification of the baicyber
// P4can-No-Reboot cap1 firmware (see
// workspace/albert-kl22-summon-re/REPORT-cap1.md); no upstream source was
// copied. The car broadcasts three position frames on Chassis / CAN B:
//   0x309  the car's own position   (rewrite source)
//   0x3DB  the phone's position     (rewrite target)
//   0x3DC  the Summon goal point    (observe only, never rewritten or sent)
// Each payload packs latitude/longitude as a little-endian bit stream:
// latitude occupies bits 0-27 (28-bit signed), longitude bits 28-56
// (29-bit signed), both in microdegrees. Bits 57-63 of the phone frame
// carry counter/checksum material and must survive the rewrite untouched.
static constexpr uint32_t SRU_CAR_POSITION_ID_PURE = 0x309u;
static constexpr uint32_t SRU_PHONE_POSITION_ID_PURE = 0x3DBu;
static constexpr uint32_t SRU_GOAL_POSITION_ID_PURE = 0x3DCu;

// Heartbeat resend period: the reference firmware re-sends the rewritten
// phone position on a 99 ms gate in addition to the per-frame reactive
// resend, which lands at the ~10 Hz cadence its release notes describe.
static constexpr uint32_t SRU_HB_PERIOD_MS_PURE = 99u;

// Car-position freshness gate. The reverse-engineered firmware validates a
// frame age for 0x309 but the exact threshold was not recovered, so this
// borrows the LAB 0x3F8 stock freshness window (LAB3F8_FRESH_MS_PURE,
// 3000 ms) rather than inventing a new number.
static constexpr uint32_t SRU_CAR_FRESH_MS_PURE = 3000u;

static inline bool sruPositionFrameValidPure(uint32_t id, uint8_t dlc,
                                             bool extended, bool remote) {
  return (id == SRU_CAR_POSITION_ID_PURE ||
          id == SRU_PHONE_POSITION_ID_PURE ||
          id == SRU_GOAL_POSITION_ID_PURE) &&
         dlc == 8u && !extended && !remote;
}

static inline uint64_t sruPackBitsPure(const uint8_t *data) {
  uint64_t v = 0;
  for (int i = 0; i < 8; i++) v |= (uint64_t)data[i] << (8 * i);
  return v;
}

// Latitude: bits 0-27, 28-bit signed microdegrees.
static inline int32_t sruDecodeLatitudeMicroPure(const uint8_t *data) {
  if (!data) return 0;
  const uint32_t raw = (uint32_t)(sruPackBitsPure(data) & 0x0FFFFFFFull);
  return (int32_t)(raw << 4) >> 4;  // sign-extend 28 -> 32 bits
}

// Longitude: bits 28-56, 29-bit signed microdegrees.
static inline int32_t sruDecodeLongitudeMicroPure(const uint8_t *data) {
  if (!data) return 0;
  const uint32_t raw =
      (uint32_t)((sruPackBitsPure(data) >> 28) & 0x1FFFFFFFull);
  return (int32_t)(raw << 3) >> 3;  // sign-extend 29 -> 32 bits
}

static inline void sruDecodePositionPure(const uint8_t *data,
                                         int32_t &latMicro,
                                         int32_t &lonMicro) {
  latMicro = sruDecodeLatitudeMicroPure(data);
  lonMicro = sruDecodeLongitudeMicroPure(data);
}

// Replace only the latitude/longitude fields (bits 0-56) of an 8-byte
// payload; bits 57-63 are preserved.
static inline void sruEncodePositionPure(uint8_t *data, int32_t latMicro,
                                         int32_t lonMicro) {
  if (!data) return;
  const uint64_t latField = (uint64_t)((uint32_t)latMicro & 0x0FFFFFFFu);
  const uint64_t lonField = (uint64_t)((uint32_t)lonMicro & 0x1FFFFFFFu);
  uint64_t v = sruPackBitsPure(data) & ~0x01FFFFFFFFFFFFFFull;
  v |= latField | (lonField << 28);
  for (int i = 0; i < 8; i++) data[i] = (uint8_t)(v >> (8 * i));
}

// Whole-frame transplant: bytes 0-6 are copied from the car frame; byte 7
// keeps the phone frame's bits 1-7 (counter/checksum region) and takes only
// bit 0 - the longitude field's sign bit (bit 56) - from the car frame, so
// the transplanted coordinates are bit-exact and no checksum fixup is due.
static inline bool sruComposeTransplantPure(const uint8_t *carData,
                                            const uint8_t *stockData,
                                            uint8_t *out) {
  if (!carData || !stockData || !out) return false;
  for (int i = 0; i < 7; i++) out[i] = carData[i];
  out[7] = (uint8_t)((stockData[7] & 0xFEu) | (carData[7] & 0x01u));
  return true;
}

// Equirectangular distance in whole metres between two microdegree
// positions (111320 m per degree, longitude scaled by cos of the first
// point's latitude). Mirrors the reference firmware's rounding: values up
// to 20000 m round to nearest, larger values truncate. Display use only.
static inline int32_t sruDistanceMetersPure(int32_t latA, int32_t lonA,
                                            int32_t latB, int32_t lonB) {
  const double dy = (double)(latB - latA) * 1e-6 * 111320.0;
  const double dx = (double)(lonB - lonA) * 1e-6 * 111320.0 *
                    cos((double)latA * 1e-6 * 0.017453292519943295);
  const double d = sqrt(dx * dx + dy * dy);
  if (d <= 20000.0) return (int32_t)(d + 0.5);
  return (int32_t)d;
}

// Single gate shared by the reactive and heartbeat resend paths.
static inline bool sruRewriteGateOpenPure(bool enabled, bool busIsChassis,
                                          bool carValid, uint32_t carAgeMs) {
  return enabled && busIsChassis && carValid &&
         carAgeMs <= SRU_CAR_FRESH_MS_PURE;
}
