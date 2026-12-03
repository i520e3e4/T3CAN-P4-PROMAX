import { APP, CSS, HTML } from './generated-assets.js';
import { buildManifest, classifyAsset, parseSums } from './lib.js';

const REPO = 'i520e3e4/T3CAN-P4-PROMAX';
const RELEASES_API = `https://api.github.com/repos/${REPO}/releases?per_page=20`;
const RELEASES_MIRROR = `https://ungh.cc/repos/${REPO}/releases`;
const MANIFEST_CACHE_KEY = 'https://t3can-flash.internal/api/manifest-v2';
const MANIFEST_FRESH_MS = 5 * 60 * 1000;
const SAFE_SEGMENT = /^[A-Za-z0-9._-]+$/;

class HttpError extends Error {
  constructor(status, message) {
    super(message);
    this.status = status;
  }
}

function json(data, status = 200, extraHeaders = {}) {
  const headers = new Headers({
    'Content-Type': 'application/json; charset=utf-8',
    'Access-Control-Allow-Origin': '*',
    'Cache-Control': 'no-store',
    'X-Content-Type-Options': 'nosniff',
  });
  for (const [key, value] of Object.entries(extraHeaders)) headers.set(key, value);
  return new Response(JSON.stringify(data), { status, headers });
}

function htmlHeaders() {
  return new Headers({
    'Content-Type': 'text/html; charset=utf-8',
    'Cache-Control': 'no-cache',
    'X-Content-Type-Options': 'nosniff',
    'X-Frame-Options': 'DENY',
    'Referrer-Policy': 'no-referrer',
    'Permissions-Policy': 'serial=(self)',
    'Content-Security-Policy': [
      "default-src 'none'",
      "script-src 'self' https://fastly.jsdelivr.net https://cdn.jsdelivr.net",
      "style-src 'self'",
      "img-src 'self' data:",
      "connect-src 'self'",
      "font-src 'self'",
      "base-uri 'none'",
      "form-action 'none'",
      "frame-ancestors 'none'",
    ].join('; '),
  });
}

function githubHeaders(env) {
  const headers = {
    Accept: 'application/vnd.github+json',
    'User-Agent': 'T3CAN-P4-PROMAX-WebFlash',
    'X-GitHub-Api-Version': '2022-11-28',
  };
  if (env?.GITHUB_TOKEN) headers.Authorization = `Bearer ${env.GITHUB_TOKEN}`;
  return headers;
}

async function fetchReleases(env) {
  // A token is optional. Without one, api.github.com rate-limits by egress IP,
  // which Cloudflare shares across many requests, so try the public mirror
  // first and keep the official API as the fallback (or the primary when a
  // token is configured).
  const sources = env?.GITHUB_TOKEN ? ['github', 'mirror'] : ['mirror', 'github'];
  const errors = [];
  for (const source of sources) {
    try {
      const releases = source === 'github' ? await fetchReleasesFromGithub(env) : await fetchReleasesFromMirror();
      if (Array.isArray(releases)) return releases;
    } catch (error) {
      errors.push(`${source}: ${error?.message || error}`);
    }
  }
  throw new HttpError(502, `无法获取 GitHub Releases（${errors.join('；')}）`);
}

async function fetchReleasesFromGithub(env) {
  const response = await fetch(RELEASES_API, { headers: githubHeaders(env) });
  if (!response.ok) {
    const detail = await response.text().catch(() => '');
    throw new Error(`HTTP ${response.status}${detail ? ` ${detail.slice(0, 120)}` : ''}`);
  }
  const releases = await response.json();
  if (!Array.isArray(releases)) throw new Error('返回了意外数据');
  return releases;
}

async function fetchReleasesFromMirror() {
  const response = await fetch(RELEASES_MIRROR, {
    headers: { 'User-Agent': 'T3CAN-P4-PROMAX-WebFlash', Accept: 'application/json' },
  });
  if (!response.ok) throw new Error(`HTTP ${response.status}`);
  const payload = await response.json();
  if (!Array.isArray(payload?.releases)) throw new Error('返回了意外数据');
  return payload.releases.map((release) => ({
    tag_name: release.tag,
    name: release.name,
    draft: Boolean(release.draft),
    prerelease: Boolean(release.prerelease),
    published_at: release.publishedAt,
    created_at: release.createdAt,
    html_url: `https://github.com/${REPO}/releases/tag/${encodeURIComponent(release.tag || '')}`,
    body: release.markdown,
    assets: (release.assets || []).map((asset) => ({
      name: String(asset.downloadUrl || '').split('/').pop(),
      size: asset.size,
      content_type: asset.contentType,
    })),
  }));
}

async function fetchSums(tag, env) {
  const url = `https://github.com/${REPO}/releases/download/${encodeURIComponent(tag)}/SHA256SUMS.txt`;
  try {
    const response = await fetch(url, {
      headers: { 'User-Agent': 'T3CAN-P4-PROMAX-WebFlash', Accept: 'text/plain' },
      redirect: 'follow',
    });
    if (!response.ok) return {};
    return parseSums(await response.text());
  } catch {
    return {};
  }
}

async function loadManifest(env, ctx, force = false) {
  const cache = globalThis.caches?.default;
  let cached = null;
  if (cache) {
    const hit = await cache.match(MANIFEST_CACHE_KEY);
    if (hit) cached = await hit.json().catch(() => null);
  }

  const generatedAt = cached?.generated_at ? Date.parse(cached.generated_at) : NaN;
  const fresh = Number.isFinite(generatedAt) && Date.now() - generatedAt < MANIFEST_FRESH_MS;
  if (cached && fresh && !force) {
    return json(cached, 200, { 'Cache-Control': 'public, max-age=60' });
  }

  try {
    const releases = await fetchReleases(env);

    const needsSums = releases.some((release) =>
      (release.assets || []).some(
        (asset) => classifyAsset(asset) && !/^sha256:[0-9a-f]{64}$/i.test(String(asset.digest || '')),
      ),
    );

    const sumsByTag = {};
    if (needsSums) {
      const tags = releases
        .filter((release) => (release.assets || []).some((asset) => classifyAsset(asset)))
        .map((release) => release.tag_name)
        .filter(Boolean)
        .slice(0, 20);
      const results = await Promise.allSettled(tags.map((tag) => fetchSums(tag, env)));
      results.forEach((result, index) => {
        if (result.status === 'fulfilled') sumsByTag[tags[index]] = result.value;
      });
    }

    const body = {
      repo: REPO,
      generated_at: new Date().toISOString(),
      releases: buildManifest(releases, sumsByTag),
    };

    if (cache) {
      const stored = new Response(JSON.stringify(body), {
        headers: { 'Content-Type': 'application/json; charset=utf-8', 'Cache-Control': 'public, max-age=86400' },
      });
      ctx?.waitUntil?.(cache.put(MANIFEST_CACHE_KEY, stored));
    }
    return json(body, 200, { 'Cache-Control': 'public, max-age=60' });
  } catch (error) {
    // Serve the last good manifest rather than failing the whole page when
    // both upstream sources are temporarily unavailable.
    if (cached?.releases?.length) {
      return json({ ...cached, stale: true }, 200, {
        'Cache-Control': 'no-store',
        'X-Manifest-Stale': '1',
      });
    }
    throw error;
  }
}

async function proxyAsset(request, parts, env, ctx) {
  const tag = decodeURIComponent(parts[2] || '');
  const asset = decodeURIComponent(parts.slice(3).join('/'));
  if (!SAFE_SEGMENT.test(tag) || !SAFE_SEGMENT.test(asset) || asset.includes('/')) {
    throw new HttpError(400, '非法的固件路径');
  }

  const cache = globalThis.caches?.default;
  const cacheKey = `https://t3can-flash.internal/dl/${tag}/${asset}`;
  if (cache) {
    const hit = await cache.match(cacheKey);
    if (hit) return hit;
  }

  const upstreamUrl = `https://github.com/${REPO}/releases/download/${encodeURIComponent(tag)}/${encodeURIComponent(asset)}`;
  const headers = { 'User-Agent': 'T3CAN-P4-PROMAX-WebFlash', Accept: 'application/octet-stream' };
  const range = request.headers.get('Range');
  if (range) headers.Range = range;

  const upstream = await fetch(upstreamUrl, { headers, redirect: 'follow' });
  if (!upstream.ok && upstream.status !== 206) {
    throw new HttpError(upstream.status === 404 ? 404 : 502, `固件下载失败 HTTP ${upstream.status}`);
  }

  const outHeaders = new Headers({
    'Content-Type': 'application/octet-stream',
    'Content-Disposition': `attachment; filename="${asset}"`,
    'Access-Control-Allow-Origin': '*',
    'Access-Control-Expose-Headers': 'Content-Length, Content-Range, Accept-Ranges',
    'Cache-Control': 'public, max-age=31536000, immutable',
    'Accept-Ranges': 'bytes',
    'X-Content-Type-Options': 'nosniff',
  });
  const length = upstream.headers.get('Content-Length');
  if (length) outHeaders.set('Content-Length', length);
  const contentRange = upstream.headers.get('Content-Range');
  if (contentRange) outHeaders.set('Content-Range', contentRange);

  const response = new Response(upstream.body, { status: upstream.status, headers: outHeaders });
  if (cache && upstream.status === 200 && !range) {
    const task = cache.put(cacheKey, response.clone());
    ctx?.waitUntil?.(task);
  }
  return response;
}

export default {
  async fetch(request, env = {}, ctx = {}) {
    try {
      const url = new URL(request.url);
      const path = url.pathname;

      if (request.method !== 'GET' && request.method !== 'HEAD') {
        return json({ error: 'Method not allowed' }, 405, { Allow: 'GET, HEAD' });
      }

      if (path === '/' || path === '/index.html') {
        return new Response(HTML, { headers: htmlHeaders() });
      }
      if (path === '/app.js') {
        return new Response(APP, {
          headers: {
            'Content-Type': 'application/javascript; charset=utf-8',
            'Cache-Control': 'no-cache',
            'X-Content-Type-Options': 'nosniff',
          },
        });
      }
      if (path === '/style.css') {
        return new Response(CSS, {
          headers: {
            'Content-Type': 'text/css; charset=utf-8',
            'Cache-Control': 'no-cache',
            'X-Content-Type-Options': 'nosniff',
          },
        });
      }
      if (path === '/healthz') {
        return json({ ok: true, repo: REPO });
      }
      if (path === '/api/manifest') {
        return await loadManifest(env, ctx, url.searchParams.has('refresh'));
      }
      if (path.startsWith('/dl/')) {
        return await proxyAsset(request, path.split('/'), env, ctx);
      }

      return json({ error: 'Not found' }, 404);
    } catch (error) {
      const status = Number(error?.status) || 500;
      return json({ error: error?.message || 'Internal error' }, status);
    }
  },
};
