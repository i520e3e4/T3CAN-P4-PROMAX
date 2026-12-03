export const PREV3 = 'prev3';
export const POSTV3 = 'postv3';
export const P4_REVISION_BOUNDARY = 300;

const REVISION_PATTERN = /(?:^|[-_.])(prev3|postv3)(?:[-_.]|$)/i;
const FULL_IMAGE_PATTERN = /(?:merged|fullflash)/i;
const EXCLUDED_PATTERN = /(?:sha256|checksum|md5|\.ota\.|ota_|bootloader|partition[-_]?table)/i;

/**
 * Classify a GitHub release asset as a full-flash image for one P4 revision.
 * Returns "prev3", "postv3", or null.
 */
export function classifyAsset(asset) {
  const name = String(asset?.name || '');
  if (!/\.bin$/i.test(name)) return null;
  if (EXCLUDED_PATTERN.test(name)) return null;
  if (!FULL_IMAGE_PATTERN.test(name)) return null;
  const match = name.match(REVISION_PATTERN);
  return match ? match[1].toLowerCase() : null;
}

/** Revision bucket used by this project's release naming. */
export function variantForRevision(revision) {
  if (!Number.isFinite(revision) || revision < 0) return null;
  return revision >= P4_REVISION_BOUNDARY ? POSTV3 : PREV3;
}

function assetScore(asset) {
  const name = String(asset.name || '');
  let score = 0;
  if (/fullflash/i.test(name)) score += 4;
  if (/merged/i.test(name)) score += 3;
  if (/t3can-p4-promax/i.test(name)) score += 2;
  if (/(?:^|[-_.])c6(?:[-_.]|$)/i.test(name)) score += 1;
  return score;
}

function sha256For(asset, sums) {
  const digest = String(asset?.digest || '');
  if (/^sha256:[0-9a-f]{64}$/i.test(digest)) return digest.slice(7).toLowerCase();
  const fromSums = sums?.[asset.name];
  return /^[0-9a-f]{64}$/i.test(fromSums || '') ? fromSums.toLowerCase() : null;
}

/**
 * Build the public manifest. `releases` is the GitHub Releases API array,
 * newest first. `sumsByTag` optionally maps tag -> {assetName: sha256}.
 */
export function buildManifest(releases, sumsByTag = {}) {
  const output = [];

  for (const release of Array.isArray(releases) ? releases : []) {
    if (!release || release.draft) continue;
    const tag = String(release.tag_name || release.tag || '');
    if (!tag) continue;

    const candidates = (release.assets || [])
      .map((asset) => ({ asset, variant: classifyAsset(asset) }))
      .filter((entry) => entry.variant);

    if (!candidates.length) continue;

    // Prefer C6 images when a release contains both C5 and C6 builds.
    const hasC6 = candidates.some(({ asset }) => /(?:^|[-_.])c6(?:[-_.]|$)/i.test(asset.name));
    const usable = candidates.filter(({ asset }) => {
      const isC6 = /(?:^|[-_.])c6(?:[-_.]|$)/i.test(asset.name);
      const isC5 = /(?:^|[-_.])c5(?:[-_.]|$)/i.test(asset.name);
      if (hasC6) return isC6;
      return !isC5;
    });

    const sums = sumsByTag[tag] || {};
    const best = new Map();
    for (const { asset, variant } of usable) {
      const current = best.get(variant);
      if (!current || assetScore(asset) > assetScore(current) ||
          (assetScore(asset) === assetScore(current) && Number(asset.size) > Number(current.size))) {
        best.set(variant, asset);
      }
    }

    const images = {};
    for (const [variant, asset] of best) {
      images[variant] = {
        asset: asset.name,
        size: Number(asset.size) || 0,
        sha256: sha256For(asset, sums),
        download: `/dl/${encodeURIComponent(tag)}/${encodeURIComponent(asset.name)}`,
      };
    }

    if (!Object.keys(images).length) continue;

    output.push({
      tag,
      name: release.name || tag,
      prerelease: Boolean(release.prerelease),
      published_at: release.published_at || release.created_at || null,
      html_url: release.html_url || null,
      kind: /bench/i.test(tag) || Object.values(images).some((image) => /bench/i.test(image.asset))
        ? 'bench'
        : 'full',
      images,
    });
  }

  return output;
}

/** Parse a SHA256SUMS.txt body into {filename: hash}. */
export function parseSums(text) {
  const sums = {};
  for (const line of String(text || '').split(/\r?\n/)) {
    const match = line.match(/^([0-9a-f]{64})\s+\*?(.+?)\s*$/i);
    if (match) sums[match[2]] = match[1].toLowerCase();
  }
  return sums;
}
