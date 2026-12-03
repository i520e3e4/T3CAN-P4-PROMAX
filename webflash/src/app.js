/* global navigator, crypto */

const ESPTOOL_VERSION = '0.7.1';
const ESPTOOL_URLS = [
  `https://fastly.jsdelivr.net/npm/esptool-js@${ESPTOOL_VERSION}/bundle.js`,
  `https://cdn.jsdelivr.net/npm/esptool-js@${ESPTOOL_VERSION}/bundle.js`,
];
const REVISION_BOUNDARY = 300;

const ui = {
  browserBar: document.getElementById('browserBar'),
  errorBox: document.getElementById('errorBox'),
  errorText: document.getElementById('errorText'),
  connectBtn: document.getElementById('connectBtn'),
  disconnectBtn: document.getElementById('disconnectBtn'),
  refreshBtn: document.getElementById('refreshBtn'),
  chipName: document.getElementById('chipName'),
  chipRevision: document.getElementById('chipRevision'),
  flashSize: document.getElementById('flashSize'),
  matchState: document.getElementById('matchState'),
  manifestStatus: document.getElementById('manifestStatus'),
  latestRelease: document.getElementById('latestRelease'),
  releaseLink: document.getElementById('releaseLink'),
  imageBadges: document.getElementById('imageBadges'),
  imageName: document.getElementById('imageName'),
  imageSize: document.getElementById('imageSize'),
  imageSha: document.getElementById('imageSha'),
  imageNote: document.getElementById('imageNote'),
  eraseAll: document.getElementById('eraseAll'),
  flashBtn: document.getElementById('flashBtn'),
  progressCard: document.getElementById('progressCard'),
  progressBar: document.getElementById('progressBar'),
  barFill: document.getElementById('barFill'),
  pct: document.getElementById('pct'),
  phase: document.getElementById('phase'),
  logbox: document.getElementById('logbox'),
};

const state = {
  manifest: null,
  release: null,
  image: null,
  variant: null,
  loader: null,
  transport: null,
  connected: false,
  busy: false,
  chipName: '',
  revision: null,
  flashSize: '',
};

let esptoolPromise = null;
let logLines = [];

function setText(element, text) {
  if (element) element.textContent = text;
}

function log(message) {
  const text = String(message ?? '').replace(/\r/g, '');
  for (const line of text.split('\n')) {
    if (line.trim()) logLines.push(line);
  }
  if (logLines.length > 400) logLines = logLines.slice(-400);
  ui.logbox.textContent = logLines.join('\n');
  ui.logbox.scrollTop = ui.logbox.scrollHeight;
}

const terminal = {
  clean() {
    logLines = [];
    ui.logbox.textContent = '';
  },
  writeLine(data) {
    log(data);
  },
  write(data) {
    log(data);
  },
};

function showError(message) {
  setText(ui.errorText, message);
  ui.errorBox.hidden = false;
  ui.errorBox.scrollIntoView({ behavior: 'smooth', block: 'nearest' });
}

function clearError() {
  ui.errorBox.hidden = true;
  setText(ui.errorText, '');
}

function setProgress(value, phase) {
  const percent = Math.max(0, Math.min(100, Number(value) || 0));
  ui.barFill.style.width = `${percent.toFixed(1)}%`;
  ui.pct.textContent = `${percent.toFixed(1)}%`;
  ui.progressBar.setAttribute('aria-valuenow', String(Math.round(percent)));
  if (phase) ui.phase.textContent = phase;
}

function formatBytes(bytes) {
  const value = Number(bytes);
  if (!Number.isFinite(value) || value <= 0) return '—';
  return `${(value / (1024 * 1024)).toFixed(2)} MB`;
}

function formatRevision(revision) {
  if (!Number.isFinite(revision)) return '—';
  return `v${Math.floor(revision / 100)}.${String(revision % 100).padStart(2, '0')} (${revision})`;
}

function friendlyError(error) {
  const message = String(error?.message || error || '未知错误');
  if (/No port selected|user aborted|The user aborted|requestPort/i.test(message)) {
    return '没有选择串口。请重新点击“连接并识别芯片”，在弹窗中选择 ESP32-P4 的 USB 串口。';
  }
  if (/Failed to connect|Failed to sync|timed out|Timeout/i.test(message)) {
    return '连接超时。按住 BOOT 不放，点按一次 RST，松开 BOOT 后重试；确认使用数据线，且串口没有被其他烧录工具占用。';
  }
  return message;
}

function setBusy(busy) {
  state.busy = busy;
  ui.connectBtn.disabled = busy;
  ui.refreshBtn.disabled = busy;
  ui.disconnectBtn.disabled = busy;
  ui.connectBtn.textContent = busy ? '正在连接…' : '连接并识别芯片';
}

function setChipFacts({ name, revision, flash, match }) {
  setText(ui.chipName, name || '未连接');
  setText(ui.chipRevision, revision === undefined || revision === null ? '—' : formatRevision(revision));
  setText(ui.flashSize, flash || '—');
  setText(ui.matchState, match || '—');
}

function setBadges(items) {
  ui.imageBadges.replaceChildren();
  for (const [text, kind] of items) {
    const badge = document.createElement('span');
    badge.className = `badge ${kind || ''}`.trim();
    badge.textContent = text;
    ui.imageBadges.appendChild(badge);
  }
}

async function loadEsptool() {
  if (!esptoolPromise) {
    esptoolPromise = (async () => {
      let lastError;
      for (const url of ESPTOOL_URLS) {
        try {
          return await import(url);
        } catch (error) {
          lastError = error;
        }
      }
      throw new Error(`烧录组件加载失败：${lastError?.message || '请检查网络后刷新页面'}`);
    })();
  }
  return esptoolPromise;
}

async function loadManifest(force = false) {
  setText(ui.manifestStatus, force ? '正在刷新发布信息…' : '正在获取最新发布…');
  const response = await fetch(`/api/manifest${force ? '?refresh=1' : ''}`, { cache: 'no-store' });
  const data = await response.json().catch(() => null);
  if (!response.ok) throw new Error(data?.error || `镜像清单获取失败 HTTP ${response.status}`);
  if (!Array.isArray(data?.releases) || data.releases.length === 0) {
    throw new Error('仓库中还没有可烧录的完整镜像。请确认 GitHub Releases 至少包含一个 merged.bin 文件。');
  }

  state.manifest = data;
  setText(ui.manifestStatus, `已获取 ${data.releases.length} 个发布版本`);
  const latest = data.releases[0];
  const variants = Object.keys(latest.images).join(' / ');
  setText(ui.latestRelease, `${latest.tag}${latest.prerelease ? ' · 预发行' : ''} · ${variants}`);
  if (latest.html_url && latest.html_url.startsWith('https://github.com/')) {
    ui.releaseLink.href = latest.html_url;
    ui.releaseLink.hidden = false;
  } else {
    ui.releaseLink.hidden = true;
  }
  return data;
}

function pickImage(variant) {
  for (const release of state.manifest?.releases || []) {
    const image = release.images?.[variant];
    if (image) return { release, image };
  }
  return null;
}

function renderImage(release, image, variant) {
  state.release = release;
  state.image = image;
  state.variant = variant;

  setText(ui.latestRelease, `${release.tag}${release.prerelease ? ' · 预发行' : ''}`);
  if (release.html_url && release.html_url.startsWith('https://github.com/')) {
    ui.releaseLink.href = release.html_url;
    ui.releaseLink.hidden = false;
  }

  const badges = [
    [variant === 'prev3' ? 'prev3 · 芯片 < v3.00' : 'postv3 · 芯片 ≥ v3.00', 'info'],
    [release.kind === 'bench' ? '台架诊断固件' : '功能固件', release.kind === 'bench' ? 'warn' : 'ok'],
    ['C6 无线', 'info'],
  ];
  if (release.prerelease) badges.push(['预发行', 'danger']);
  setBadges(badges);

  setText(ui.imageName, image.asset);
  setText(ui.imageSize, `大小 ${formatBytes(image.size)}`);
  setText(ui.imageSha, image.sha256 ? `SHA-256 ${image.sha256}` : 'SHA-256 未提供');
  setText(
    ui.imageNote,
    release.kind === 'bench'
      ? '台架诊断固件：只通过 USB 串口输出启动日志、C6 无线扫描结果和三路 CAN 只监听计数，不含 Wi-Fi 热点和中文控制面板。'
      : '功能固件：包含 Dashboard 与 OTA，具体功能以发布说明为准。',
  );

  const canFlash = state.connected && Boolean(image.sha256);
  ui.flashBtn.disabled = !canFlash;
  if (!image.sha256) {
    showError('该发布没有提供 SHA-256 校验值，为避免写入损坏镜像，页面已阻止一键烧录。');
  }
}

function renderDisconnected() {
  state.release = null;
  state.image = null;
  state.variant = null;
  state.connected = false;
  setChipFacts({});
  setBadges([]);
  setText(ui.imageName, '连接设备后显示');
  setText(ui.imageSize, '—');
  setText(ui.imageSha, '—');
  setText(ui.imageNote, '请先连接设备，页面会读取 P4 芯片修订版并匹配镜像。');
  ui.flashBtn.disabled = true;
  ui.disconnectBtn.hidden = true;
}

async function cleanupConnection({ reset = false } = {}) {
  const loader = state.loader;
  const transport = state.transport;
  state.loader = null;
  state.transport = null;
  state.connected = false;

  if (reset && loader) {
    try {
      await loader.after('hard_reset');
    } catch {
      // The port may already be gone after a reset or a failed write.
    }
  }
  if (transport) {
    try {
      await transport.disconnect();
    } catch {
      // Ignore a port that was unplugged or already closed.
    }
  }
  ui.disconnectBtn.hidden = true;
  ui.flashBtn.disabled = true;
}

async function connect() {
  if (state.busy) return;
  clearError();

  if (state.connected) {
    showError('设备已经连接。请先点“断开”，再重新连接。');
    return;
  }

  if (!('serial' in navigator)) {
    showError('当前浏览器不支持 Web Serial。请使用电脑版 Chrome 或 Edge，并通过 https 打开本页。');
    return;
  }

  setBusy(true);
  try {
    // Ask for the port first: the browser requires this call to happen inside
    // the click's user activation, before any await on network or module loads.
    const port = await navigator.serial.requestPort();

    const manifest = state.manifest || (await loadManifest());
    if (!manifest.releases?.length) throw new Error('镜像清单为空');

    const { ESPLoader, Transport } = await loadEsptool();
    const transport = new Transport(port, false);
    const loader = new ESPLoader({
      transport,
      baudrate: 115200,
      romBaudrate: 115200,
      terminal,
    });
    state.transport = transport;
    state.loader = loader;

    log('正在连接芯片（自动复位）…');
    const description = await loader.main('default_reset');
    const chipName = loader.chip?.CHIP_NAME || description || '';
    if (!/ESP32-P4/i.test(`${chipName} ${description}`)) {
      throw new Error(`检测到 ${description || chipName || '未知芯片'}，不是 ESP32-P4。请确认选择的是主板的 USB 串口。`);
    }
    if (loader.secureDownloadMode) {
      throw new Error('芯片处于 Secure Download Mode，无法读取修订版或烧录未签名镜像。');
    }

    const revision = await loader.chip.getChipRevision(loader);
    if (!Number.isFinite(revision)) throw new Error('无法读取芯片修订版，已停止匹配。');
    const flashSize = await loader.detectFlashSize();
    state.chipName = chipName;
    state.revision = revision;
    state.flashSize = flashSize || '';

    const variant = revision >= REVISION_BOUNDARY ? 'postv3' : 'prev3';
    setChipFacts({
      name: chipName,
      revision,
      flash: flashSize || '未知',
      match: `正在匹配 ${variant}…`,
    });

    if (!/^32MB$/i.test(flashSize || '')) {
      throw new Error(`检测到 Flash 容量为 ${flashSize || '未知'}，与 32 MB 完整镜像不匹配，已停止。`);
    }

    const security = await loader.getSecurityInfo().catch(() => null);
    if (security?.parsedFlags?.SECURE_BOOT_EN) {
      throw new Error('芯片已启用 Secure Boot，不能烧录未签名镜像。');
    }
    if (security?.parsedFlags?.SECURE_DOWNLOAD_ENABLE) {
      throw new Error('芯片已启用 Secure Download，当前页面无法烧录。');
    }

    const match = pickImage(variant);
    if (!match) {
      throw new Error(`没有找到适用于 ${variant} 的完整镜像。请检查最新 Release 是否包含对应文件。`);
    }

    state.connected = true;
    renderImage(match.release, match.image, variant);
    setChipFacts({
      name: chipName,
      revision,
      flash: flashSize,
      match: `已匹配 ${variant}`,
    });
    ui.disconnectBtn.hidden = false;
    log(`匹配完成：${match.release.tag} / ${match.image.asset}`);
  } catch (error) {
    showError(friendlyError(error));
    log(`错误：${error?.stack || error}`);
    await cleanupConnection({ reset: true });
    renderDisconnected();
  } finally {
    setBusy(false);
  }
}

async function sha256Hex(bytes) {
  const digest = await crypto.subtle.digest('SHA-256', bytes);
  return Array.from(new Uint8Array(digest), (byte) => byte.toString(16).padStart(2, '0')).join('');
}

async function downloadImage(image, onProgress) {
  const response = await fetch(image.download, { cache: 'default' });
  if (!response.ok) throw new Error(`固件下载失败 HTTP ${response.status}`);

  const total = Number(response.headers.get('content-length')) || Number(image.size) || 0;
  if (!response.body) {
    const buffer = new Uint8Array(await response.arrayBuffer());
    onProgress(1);
    return buffer;
  }

  const output = total > 0 ? new Uint8Array(total) : null;
  const chunks = [];
  const reader = response.body.getReader();
  let received = 0;

  for (;;) {
    const { done, value } = await reader.read();
    if (done) break;
    if (output) {
      if (received + value.length > output.length) throw new Error('固件下载大小超过发布信息，已停止。');
      output.set(value, received);
    } else {
      chunks.push(value);
    }
    received += value.length;
    if (total > 0) onProgress(Math.min(1, received / total));
  }

  if (output) {
    if (received !== output.length) throw new Error(`固件下载不完整：${received} / ${output.length} 字节`);
    return output;
  }

  const result = new Uint8Array(received);
  let offset = 0;
  for (const chunk of chunks) {
    result.set(chunk, offset);
    offset += chunk.length;
  }
  return result;
}

async function flash() {
  if (state.busy) return;
  if (!state.loader || !state.image) {
    showError('请先连接设备并完成镜像匹配。');
    return;
  }
  if (!state.image.sha256) {
    showError('该镜像没有 SHA-256 校验值，已阻止烧录。');
    return;
  }

  clearError();
  state.busy = true;
  ui.connectBtn.disabled = true;
  ui.refreshBtn.disabled = true;
  ui.disconnectBtn.disabled = true;
  ui.flashBtn.disabled = true;
  ui.progressCard.hidden = false;
  terminal.clean();
  setProgress(0, '下载固件');
  log(`开始烧录：${state.release?.tag} / ${state.image.asset}`);

  try {
    const data = await downloadImage(state.image, (fraction) => {
      setProgress(fraction * 10, `下载固件 ${(fraction * 100).toFixed(0)}%`);
    });
    if (state.image.size && data.length !== state.image.size) {
      throw new Error(`固件大小不符：${data.length} / ${state.image.size} 字节`);
    }

    setProgress(12, '校验 SHA-256');
    const hash = await sha256Hex(data);
    if (hash !== state.image.sha256.toLowerCase()) {
      throw new Error(`SHA-256 不匹配，下载文件可能损坏。期望 ${state.image.sha256}，实际 ${hash}`);
    }
    log(`SHA-256 校验通过：${hash}`);

    setProgress(20, '写入 Flash');
    const flashSize = /^(?:256KB|512KB|1MB|2MB|2MB-c1|4MB|4MB-c1|8MB|16MB|32MB|64MB|128MB)$/i.test(state.flashSize)
      ? state.flashSize
      : 'detect';

    await state.loader.writeFlash({
      fileArray: [{ data, address: 0 }],
      flashSize,
      flashMode: 'keep',
      flashFreq: 'keep',
      eraseAll: ui.eraseAll.checked,
      compress: true,
      reportProgress: (index, written, total) => {
        const fraction = total > 0 ? written / total : 0;
        setProgress(20 + fraction * 75, `写入 Flash ${(fraction * 100).toFixed(0)}%`);
      },
    });

    setProgress(97, '重启设备');
    try {
      await state.loader.after('hard_reset');
    } catch (error) {
      log(`自动重启失败，请手动断电重连：${error?.message || error}`);
    }
    setProgress(100, '烧录完成');
    setText(ui.matchState, '烧录完成');
    log('烧录完成，设备已重启。');
  } catch (error) {
    ui.phase.textContent = '烧录失败';
    showError(friendlyError(error));
    log(`错误：${error?.stack || error}`);
  } finally {
    state.busy = false;
    ui.connectBtn.disabled = false;
    ui.refreshBtn.disabled = false;
    ui.disconnectBtn.disabled = false;
    await cleanupConnection({ reset: false });
    renderDisconnected();
  }
}

ui.connectBtn.addEventListener('click', connect);
ui.flashBtn.addEventListener('click', flash);
ui.disconnectBtn.addEventListener('click', async () => {
  await cleanupConnection({ reset: true });
  renderDisconnected();
  clearError();
  if (state.manifest) {
    setText(ui.manifestStatus, `已获取 ${state.manifest.releases.length} 个发布版本`);
  }
});

ui.refreshBtn.addEventListener('click', async () => {
  if (state.busy) return;
  clearError();
  try {
    await loadManifest(true);
    if (state.connected && state.variant) {
      const match = pickImage(state.variant);
      if (match) renderImage(match.release, match.image, state.variant);
    }
  } catch (error) {
    showError(friendlyError(error));
  }
});

(async function init() {
  if (!('serial' in navigator)) {
    ui.browserBar.classList.add('bad');
    ui.browserBar.textContent = '当前浏览器不支持 Web Serial。请改用电脑版 Chrome 或 Edge；iOS Safari、Firefox、桌面 Safari 无法烧录。';
    ui.connectBtn.disabled = true;
  }
  try {
    await loadManifest();
  } catch (error) {
    showError(friendlyError(error));
  }
})();
