import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import worker from '../dist/worker.js';

const ctx = { waitUntil() {} };
const root = new URL('../', import.meta.url);
const read = (name) => readFileSync(fileURLToPath(new URL(name, root)), 'utf8');

const HASH_A = 'a'.repeat(64);
const HASH_B = 'b'.repeat(64);
const releases = [
  {
    tag_name: 'bench-v0.1.0',
    name: 'Bench diagnostics',
    prerelease: true,
    draft: false,
    published_at: '2026-12-03T00:00:00Z',
    html_url: 'https://github.com/i520e3e4/T3CAN-P4-PROMAX/releases/tag/bench-v0.1.0',
    assets: [
      {
        name: 'T3CANBench-C6-prev3-FULLFLASH.merged.bin',
        size: 33554432,
        digest: `sha256:${HASH_A}`,
      },
      {
        name: 'T3CANBench-C6-postv3-FULLFLASH.merged.bin',
        size: 33554432,
        digest: `sha256:${HASH_B}`,
      },
      { name: 'SHA256SUMS.txt', size: 217 },
    ],
  },
];

function mirrorPayload() {
  return {
    releases: releases.map((release) => ({
      tag: release.tag_name,
      name: release.name,
      draft: release.draft,
      prerelease: release.prerelease,
      publishedAt: release.published_at,
      createdAt: release.published_at,
      markdown: '',
      assets: release.assets.map((asset) => ({
        size: asset.size,
        contentType: 'application/octet-stream',
        downloadUrl: `https://github.com/i520e3e4/T3CAN-P4-PROMAX/releases/download/${release.tag_name}/${asset.name}`,
      })),
    })),
  };
}

function mockGithub({ mirror = 'ok', api = 'ok' } = {}) {
  const original = globalThis.fetch;
  globalThis.fetch = async (input, init = {}) => {
    const url = String(input);
    if (url.startsWith('https://ungh.cc/repos/i520e3e4/T3CAN-P4-PROMAX/releases')) {
      if (mirror === 'fail') return new Response('down', { status: 503 });
      const payload = mirrorPayload();
      // The mirror does not expose asset digests; strip them to exercise SHA256SUMS.
      for (const release of payload.releases) {
        for (const asset of release.assets) delete asset.digest;
      }
      return new Response(JSON.stringify(payload), {
        status: 200,
        headers: { 'Content-Type': 'application/json' },
      });
    }
    if (url.startsWith('https://api.github.com/repos/i520e3e4/T3CAN-P4-PROMAX/releases')) {
      if (api === 'fail') return new Response('{"message":"rate limited"}', { status: 403 });
      return new Response(JSON.stringify(releases), {
        status: 200,
        headers: { 'Content-Type': 'application/json' },
      });
    }
    if (url.includes('/releases/download/bench-v0.1.0/SHA256SUMS.txt')) {
      return new Response(`${HASH_A}  T3CANBench-C6-prev3-FULLFLASH.merged.bin\n${HASH_B}  T3CANBench-C6-postv3-FULLFLASH.merged.bin\n`, {
        status: 200,
        headers: { 'Content-Type': 'text/plain' },
      });
    }
    if (url.includes('/releases/download/bench-v0.1.0/T3CANBench-C6-postv3-FULLFLASH.merged.bin')) {
      return new Response(new Uint8Array([1, 2, 3, 4]), {
        status: 200,
        headers: { 'Content-Length': '4', 'Content-Type': 'application/octet-stream' },
      });
    }
    throw new Error(`Unexpected fetch in test: ${url} ${init.method || 'GET'}`);
  };
  return () => {
    globalThis.fetch = original;
  };
}

test('serves the flasher page and client assets', async () => {
  const page = await worker.fetch(new Request('https://flash.test/'), {}, ctx);
  assert.equal(page.status, 200);
  assert.match(page.headers.get('content-security-policy'), /script-src 'self'/);
  assert.match(await page.text(), /T3CAN-P4-PROMAX/);

  const app = await worker.fetch(new Request('https://flash.test/app.js'), {}, ctx);
  assert.equal(app.status, 200);
  assert.match(await app.text(), /requestPort/);

  const css = await worker.fetch(new Request('https://flash.test/style.css'), {}, ctx);
  assert.equal(css.status, 200);
  assert.match(await css.text(), /--cyan/);
});

test('builds the manifest from GitHub releases', async () => {
  const restore = mockGithub();
  try {
    const response = await worker.fetch(new Request('https://flash.test/api/manifest'), {}, ctx);
    assert.equal(response.status, 200);
    assert.equal(response.headers.get('access-control-allow-origin'), '*');
    const body = await response.json();
    assert.equal(body.repo, 'i520e3e4/T3CAN-P4-PROMAX');
    assert.equal(body.releases.length, 1);
    assert.equal(body.releases[0].tag, 'bench-v0.1.0');
    assert.equal(body.releases[0].kind, 'bench');
    assert.equal(body.releases[0].images.prev3.sha256, HASH_A);
    assert.equal(body.releases[0].images.postv3.sha256, HASH_B);
    assert.equal(
      body.releases[0].images.postv3.download,
      '/dl/bench-v0.1.0/T3CANBench-C6-postv3-FULLFLASH.merged.bin',
    );
  } finally {
    restore();
  }
});

test('falls back to the official API when the mirror is down', async () => {
  const restore = mockGithub({ mirror: 'fail' });
  try {
    const response = await worker.fetch(new Request('https://flash.test/api/manifest'), {}, ctx);
    assert.equal(response.status, 200);
    const body = await response.json();
    assert.equal(body.releases[0].tag, 'bench-v0.1.0');
    assert.equal(body.releases[0].images.prev3.sha256, HASH_A);
  } finally {
    restore();
  }
});

test('serves the mirror without asset digests by using SHA256SUMS', async () => {
  const restore = mockGithub();
  try {
    const response = await worker.fetch(new Request('https://flash.test/api/manifest'), {}, ctx);
    const body = await response.json();
    assert.equal(body.releases[0].images.postv3.sha256, HASH_B);
  } finally {
    restore();
  }
});

test('reports 502 when both upstream sources fail and no cache exists', async () => {
  const restore = mockGithub({ mirror: 'fail', api: 'fail' });
  try {
    const response = await worker.fetch(new Request('https://flash.test/api/manifest'), {}, ctx);
    assert.equal(response.status, 502);
    const body = await response.json();
    assert.match(body.error, /无法获取 GitHub Releases/);
  } finally {
    restore();
  }
});

test('proxies release assets with download headers', async () => {
  const restore = mockGithub();
  try {
    const response = await worker.fetch(
      new Request('https://flash.test/dl/bench-v0.1.0/T3CANBench-C6-postv3-FULLFLASH.merged.bin'),
      {},
      ctx,
    );
    assert.equal(response.status, 200);
    assert.equal(response.headers.get('access-control-allow-origin'), '*');
    assert.match(response.headers.get('content-disposition'), /T3CANBench-C6-postv3-FULLFLASH\.merged\.bin/);
    assert.deepEqual(new Uint8Array(await response.arrayBuffer()), new Uint8Array([1, 2, 3, 4]));
  } finally {
    restore();
  }
});

test('rejects unsafe or unknown paths', async () => {
  const unsafe = await worker.fetch(new Request('https://flash.test/dl/tag/..%2Fsecret'), {}, ctx);
  assert.equal(unsafe.status, 400);

  const missing = await worker.fetch(new Request('https://flash.test/nope'), {}, ctx);
  assert.equal(missing.status, 404);
});

test('every DOM id referenced by app.js exists in index.html', () => {
  const html = read('src/index.html');
  const app = read('src/app.js');
  const ids = new Set([...html.matchAll(/\bid="([^"]+)"/g)].map((match) => match[1]));
  const referenced = [...app.matchAll(/getElementById\('([^']+)'\)/g)].map((match) => match[1]);
  assert.ok(referenced.length > 20);
  for (const id of referenced) assert.ok(ids.has(id), `missing id: ${id}`);
});
