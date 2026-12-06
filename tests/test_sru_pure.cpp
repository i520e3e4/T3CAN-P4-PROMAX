#include <cassert>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "sru_pure.h"

// SRU pure-logic host test: frame validity, microdegree position codec,
// whole-frame transplant composition and the goal-distance approximation.
// Expectations are derived from the reverse-engineered frame format
// (latitude bits 0-27 / longitude bits 28-56, microdegrees), not from the
// implementation under test.
int main() {
  // --- frame validity -------------------------------------------------------
  assert(sruPositionFrameValidPure(0x309, 8, false, false));
  assert(sruPositionFrameValidPure(0x3DB, 8, false, false));
  assert(sruPositionFrameValidPure(0x3DC, 8, false, false));
  assert(!sruPositionFrameValidPure(0x3F8, 8, false, false));
  assert(!sruPositionFrameValidPure(0x309, 7, false, false));
  assert(!sruPositionFrameValidPure(0x309, 8, true, false));
  assert(!sruPositionFrameValidPure(0x309, 8, false, true));

  // --- encode/decode roundtrip ----------------------------------------------
  const int32_t kCases[][2] = {
      {0, 0},
      {31123456, 120987654},     // ~Wuxi
      {-33868897, 151209296},    // ~Sydney
      {90000000, 180000000},     // field maxima
      {-90000000, -180000000},   // field minima
      {1, -1},
      {-1, 1},
      {45678901, -123456789},
  };
  for (const auto &c : kCases) {
    uint8_t buf[8] = {};
    sruEncodePositionPure(buf, c[0], c[1]);
    int32_t lat = 0, lon = 0;
    sruDecodePositionPure(buf, lat, lon);
    assert(lat == c[0]);
    assert(lon == c[1]);
  }

  // Hand-built bit stream: latitude -1 (28-bit all ones), longitude -1
  // (29-bit all ones), counter bits 57-63 zero.
  {
    uint8_t buf[8] = {};
    const uint64_t v = 0x0FFFFFFFull | (0x1FFFFFFFull << 28);
    for (int i = 0; i < 8; i++) buf[i] = (uint8_t)(v >> (8 * i));
    int32_t lat = 0, lon = 0;
    sruDecodePositionPure(buf, lat, lon);
    assert(lat == -1);
    assert(lon == -1);
  }

  // Encode must preserve bits 57-63 (counter/checksum region).
  {
    uint8_t buf[8] = {0, 0, 0, 0, 0, 0, 0, 0xA0};
    sruEncodePositionPure(buf, 31123456, 120987654);
    assert((buf[7] & 0xFEu) == 0xA0u);
    int32_t lat = 0, lon = 0;
    sruDecodePositionPure(buf, lat, lon);
    assert(lat == 31123456 && lon == 120987654);
  }

  // --- transplant composition -------------------------------------------------
  {
    const uint8_t car[8] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x01};
    const uint8_t stock[8] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x00, 0xFE};
    uint8_t out[8] = {};
    assert(sruComposeTransplantPure(car, stock, out));
    for (int i = 0; i < 7; i++) assert(out[i] == car[i]);
    assert(out[7] == 0xFF);  // stock high bits kept, car sign bit taken
    const uint8_t car2[8] = {0, 0, 0, 0, 0, 0, 0, 0x00};
    const uint8_t stock2[8] = {0, 0, 0, 0, 0, 0, 0, 0xFF};
    assert(sruComposeTransplantPure(car2, stock2, out));
    assert(out[7] == 0xFE);  // car sign bit 0 clears stock bit 0 only
    assert(!sruComposeTransplantPure(nullptr, stock, out));
    assert(!sruComposeTransplantPure(car, nullptr, out));
    assert(!sruComposeTransplantPure(car, stock, nullptr));
  }

  // A transplanted frame decodes to exactly the car coordinates while the
  // phone frame's counter/checksum bits survive.
  for (const auto &c : kCases) {
    uint8_t car[8] = {}, stock[8] = {}, out[8] = {};
    sruEncodePositionPure(car, c[0], c[1]);
    sruEncodePositionPure(stock, -1234567, 7654321);
    stock[7] |= 0x54;  // arbitrary counter/checksum material in bits 57-63
    assert(sruComposeTransplantPure(car, stock, out));
    int32_t lat = 0, lon = 0;
    sruDecodePositionPure(out, lat, lon);
    assert(lat == c[0]);
    assert(lon == c[1]);
    assert((out[7] & 0xFEu) == (stock[7] & 0xFEu));
  }

  // --- distance ---------------------------------------------------------------
  assert(sruDistanceMetersPure(31123456, 120987654, 31123456, 120987654) == 0);
  // One degree of latitude is exactly the 111320 m scale factor.
  assert(sruDistanceMetersPure(0, 0, 1000000, 0) == 111320);
  // One degree of longitude at the equator matches it.
  assert(sruDistanceMetersPure(0, 0, 0, 1000000) == 111320);
  // At 60 degrees latitude the longitude scale halves (cos 60 = 0.5).
  const int32_t d60 = sruDistanceMetersPure(60000000, 0, 60000000, 1000000);
  assert(d60 >= 55659 && d60 <= 55661);
  // 0.01 degree of latitude is ~1113 m (rounds to nearest below 20000 m).
  assert(sruDistanceMetersPure(0, 0, 10000, 0) == 1113);
  // Diagonal degree at the equator: magnitude ~157.4 km, truncation range.
  const int32_t dDiag = sruDistanceMetersPure(0, 0, 1000000, 1000000);
  assert(dDiag >= 157420 && dDiag <= 157435);

  // --- gate -------------------------------------------------------------------
  assert(sruRewriteGateOpenPure(true, true, true, 0));
  assert(sruRewriteGateOpenPure(true, true, true, SRU_CAR_FRESH_MS_PURE));
  assert(!sruRewriteGateOpenPure(true, true, true, SRU_CAR_FRESH_MS_PURE + 1));
  assert(!sruRewriteGateOpenPure(false, true, true, 0));
  assert(!sruRewriteGateOpenPure(true, false, true, 0));
  assert(!sruRewriteGateOpenPure(true, true, false, 0));

  return 0;
}
