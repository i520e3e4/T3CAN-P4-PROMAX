# T3CAN-P4-PROMAX 硬件匹配核验

## 已核对结论

本仓库的出厂默认 CAN 定义与 T3CAN-P4-PROMAX PCB 工程一致：

```text
CAN1 / BODY     TX GPIO20  RX GPIO21
CAN2 / CHASSIS  TX GPIO22  RX GPIO23
CAN3 / PARTY    TX GPIO26  RX GPIO27
```

目标模组是 **Waveshare ESP32-P4-Module-32MB，SKU 32604，普通版，不带 `-U`**。不适用于 `ESP32-P4-Module-32MB-U`（SKU 35058）、ESP32-C5、16 MB Flash、MCP2515 或 Flipper Zero 硬件。

## 证据链

### Waveshare 官方引脚表

官方普通版资料：

<https://docs.waveshare.com/ESP32-P4-Module?variant=ESP32-P4-Module-32MB>

| U0 模组焊盘 | P4 信号 |
|---:|---|
| Pad 29 | GPIO20 |
| Pad 30 | GPIO21 |
| Pad 31 | GPIO22 |
| Pad 32 | GPIO23 |
| Pad 53 | GPIO26 |
| Pad 54 | GPIO27 |
| Pad 50 | GPIO24 / USB D− |
| Pad 51 | GPIO25 / USB D+ |
| Pad 62 | GPIO35 / BOOT |
| Pad 87 | ESP_EN / CHIP_PU |

普通版 Pad 2 是 `LNA_OUT`，连接到用户 PCB 的天线匹配/天线网络；不能按带 IPEX 的 `-U` 版本描述。

### PCB 工程文件

核对文件：

```text
D:\workspace\T3CAN-P4-Pro\lceda_project\T3CAN-P4-Pro.dsn
D:\workspace\T3CAN-P4-Pro\lceda_project\T3CAN-P4-Pro-v2.6-release-review.md
D:\workspace\T3CAN-P4-Pro\firmware\T3CAN_P4_Pro_Pinout_Reference.md
```

DSN 网表包含独立的 `CAN1_TX/RX`、`CAN2_TX/RX`、`CAN3_TX/RX` 网络；复核报告明确记录 U0 普通版、CAN2 GPIO22/23、三颗 TJA1051T/3 以及 U0 Pad 29/30、31/32、53/54 的映射。

首板打样以用户确认的 `mfg/v3.0-first-article/T3CAN-P4-Pro-v3.0-GH8-R16-首板光板.zip` 为准。ZIP 内 23 个条目通过 CRC 检查，ZIP 的 SHA-256 为 `52b101cd5b3c61b54b8b6d980f646bafa565d5ccb7817bd14d45b89f6b8b9557`。比对 R16 和 R15 的 `FlyingProbeTesting.json`，焊盘到网络的映射一致；制造文件有变化，不能由此推断布局或走线完全相同。

R16 的六条 CAN 数字网络分别连接 U0 Pad 29/30、31/32、53/54 与对应 U1/U2/U3 的 1 脚 TXD 和 4 脚 RXD；USB D−/D+ 对应 U0 Pad 50/51。J_CAN 1–6 为三组 CAN H/L，7 为 GND，8 为 `LV_RAW`，9/10 是接地固定焊片。

## 固件定义

`pin_config.h` 的默认定义为：

```cpp
#define CAN_BODY_TX 20
#define CAN_BODY_RX 21
#define CAN_CHASSIS_TX 22
#define CAN_CHASSIS_RX 23
#define CAN_PARTY_TX 26
#define CAN_PARTY_RX 27
```

P4 与模组内部 ESP32-C6 的 Hosted/SDIO 定义仍然保留：`CLK=18`、`CMD=19`、`D0..D3=14..17`、`RESET=54`。这些是模组内部连接，不是外部 CAN 接线。

主固件启动时会读取 NVS 的 `p4gpio/map`。没有记录时才采用上述默认值；已有自定义 GPIO 记录时，不能假设升级后自动切回默认值。独立台架诊断镜像使用固定引脚，不读取这份映射。

## 无板验证状态

- Arduino-ESP32 Core 3.3.12 下，独立台架诊断程序的 `prev3`、`postv3` 两个镜像已编译，实物未验证。
- 构建打包模拟测试通过。网页校验发现 Windows 检出时的 CRLF 会使 HTML 与内嵌 gzip 解压结果字节不一致；仓库已为两份参与嵌入的 HTML 指定 LF。单独排除换行差异后，现有完整网页测试仍会在扫描历史 `CHANGELOG.md` 时失败，因此不能视为全套测试通过。
- 仓库主固件和台架诊断程序是不同构建目标。台架镜像通过编译不能证明主固件通过编译或已完成硬件兼容验收。
- 在线烧录站 <https://flash.686423.xyz> 已部署为 Cloudflare Worker `t3can-flash`，自定义域 `flash.686423.xyz` 已从旧 Worker `freedom-flash` 切换过来。已验证：`/api/manifest` 能读取 `bench-v0.1.0` 的 `prev3`/`postv3` 条目并给出 SHA-256；经 Worker 下载的 32 MB `postv3` 镜像 SHA-256 与发布值一致；`Range` 请求返回 206；非法路径返回 400。浏览器端连接、修订版自动匹配和实际写入仍未在实物板上验证。
- 在线烧录站不依赖构建时写死版本：运行时读取 GitHub Releases（优先公共镜像，失败时回退 GitHub API），因此新固件发布后无需重新部署网页。上游不可用时会退回最近一次成功清单。

## 尚未由软件证明的首件项目

设计文件核对不等于实物通电验证。首件上电前仍应断电用万用表确认：

1. U0 Pad 31 → U2 TXD、U0 Pad 32 → U2 RXD；
2. CAN2 没有误接 GPIO50/49；
3. 三颗 TJA1051 的 VCC=5 V、VIO=3.3 V、S=GND；
4. 120 Ω 终端电阻是否按设计保持 DNP；
5. 普通版 Pad 2 的天线匹配网络完整。R16 飞针表中 `C_RF_SER` 串在 `ANT_50R` 与 `RF_FEED` 之间；若首件按旧配单留空，馈线会开路。较新的 `mfg/2026-12-02-仍需采购.csv` 已列出 10 pF（C76946）；光板包无法证明已贴装，匹配效果仍需首件测量。

首次应先用 USB 和独立 CAN 台架测试，不连接车辆。启动日志应打印 CAN1/2/3 为 `20/21`、`22/23`、`26/27`。在完成这些测试前，本项目的匹配结论表示“源码与设计文件一致”，不表示已完成实物或车辆验证。
