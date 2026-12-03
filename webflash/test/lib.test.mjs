import test from 'node:test';
import assert from 'node:assert/strict';
import {
  buildManifest,
  classifyAsset,
  parseSums,
  variantForRevision,
} from '../src/lib.js';

const HASH_A = 'a'.repeat(64);
const HASH_B = 'b'.repeat(64);

test('classifyAsset accepts full merged images only', () => {
  assert.equal(classifyAsset({ name: 'T3CANBench-C6-prev3-FULLFLASH.merged.bin' }), 'prev3');
  assert.equal(classifyAsset({ name: 'T3CANBench-C6-postv3-FULLFLASH.merged.bin' }), 'postv3');
  assert.equal(classifyAsset({ name: 'T3CAN-P4-PROMAX-C6-POSTV3-FULLFLASH.MERGED.BIN' }), 'postv3');
  assert.equal(classifyAsset({ name: 'T3CANBench-C5-prev3-FULLFLASH.merged.bin' }), 'prev3');
  assert.equal(classifyAsset({ name: 'T3CANBench-C6-prev3.ota.bin' }), null);
  assert.equal(classifyAsset({ name: 'bootloader.bin' }), null);
  assert.equal(classifyAsset({ name: 'SHA256SUMS.txt' }), null);
  assert.equal(classifyAsset({ name: 'T3CANBench-C6-prev3.bin' }), null);
});

test('variantForRevision uses the v3.00 boundary', () => {
  assert.equal(variantForRevision(0), 'prev3');
  assert.equal(variantForRevision(299), 'prev3');
  assert.equal(variantForRevision(300), 'postv3');
  assert.equal(variantForRevision(301), 'postv3');
  assert.equal(variantForRevision(NaN), null);
});

test('buildManifest prefers C6 and carries digests', () => {
  const releases = [
    {
      tag_name: 'bench-v0.1.0',
      name: 'Bench',
      prerelease: true,
      draft: false,
      published_at: '2026-12-03T00:00:00Z',
      html_url: 'https://github.com/i520e3e4/T3CAN-P4-PROMAX/releases/tag/bench-v0.1.0',
      assets: [
        { name: 'T3CANBench-C6-prev3-FULLFLASH.merged.bin', size: 33554432, digest: `sha256:${HASH_A}` },
        { name: 'T3CANBench-C6-postv3-FULLFLASH.merged.bin', size: 33554432, digest: `sha256:${HASH_B}` },
        { name: 'T3CANBench-C5-prev3-FULLFLASH.merged.bin', size: 33554432, digest: `sha256:${'c'.repeat(64)}` },
        { name: 'SHA256SUMS.txt', size: 217 },
        { name: 'T3CANBench.ino', size: 2538 },
      ],
    },
  ];

  const manifest = buildManifest(releases);
  assert.equal(manifest.length, 1);
  assert.equal(manifest[0].tag, 'bench-v0.1.0');
  assert.equal(manifest[0].kind, 'bench');
  assert.deepEqual(Object.keys(manifest[0].images).sort(), ['postv3', 'prev3']);
  assert.equal(manifest[0].images.prev3.sha256, HASH_A);
  assert.equal(manifest[0].images.postv3.sha256, HASH_B);
  assert.equal(
    manifest[0].images.prev3.download,
    '/dl/bench-v0.1.0/T3CANBench-C6-prev3-FULLFLASH.merged.bin',
  );
});

test('buildManifest falls back to SHA256SUMS and skips drafts', () => {
  const releases = [
    {
      tag_name: 'v1.0.0',
      prerelease: false,
      draft: true,
      assets: [{ name: 'T3CAN-P4-PROMAX-C6-prev3-FULLFLASH.merged.bin', size: 10 }],
    },
    {
      tag_name: 'v0.9.0',
      prerelease: false,
      draft: false,
      assets: [{ name: 'T3CAN-P4-PROMAX-C6-postv3-FULLFLASH.merged.bin', size: 10 }],
    },
  ];
  const manifest = buildManifest(releases, { 'v0.9.0': { 'T3CAN-P4-PROMAX-C6-postv3-FULLFLASH.merged.bin': HASH_B } });
  assert.equal(manifest.length, 1);
  assert.equal(manifest[0].tag, 'v0.9.0');
  assert.equal(manifest[0].images.postv3.sha256, HASH_B);
});

test('buildManifest omits releases with only C5 or no full image', () => {
  const manifest = buildManifest([
    {
      tag_name: 'c5-only',
      assets: [{ name: 'T3CANBench-C5-postv3-FULLFLASH.merged.bin', size: 10 }],
    },
    {
      tag_name: 'app-only',
      assets: [{ name: 'T3CANBench-C6-postv3-app.bin', size: 10 }],
    },
  ]);
  assert.deepEqual(manifest, []);
});

test('parseSums handles sha256sum output', () => {
  const sums = parseSums(`${HASH_A}  a.bin\n${HASH_B} *b.bin\nbad line\n`);
  assert.deepEqual(sums, { 'a.bin': HASH_A, 'b.bin': HASH_B });
});
