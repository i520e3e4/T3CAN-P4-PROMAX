#include <cassert>
#include <cstdint>
#include <cstring>
#include "ambient_pure.h"

// Ambient-blink pure-logic host test: triangle-wave brightness, colour
// table, packed NVS key encode/decode with invalid-value rejection,
// tracker activity, frame composition and the service gate. Expectations
// are derived from the reverse-engineered specification
// (REPORT-amb11-ambient.md), not from the implementation under test.
int main() {
  // --- frame validity -------------------------------------------------------
  assert(ambientFrameValidPure(0x679, 7, false, false));
  assert(!ambientFrameValidPure(0x679, 8, false, false));
  assert(!ambientFrameValidPure(0x679, 7, true, false));
  assert(!ambientFrameValidPure(0x679, 7, false, true));
  assert(!ambientFrameValidPure(0x3E3, 7, false, false));
  assert(ambientTriggerValidPure(0x3E3, 8, false, false));
  assert(ambientTriggerValidPure(0x3E3, 1, false, false));
  assert(!ambientTriggerValidPure(0x3E3, 0, false, false));
  assert(!ambientTriggerValidPure(0x679, 8, false, false));

  // --- colour table -----------------------------------------------------------
  uint8_t rgb[3] = {};
  ambientPresetRgbPure(1, nullptr, rgb);
  assert(rgb[0] == 255 && rgb[1] == 255 && rgb[2] == 255);  // warm white
  ambientPresetRgbPure(2, nullptr, rgb);
  assert(rgb[0] == 0 && rgb[1] == 43 && rgb[2] == 255);  // blue
  ambientPresetRgbPure(3, nullptr, rgb);
  assert(rgb[0] == 143 && rgb[1] == 57 && rgb[2] == 255);  // purple
  ambientPresetRgbPure(4, nullptr, rgb);
  assert(rgb[0] == 255 && rgb[1] == 53 && rgb[2] == 195);  // magenta
  ambientPresetRgbPure(5, nullptr, rgb);
  assert(rgb[0] == 255 && rgb[1] == 0 && rgb[2] == 0);  // red (default)
  ambientPresetRgbPure(6, nullptr, rgb);
  assert(rgb[0] == 255 && rgb[1] == 164 && rgb[2] == 0);  // orange
  ambientPresetRgbPure(7, nullptr, rgb);
  assert(rgb[0] == 84 && rgb[1] == 255 && rgb[2] == 160);  // mint
  ambientPresetRgbPure(9, nullptr, rgb);  // out of range -> table entry 0
  assert(rgb[0] == 255 && rgb[1] == 255 && rgb[2] == 255);
  const uint8_t car[3] = {10, 20, 30};
  ambientPresetRgbPure(0, car, rgb);  // preset 0 follows the car colour
  assert(rgb[0] == 10 && rgb[1] == 20 && rgb[2] == 30);
  ambientAltRgbPure(0, car, rgb);  // color2 0 follows the car colour
  assert(rgb[0] == 10 && rgb[1] == 20 && rgb[2] == 30);
  ambientAltRgbPure(5, car, rgb);
  assert(rgb[0] == 255 && rgb[1] == 0 && rgb[2] == 0);
  ambientAltRgbPure(9, car, rgb);  // out of range -> table entry 0
  assert(rgb[0] == 255 && rgb[1] == 255 && rgb[2] == 255);

  // --- triangle wave + brightness interpolation -------------------------------
  // Period 710: factor 255 at the edge, 0 at half period, 255 at the end.
  assert(ambientTriangleFactorPure(0, 710) == 255);
  assert(ambientTriangleFactorPure(355, 710) == 0);
  assert(ambientTriangleFactorPure(709, 710) == 254);
  assert(ambientTriangleFactorPure(710, 710) == 255);  // wraps to next cycle
  assert(ambientTriangleFactorPure(177, 710) == 127);  // (355-177)*255/355
  assert(ambientTriangleFactorPure(532, 710) == 127);  // (532-355)*255/355
  assert(ambientTriangleFactorPure(0, 0) == 255);      // degenerate period
  // Brightness: lo + (hi-lo) * factor / 255, integer interpolation.
  assert(ambientBrightnessPure(0, 255, 255) == 255);
  assert(ambientBrightnessPure(0, 255, 0) == 0);
  assert(ambientBrightnessPure(0, 255, 128) == 128);
  assert(ambientBrightnessPure(50, 200, 255) == 200);
  assert(ambientBrightnessPure(50, 200, 0) == 50);
  assert(ambientBrightnessPure(50, 200, 128) == 125);  // 50+150*128/255
  assert(ambientBrightnessPure(200, 50, 0) == 50);     // ends min/maxed first
  assert(ambientBrightnessPure(200, 50, 255) == 200);

  // --- effective / breathe period ----------------------------------------------
  assert(ambientEffectivePeriodPure(0) == 710);
  assert(ambientEffectivePeriodPure(399) == 710);
  assert(ambientEffectivePeriodPure(400) == 400);
  assert(ambientEffectivePeriodPure(710) == 710);
  assert(ambientBreathePeriodPure(710, 100) == 710);  // rate 100: real rhythm
  assert(ambientBreathePeriodPure(710, 200) == 355);  // rate 200: twice fast
  assert(ambientBreathePeriodPure(710, 20) == 3550);  // rate 20: 5x slower
  assert(ambientBreathePeriodPure(710, 0) == 3550);   // rate clamped to >= 20
  assert(ambientBreathePeriodPure(710, 19) == 3550);
  assert(ambientBreathePeriodPure(300, 100) == 710);  // short period -> 710

  // --- packed NVS keys: roundtrip ----------------------------------------------
  {
    uint8_t preset = 0;
    bool blink = false;
    const uint32_t packed = ambientPackBlinkPure(5, true);
    assert(packed == 0x10Bu);
    assert(ambientUnpackBlinkPure(packed, preset, blink));
    assert(preset == 5 && blink);
    assert(ambientUnpackBlinkPure(ambientPackBlinkPure(1, false), preset,
                                   blink));
    assert(preset == 1 && !blink);
    // Out-of-range preset falls back to 5 (red), value still accepted.
    assert(ambientUnpackBlinkPure(0x100u | (0u << 1) | 1u, preset, blink));
    assert(preset == 5 && blink);
  }
  {
    uint8_t rate = 0, lo = 0, hi = 0;
    const uint32_t packed = ambientPackTunePure(100, 0, 255);
    assert(packed == 0x16400FFu);
    assert(ambientUnpackTunePure(packed, rate, lo, hi));
    assert(rate == 100 && lo == 0 && hi == 255);
    assert(ambientUnpackTunePure(ambientPackTunePure(20, 128, 200), rate, lo,
                                  hi));
    assert(rate == 20 && lo == 128 && hi == 200);
  }
  {
    uint8_t color2 = 0, mode = 0;
    const uint32_t packed = ambientPackAltPure(3, 1);
    assert(packed == 0x107u);
    assert(ambientUnpackAltPure(packed, color2, mode));
    assert(color2 == 3 && mode == 1);
    assert(ambientUnpackAltPure(ambientPackAltPure(0, 0), color2, mode));
    assert(color2 == 0 && mode == 0);
  }

  // --- packed NVS keys: invalid values discarded --------------------------------
  {
    uint8_t preset = 5, rate = 100, lo = 0, hi = 255, color2 = 0, mode = 0;
    bool blink = true;
    assert(!ambientUnpackBlinkPure(0x000u, preset, blink));  // version bit off
    assert(!ambientUnpackBlinkPure(0x120u, preset, blink));  // stray bits
    assert(!ambientUnpackBlinkPure(0x1FFu, preset, blink));
    assert(!ambientUnpackTunePure(0x006400FFu, rate, lo, hi));  // bit24 off
    assert(!ambientUnpackTunePure(0x01646464u, rate, lo, hi));  // hi == lo
    assert(!ambientUnpackTunePure(0x0164C864u, rate, lo, hi));  // hi < lo
    assert(!ambientUnpackTunePure(0x016481C8u, rate, lo, hi));  // lo=129 > 128
    assert(!ambientUnpackTunePure(0x011300FFu, rate, lo, hi));  // rate=19 < 20
    assert(!ambientUnpackTunePure(0x01C900FFu, rate, lo, hi));  // rate=201
    assert(!ambientUnpackAltPure(0x000u, color2, mode));         // bit8 off
    assert(!ambientUnpackAltPure(0x0FFu, color2, mode));
  }

  // --- tracker ------------------------------------------------------------------
  {
    AmbientTrackerPure t;
    assert(t.periodMs == 710);  // default so first takeover has no delay
    assert(!ambientTrackerActivePure(t, 1000));
    ambientTrackerStepPure(t, true, 1000);  // rising edge
    assert(t.state && t.anchorMs == 1000 && t.lastEdgeMs == 1000);
    assert(ambientTrackerActivePure(t, 1000));
    assert(ambientTrackerActivePure(t, 1000 + 993));  // < 710*1.4 = 994
    assert(!ambientTrackerActivePure(t, 1000 + 994));  // >= 994: stale
    ambientTrackerStepPure(t, false, 1500);             // falling edge
    assert(!t.state && t.lastEdgeMs == 1500);
    assert(!ambientTrackerActivePure(t, 1500));
    // Second rising edge 710 ms later measures the period.
    ambientTrackerStepPure(t, true, 1710);
    assert(t.periodMs == 710);
    assert(t.anchorMs == 1710);
    // A 400 ms period is measured as-is (fallback to 710 happens at use).
    AmbientTrackerPure u;
    ambientTrackerStepPure(u, true, 0);
    ambientTrackerStepPure(u, false, 200);
    ambientTrackerStepPure(u, true, 400);
    assert(u.periodMs == 400);
    // No edge: same bit re-fed changes nothing.
    const uint32_t anchor = u.anchorMs;
    ambientTrackerStepPure(u, true, 500);
    assert(u.anchorMs == anchor && u.periodMs == 400);
  }

  // --- frame composition ---------------------------------------------------------
  {
    const uint8_t tmpl[7] = {0x21, 0x10, 0x20, 0x30, 0x80, 0xAB, 0xCD};
    uint8_t out[7] = {};
    const uint8_t c[3] = {255, 0, 0};
    ambientComposePure(tmpl, c, 200, out);
    assert(out[0] == 0x29);  // 0x21 | 0x08
    assert(out[1] == 255 && out[2] == 0 && out[3] == 0);
    assert(out[4] == 200);
    assert(out[5] == 0xAB && out[6] == 0xCD);  // verbatim
    // Template already carrying bit3 stays bit3.
    const uint8_t tmpl2[7] = {0x29, 1, 2, 3, 4, 5, 6};
    ambientComposePure(tmpl2, c, 0, out);
    assert(out[0] == 0x29 && out[4] == 0);
  }

  // --- echo suppression -----------------------------------------------------------
  {
    const uint8_t shadow[7] = {0x29, 255, 0, 0, 200, 0xAB, 0xCD};
    const uint8_t echo[7] = {0x21, 255, 0, 0, 200, 0xAB, 0xCD};
    const uint8_t other[7] = {0x21, 10, 20, 30, 100, 0xAB, 0xCD};
    assert(ambientIsEchoPure(echo, shadow, 1000, 500));   // bytes 1-5 match
    assert(!ambientIsEchoPure(echo, shadow, 2000, 500));  // window 599 ms
    assert(ambientIsEchoPure(echo, shadow, 1098, 500));   // 598 ms: inside
    assert(!ambientIsEchoPure(echo, shadow, 1099, 500));  // 599 ms: outside
    assert(!ambientIsEchoPure(other, shadow, 1000, 500));  // different RGB
    assert(!ambientIsEchoPure(echo, shadow, 1000, 0));     // no shadow yet
  }

  // --- service gate ----------------------------------------------------------------
  assert(ambientGateOpenPure(true, true, 0, true));
  assert(ambientGateOpenPure(true, true, 30001, true));
  assert(!ambientGateOpenPure(true, true, 30002, true));
  assert(!ambientGateOpenPure(false, true, 0, true));
  assert(!ambientGateOpenPure(true, false, 0, true));
  assert(!ambientGateOpenPure(true, true, 0, false));

  return 0;
}
