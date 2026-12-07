#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// Ambient blink: turn-signal-synced ambient lighting (0x679).
//
// Written locally from the reverse-engineered specification of the baicyber
// P4can-No-Reboot amb11 firmware (see
// workspace/albert-kl22-summon-re/REPORT-amb11-ambient.md); no upstream
// source was copied. The car broadcasts the ambient-light frame 0x679
// (DLC=7: byte0 flags, bytes 1-3 RGB, byte4 brightness, bytes 5-6 copied
// verbatim); the turn signal state comes from 0x3E3 byte0 bit4, fed to two
// trackers. While a tracker is active the firmware rewrites 0x679 about
// every 10 ms, breathing (triangle wave) or alternating between two colours
// in phase with the blinker, and sends one trailing restore frame when both
// sides go quiet.
//
// Assumptions taken where the report leaves items open (REPORT-amb11 §8),
// each marked below; see the CHANGELOG entry for how to verify them live:
//   [A1] Bus: the report never names the physical bus of 0x679, so the
//   runtime accepts the template from ANY bus and sends the rewrite back
//   to the bus the template came from. Stats expose ambientTemplate and
//   ambientBus so the real car tells us which bus it is.
//   [A2] Echo suppression: the report recovers two 5-byte memcmps against
//   shadow buffers plus a 599 ms window, but the second buffer's role is
//   undetermined. Only the first comparison is implemented (incoming
//   bytes 1-5 vs our last sent frame within 599 ms); the second buffer
//   is not emulated.
//   [A3] Tracker period is initialised to 710 ms (the reference default),
//   so the first takeover has no extra delay; it is then measured from
//   rising-edge to rising-edge intervals.
//   [A4] Alternate mode byte4 is assumed to be the constant peak
//   brightness ambientHi (the report only suspects this).
//   [A5] "Follow car colour" (color2 == 0) reads RGB from the factory
//   template (the last stock 0x679 captured while no session was active);
//   the report locates the read point but not the write point of its
//   colour cache, and the factory template is the same stock colour.
//   [A6] The phase <= 59 ms early branch in the breathe path (suspected
//   peak-hold/dead-zone) is not emulated: at phase ~0 the triangle
//   factor is already 255 (peak), so the branch changes nothing visible.
//   [A7] The session-end trailing frame is the factory template with
//   byte0 bit3 set, as the report's send block does; its exact buffer
//   provenance in the reference is undetermined.
//   [A8] CAN full-recovery resets the session/template state like the
//   rest of the lighting runtime; the switch itself is persistent NVS
//   and is never reset by recovery (the report found no reset hook).

static constexpr uint32_t AMBIENT_ID_PURE = 0x679u;
static constexpr uint32_t AMBIENT_TRIGGER_ID_PURE = 0x3E3u;
static constexpr uint8_t AMBIENT_DLC_PURE = 7u;

// The rewrite template must be fresher than 30,001 ms or the service
// refuses to take over (report §1.3).
static constexpr uint32_t AMBIENT_TEMPLATE_FRESH_MS_PURE = 30001u;
// Continuous resends are throttled to at least 9 ms apart (~10 ms cadence).
static constexpr uint32_t AMBIENT_TX_MIN_GAP_MS_PURE = 9u;
// Own-frame echo suppression window (report §1.2).
static constexpr uint32_t AMBIENT_ECHO_WINDOW_MS_PURE = 599u;
// Default blinker period when the measured period is <= 399 ms
// (report §3.2); 710 ms is the typical Tesla indicator period.
static constexpr uint32_t AMBIENT_DEFAULT_PERIOD_MS_PURE = 710u;
static constexpr uint32_t AMBIENT_PERIOD_FALLBACK_MAX_MS_PURE = 399u;

static constexpr uint8_t AMBIENT_PRESET_DEFAULT_PURE = 5u;  // red
static constexpr uint8_t AMBIENT_HI_DEFAULT_PURE = 255u;
static constexpr uint8_t AMBIENT_LO_DEFAULT_PURE = 0u;
static constexpr uint8_t AMBIENT_RATE_DEFAULT_PURE = 100u;
static constexpr uint8_t AMBIENT_RATE_MIN_PURE = 20u;
static constexpr uint8_t AMBIENT_RATE_MAX_PURE = 200u;

// Preset colour table (report §4.1), index 0 = preset 1.
static constexpr uint8_t AMBIENT_PRESET_RGB_PURE[7][3] = {
    {255, 255, 255},  // 1 warm white
    {0, 43, 255},     // 2 blue
    {143, 57, 255},   // 3 purple
    {255, 53, 195},   // 4 magenta
    {255, 0, 0},      // 5 red (default)
    {255, 164, 0},    // 6 orange
    {84, 255, 160},   // 7 mint
};

static inline bool ambientFrameValidPure(uint32_t id, uint8_t dlc,
                                         bool extended, bool remote) {
  return id == AMBIENT_ID_PURE && dlc == AMBIENT_DLC_PURE && !extended &&
         !remote;
}

static inline bool ambientTriggerValidPure(uint32_t id, uint8_t dlc,
                                           bool extended, bool remote) {
  return id == AMBIENT_TRIGGER_ID_PURE && dlc >= 1u && !extended && !remote;
}

// --- packed NVS keys (namespace "features", report §5.2) ------------------
// ambBlink = 0x100 | (preset << 1) | blink
static inline uint32_t ambientPackBlinkPure(uint8_t preset, bool blink) {
  return 0x100u | ((uint32_t)(preset & 0x07u) << 1) |
         (blink ? 1u : 0u);
}
// Returns false when the version/effective bits are wrong (whole value
// discarded); an out-of-range preset falls back to the default red (5).
static inline bool ambientUnpackBlinkPure(uint32_t v, uint8_t &preset,
                                          bool &blink) {
  if ((v & ~0x1Fu) != 0x100u) return false;
  const uint8_t p = (uint8_t)((v >> 1) & 0x07u);
  preset = (p >= 1u && p <= 7u) ? p : AMBIENT_PRESET_DEFAULT_PURE;
  blink = (v & 1u) != 0u;
  return true;
}

// ambTune = 0x1000000 | (rate << 16) | (lo << 8) | hi
static inline uint32_t ambientPackTunePure(uint8_t rate, uint8_t lo,
                                           uint8_t hi) {
  return 0x1000000u | ((uint32_t)rate << 16) | ((uint32_t)lo << 8) | hi;
}
// Returns false (whole group discarded, defaults kept) unless bit24 is
// set, hi > lo, lo <= 128 and rate is in [20, 200].
static inline bool ambientUnpackTunePure(uint32_t v, uint8_t &rate,
                                         uint8_t &lo, uint8_t &hi) {
  if ((v & 0x1000000u) == 0u) return false;
  const uint8_t r = (uint8_t)((v >> 16) & 0xFFu);
  const uint8_t l = (uint8_t)((v >> 8) & 0xFFu);
  const uint8_t h = (uint8_t)(v & 0xFFu);
  if (h <= l || l > 128u || r < AMBIENT_RATE_MIN_PURE ||
      r > AMBIENT_RATE_MAX_PURE)
    return false;
  rate = r;
  lo = l;
  hi = h;
  return true;
}

// ambAlt = 0x100 | (color2 << 1) | mode
static inline uint32_t ambientPackAltPure(uint8_t color2, uint8_t mode) {
  return 0x100u | ((uint32_t)(color2 & 0x07u) << 1) | (mode & 1u);
}
// Returns false unless bit8 is set (whole group discarded).
static inline bool ambientUnpackAltPure(uint32_t v, uint8_t &color2,
                                        uint8_t &mode) {
  if ((v & 0x100u) == 0u) return false;
  color2 = (uint8_t)((v >> 1) & 0x07u);
  mode = (uint8_t)(v & 1u);
  return true;
}

// --- turn-signal tracker ----------------------------------------------------
// 16-byte tracker in the reference (report §2.2): state bit, anchor
// (rising-edge) timestamp, most-recent-edge timestamp, measured period.
struct AmbientTrackerPure {
  bool state = false;
  uint32_t anchorMs = 0;
  uint32_t lastEdgeMs = 0;
  uint32_t periodMs = AMBIENT_DEFAULT_PERIOD_MS_PURE;
  uint32_t prevRisingMs = 0;
  bool hasPrevRising = false;
};

static inline void ambientTrackerStepPure(AmbientTrackerPure &t, bool bit,
                                          uint32_t now) {
  if (bit == t.state) return;
  t.state = bit;
  t.lastEdgeMs = now;
  if (bit) {
    t.anchorMs = now;
    if (t.hasPrevRising && now != t.prevRisingMs) {
      const uint32_t measured = now - t.prevRisingMs;
      if (measured > 0u) t.periodMs = measured;
    }
    t.prevRisingMs = now;
    t.hasPrevRising = true;
  }
}

// Active iff the state bit is 1 and the most recent edge is less than
// measured period x 1.4 ago (report §2.2).
static inline bool ambientTrackerActivePure(const AmbientTrackerPure &t,
                                            uint32_t now) {
  if (!t.state) return false;
  const uint32_t sinceEdge = now - t.lastEdgeMs;
  return sinceEdge < (t.periodMs * 14u) / 10u;
}

// Effective blink period: measured period, or the 710 ms default when the
// measured period is <= 399 ms (report §3.2).
static inline uint32_t ambientEffectivePeriodPure(uint32_t periodMs) {
  return periodMs <= AMBIENT_PERIOD_FALLBACK_MAX_MS_PURE
             ? AMBIENT_DEFAULT_PERIOD_MS_PURE
             : periodMs;
}

// Breathe mode: effective period scaled by rate (P' = P x 100 / rate,
// rate clamped to >= 20; rate 100 follows the real rhythm).
static inline uint32_t ambientBreathePeriodPure(uint32_t periodMs,
                                                uint8_t rate) {
  const uint32_t r = rate < AMBIENT_RATE_MIN_PURE ? AMBIENT_RATE_MIN_PURE
                                                  : rate;
  return (uint32_t)(((uint64_t)ambientEffectivePeriodPure(periodMs) * 100u) /
                    r);
}

// Triangle-wave factor 0..255 for a phase inside one period: 255 at the
// rising edge, 0 at half period, back to 255 at the period end
// (report §3.3). [A6] the phase <= 59 ms early branch is not emulated.
static inline uint8_t ambientTriangleFactorPure(uint32_t phaseMs,
                                                uint32_t periodMs) {
  if (periodMs == 0u) return 255u;
  const uint32_t half = periodMs / 2u;
  if (half == 0u) return 255u;
  const uint32_t p = phaseMs % periodMs;
  if (p < half) return (uint8_t)(((half - p) * 255u) / half);
  return (uint8_t)(((p - half) * 255u) / half);
}

// Brightness = lo + (hi - lo) x factor / 255, integer linear interpolation;
// the two ends are min/maxed first, as in the reference (report §3.3).
static inline uint8_t ambientBrightnessPure(uint8_t lo, uint8_t hi,
                                            uint8_t factor) {
  const uint32_t mn = lo < hi ? lo : hi;
  const uint32_t mx = lo < hi ? hi : lo;
  return (uint8_t)(mn + ((mx - mn) * (uint32_t)factor) / 255u);
}

// Colour 1: preset 0 follows the template (car) colour, 1-7 look up the
// table, anything else falls back to table entry 0 (report §3.5).
static inline void ambientPresetRgbPure(uint8_t preset,
                                        const uint8_t *templateRgb,
                                        uint8_t *outRgb) {
  if (!outRgb) return;
  if (preset == 0u) {
    if (templateRgb) {
      outRgb[0] = templateRgb[0];
      outRgb[1] = templateRgb[1];
      outRgb[2] = templateRgb[2];
    } else {
      outRgb[0] = outRgb[1] = outRgb[2] = 0;
    }
    return;
  }
  const uint8_t idx = (preset >= 1u && preset <= 7u) ? (uint8_t)(preset - 1u)
                                                     : 0u;
  outRgb[0] = AMBIENT_PRESET_RGB_PURE[idx][0];
  outRgb[1] = AMBIENT_PRESET_RGB_PURE[idx][1];
  outRgb[2] = AMBIENT_PRESET_RGB_PURE[idx][2];
}

// Colour 2 (alternate mode): 0 follows the car colour, 1-7 look up the
// table, anything else falls back to table entry 0 (report §3.4).
static inline void ambientAltRgbPure(uint8_t color2, const uint8_t *carRgb,
                                     uint8_t *outRgb) {
  if (!outRgb) return;
  if (color2 == 0u) {
    if (carRgb) {
      outRgb[0] = carRgb[0];
      outRgb[1] = carRgb[1];
      outRgb[2] = carRgb[2];
    } else {
      outRgb[0] = outRgb[1] = outRgb[2] = 0;
    }
    return;
  }
  const uint8_t idx = (color2 >= 1u && color2 <= 7u) ? (uint8_t)(color2 - 1u)
                                                     : 0u;
  outRgb[0] = AMBIENT_PRESET_RGB_PURE[idx][0];
  outRgb[1] = AMBIENT_PRESET_RGB_PURE[idx][1];
  outRgb[2] = AMBIENT_PRESET_RGB_PURE[idx][2];
}

// Compose the rewrite frame: start from the template, set byte0 bit3,
// overwrite RGB + brightness, keep bytes 5-6 verbatim (report §3.6).
static inline void ambientComposePure(const uint8_t *tmpl,
                                      const uint8_t *rgb, uint8_t brightness,
                                      uint8_t *out) {
  if (!tmpl || !rgb || !out) return;
  memcpy(out, tmpl, 7);
  out[0] = (uint8_t)(out[0] | 0x08u);
  out[1] = rgb[0];
  out[2] = rgb[1];
  out[3] = rgb[2];
  out[4] = brightness;
}

// Single gate shared by the service: switch on, template valid and fresh,
// and a tracker active.
static inline bool ambientGateOpenPure(bool enabled, bool templateValid,
                                       uint32_t templateAgeMs,
                                       bool trackerActive) {
  return enabled && templateValid &&
         templateAgeMs <= AMBIENT_TEMPLATE_FRESH_MS_PURE && trackerActive;
}

// Own-frame echo check [A2]: incoming bytes 1-5 equal our last sent frame
// within 599 ms (report §1.2, first comparison only).
static inline bool ambientIsEchoPure(const uint8_t *rx,
                                     const uint8_t *shadow, uint32_t now,
                                     uint32_t shadowMs) {
  if (!rx || !shadow || shadowMs == 0u) return false;
  if ((uint32_t)(now - shadowMs) >= AMBIENT_ECHO_WINDOW_MS_PURE)
    return false;
  return memcmp(rx + 1, shadow + 1, 5) == 0;
}
