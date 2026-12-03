# webflash · 在线烧录站

<https://flash.686423.xyz> 的源码。Cloudflare Worker `t3can-flash` 提供页面、GitHub Releases 清单和固件下载代理，浏览器端使用 Web Serial + `esptool-js` 完成烧录。

## 工作方式

1. 页面启动时请求 `/api/manifest`。Worker 读取 `i520e3e4/T3CAN-P4-PROMAX` 的 Releases，筛出带 `prev3`/`postv3` 和 `merged`/`fullflash` 的 `.bin`，排除 C5、OTA、bootloader、分区表和校验文件，优先 C6。
2. Worker 把清单缓存 5 分钟；上游（ungh.cc 公共镜像，回退 GitHub API）都不可用时返回最近一次成功清单。设置 `GITHUB_TOKEN` 环境变量后优先使用 GitHub API 并提高配额。
3. 用户点击“连接并识别芯片”后，浏览器读取 P4 芯片修订版（`major*100+minor`）和 Flash 容量，`>= 300` 选 `postv3`，否则选 `prev3`。非 P4、非 32 MB、Secure Boot、Secure Download 都会中止。
4. 固件经 `/dl/<tag>/<asset>` 代理下载（无需 GitHub 的 CORS 头），浏览器校验 SHA-256 后用 `writeFlash` 以 `compress: true` 写入 `0x0`。完整 32 MB 镜像在线传输约 466 KB。

新固件发布后无需重新部署：页面每次打开都会读取最新 Release。

## 本地构建

```powershell
cd webflash
npm install
npm run build   # 生成 dist/worker.js，并将 HTML/CSS/JS 内联进 Worker
npm test        # 构建 + app.js 语法检查 + node:test
```

`src/generated-assets.js` 由 `build.mjs` 生成，`dist/` 和它都不入库。

## 部署

```powershell
cd webflash
npx wrangler deploy
```

`wrangler.jsonc` 已把 `flash.686423.xyz` 配为自定义域。旧 Worker `freedom-flash` 仍保留：如果新站需要回滚，把 `flash.686423.xyz` 的自定义域重新指回 `freedom-flash` 即可。

## 注意

- 参与内嵌的 `src/index.html` 和 `src/style.css` 已由仓库 `.gitattributes` 固定为 LF，避免 Windows 的 CRLF 改变内嵌字节。
- 修改 `src/index.html` 的 DOM id 时同步修改 `src/app.js`；`test/worker.test.mjs` 会检查两者是否一致。
- `esptool-js` 通过 jsDelivr 动态加载（版本固定在 `src/app.js` 的 `ESPTOOL_VERSION`），页面 CSP 已放行这两个 CDN。
