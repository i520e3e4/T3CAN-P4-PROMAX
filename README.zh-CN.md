# T3CAN-P4-PROMAX 专用固件

[English](README.md)

T3CAN-P4-PROMAX 是一块定制板的专用固件：板上有 ESP32-P4 主控、三路 CAN，以及模组内置的 ESP32-C6；一根 USB-C 同时负责供电、刷写和串口日志。固件通过 Wi-Fi 提供网页控制面板，并按车型选择标准三路或焕新 Model Y（Model Y L）profile。它不是通用 P4-CAN 固件，也不能刷到别的 P4 板上。

目前公开的是台架诊断镜像，按 P4 芯片修订版选 `prev3` 或 `postv3`（见[下载与刷写](#下载与刷写)）。带网页面板的主固件在本仓库中，暂未提供整机下载。

## 识别 X179 线束

板子只从 USB-C 取电。X179 线束只接六根 CAN 信号线，其他都不接。

先看 13/14 与 4/5 哪一对有端子，再按表选列；两对都有端子或都没有端子，说明线束与表不符，停下来核对。读孔位要正视线束插合面，不要看插线背面；图中颜色只用于区分通道，不是实际线色。以孔位为准，不要按年款猜。

![标准老 Y 的 X179 线束接 J2](docs/X179-Y.svg)

![焕新 Y（Model Y L）的 X179 线束接 J2](docs/X179-YL.svg)

来源：[Tesla X179 · Model Y SOP10](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-289/connector/x179/index.html) · [J2 · XY-HY2.0-7A21](https://item.szlcsc.com/datasheet/XY-HY2.0-7A21/20540873.html)。SOP10 只对应焕新示例。

| J2 引脚 | 标准老 Y（Standard） | 焕新 Y（Model Y L profile） | 通道 |
| --- | --- | --- | --- |
| 1 / 2 | 9 / 10 | 9 / 10 | CAN1：标准为 BODY，焕新为 VH |
| 3 / 4 | 13 / 14 | 4 / 5 | CAN2：标准为 CHASSIS，焕新为 BD（BODY） |
| 5 / 6 | 2 / 3 | 2 / 3 | CAN3：PARTY |
| 7 | — | — | GND 参考地，默认留空 |

每一对里，前一个孔是 H（P），后一个是 L（N）：9=H、10=L；13=H、14=L；4=H、5=L；2=H、3=L。焕新 Y 的 13/14 是空的。

- 用 13/14 与 4/5 的端子情况选列；看不准时停下来，不要带电改针，也不要按年款硬猜。
- 接线前逐孔用万用表核对。看错孔位或改针，可能把 X179 的 +12V 或地落到 CAN 脚上。
- 本表按线束图和固件 profile 整理，尚未实车验证。

V3.2 FINAL 的 J2 是 `XY-HY2.0-7A21`：7 针、2.0 mm 间距、弯插带锁扣，方形焊盘是 1 脚。顺序是 CAN1H、CAN1L、CAN2H、CAN2L、CAN3H、CAN3L，7 脚是 GND 参考地。只接 1–6 这六根信号线；7 脚默认留空；X179 的 1 脚在老款图里是 +12V、在焕新图里未占用，两种都不接；20 脚（GND）也不接。

> **旧 R16 板是另一回事。** R16 用的是 8 针 `J_CAN`（1–6 为三组 CAN H/L，7 为 GND，8 为 `LV_RAW`）。那个接口已经是历史，它的针号、线束和取电方式都不适用于 V3.2 FINAL 的 `J2`，两者不能混用。

## 目标硬件

| 项目 | V3.2 FINAL |
| --- | --- |
| 模组 | Waveshare ESP32-P4-Module-32MB，SKU 32604，普通版，不带 `-U` |
| 无线 | 模组内置 ESP32-C6，2.4 GHz Wi-Fi，走模组内部 Hosted/SDIO |
| 存储 | 32 MB Flash，PSRAM 已启用 |
| CAN | 3 × TJA1051T/3，5V 供电，3.3V 逻辑 |
| 供电 | 仅 USB-C 5V；无车端 12V 输入，无双源切换 |
| PCB | 4 层，82 × 42 mm |
| 线束座 | J2，XY-HY2.0-7A21，7 针 2.0 mm，方形焊盘为 1 脚 |

| 通道 | P4 TX / RX | U0 焊盘 | 收发器 | 标准三路 | Model Y L |
| --- | --- | --- | --- | --- | --- |
| CAN1 | GPIO20 / GPIO21 | 29 / 30 | U2 | BODY | VH（VEHICLE） |
| CAN2 | GPIO22 / GPIO23 | 31 / 32 | U3 | CHASSIS | BODY |
| CAN3 | GPIO26 / GPIO27 | 53 / 54 | U4 | PARTY | PARTY |

GPIO 编号不是 U0 焊盘号（U0 Pad 31 是 GPIO22）。通道对应哪条总线随车型 profile 变化，不要把 BODY 或 CHASSIS 当成某个物理通道的固定名字。引脚、电源和首板检查见 [T3CAN-P4-PROMAX-HARDWARE.md](T3CAN-P4-PROMAX-HARDWARE.md)。

## 固件与网页面板

- 三路独立 TWAI，按启用的功能选择只监听或发送。
- 网页面板：连板子的 Wi-Fi（`P4-CAN`），打开 `192.168.4.1` 或 `100.100.1.1`。可看总线状态、诊断、CAN GPIO 映射、MCU 温度和运行时间，并修改设置。
- Wi-Fi AP + STA 中继，带 DNS 转发和 NAPT。上行热点如果也用 `192.168.4.0/24`，面板会提示子网冲突，不会悄悄把 AP 弄断。
- TLSSC 防重启（`0x331`）：NVS 缓存帧，开机后 60 秒 / 10 Hz / 600 帧重放；车辆 `0x331` 一恢复就立即让位。该路由只在标准 profile 开放，Model Y L 下相关开关保持置灰。
- 灯光（`lighting/`）：鸣笛闪远光、AP 远光、爆闪、动态刹车灯、后雾灯试点、倒车后雾辅助。轻点喇叭闪两下；按住则持续爆闪，松开后补一帧释放，并有 600 ms 输入超时保护。有拨杆用 `0x249`，无拨杆回退 `0x3E9`，`0x331` 生效时立即让位。
- 自动转向灯 / NAG 抑制、R79 召唤时序、SmartShift（Beta）、电池预热（Beta）、持续 AP、服务模式、FSD 可视化、S3XY BLE 按键、PSRAM 抓包导出 CSV。
- V3.2 FINAL 板增加 GPIO28 状态灯（心跳 / CAN 活动）。

面板截图（离线截取，标准 profile；板子未连接，数值是默认值或占位值）：

<p align="center">
  <img src="docs/images/firmware-wireless-zh-CN.png" alt="中文固件离线截图：无线连接" width="340" />
  <img src="docs/images/firmware-diagnostics-zh-CN.png" alt="中文固件离线截图：诊断" width="340" />
</p>

部分功能仍是实验性质，开启前先看 [CHANGELOG.md](CHANGELOG.md) 和 [VALIDATION.md](VALIDATION.md)。

## 下载与刷写

> **只支持 T3CAN-P4-PROMAX 这一块板：** Waveshare ESP32-P4-Module-32MB（SKU 32604）、内置 ESP32-C6、32 MB Flash、PSRAM 已启用、分区 `app5M_fat24M_32MB`。不要刷 C5、`-U`、16 MB 或其他 P4 板的镜像。

[台架诊断预发行版 `bench-v0.1.0`](https://github.com/i520e3e4/T3CAN-P4-PROMAX/releases/tag/bench-v0.1.0) 提供两个 USB 完整镜像，均使用 Arduino-ESP32 Core `3.3.12`，带 USB 串口诊断、C6 无线检查和三路 CAN 只监听。两份镜像都已编译，尚未上板验证；不含网页面板和 OTA。上面的截图是主固件的预览。

### 浏览器一键烧录（免安装）

用电脑版 Chrome 或 Edge 打开 <https://flash.686423.xyz>。页面通过 USB Web Serial 读取 P4 芯片修订版和 Flash 容量，自动从最新 GitHub Release 中选择对应的 `prev3` 或 `postv3` 镜像，校验 SHA-256 后以压缩方式写入完整 32 MB 镜像。以下情况页面会停止烧录：芯片不是 ESP32-P4、Flash 不是 32 MB、启用了 Secure Boot 或 Secure Download、校验值不匹配。新固件发布后页面会自动读取，无需改网页。Firefox、Safari 和手机浏览器不支持 Web Serial。

网页烧录和手动 esptool 写入的是同一份发布资产。镜像是从 `0x0` 开始的整片合并镜像，会一并覆盖 NVS 分区，从而清掉旧固件可能保存的 `p4gpio/map` GPIO 映射。

### 烧录前选择 P4 芯片版本

**网页烧录会自动识别并选择镜像；手动烧录时，工具不会替你在两个 `.bin` 文件之间选版本。** 用 USB-C 数据线连接板子，先用 esptool 5.x 读取实际芯片修订版和 Flash 容量（此命令不写入 Flash）：

```powershell
esptool --chip esp32p4 --port COMx flash-id
```

将 `COMx` 换成实际串口号。查看输出中的 `Chip type`、`revision` 和 `Detected flash size`。确认是 ESP32-P4 且 Flash 为 32 MB，再按下表选择：

| 实物 P4 修订版 | Arduino-ESP32 3.3.12 的 `ChipVariant` | Releases 台架镜像 |
| --- | --- | --- |
| 低于 `v3.00`，如 `v1.x`、`v2.x` | `prev3` | `T3CANBench-C6-prev3-FULLFLASH.merged.bin` |
| `v3.00` 及以上，如 `v3.2` | `postv3` | `T3CANBench-C6-postv3-FULLFLASH.merged.bin` |

以检测到的 P4 芯片修订版选镜像。两份台架镜像均为 USB 完整镜像，不能通过网页 OTA 上传。发行页提供 SHA-256 校验文件。

**刷错可能出现无法启动、反复重启或外设工作异常。** 两种构建使用不同的底层芯片配置和默认 CPU 频率；即使烧录进度到 100%，也不代表镜像匹配。如果烧错，保持车辆线束断开，让板子进入 P4 ROM 下载模式，再通过 USB 使用正确修订版的完整镜像恢复。读不到修订版或容量时，先不要猜选、不要强刷。

## 安全注意事项

> [!CAUTION]
> 1. **只在封闭场地测试**：修改或注入 CAN 帧会影响灯光、辅助驾驶/召唤提示、换挡和动力行为。不要在公共道路测试未验证的配置，也不要开爆闪、远光或后雾灯功能；始终遵守当地交通法规。
> 2. **接线和刷写**：只按上面的 V3.2 FINAL `J2` 针序接线。旧 R16 的 8 针 `J_CAN` 不能混用。线束对不上就停；看错孔位或改针，就可能把 +12V 或地送进 CAN 收发器。只刷本板的 C6 镜像；C5、`-U`、16 MB 或其他板镜像可能导致无法启动或 CAN 走错脚。改线或改 GPIO 前断开车辆和 USB 电源。
> 3. **无保修 / 无关联**：按 **GPL-3.0-or-later** 以“现状”提供（见 [LICENSE](LICENSE) 和 [THIRD_PARTY.md](THIRD_PARTY.md)）。本项目与 Tesla, Inc. 无关联，也未获其认可。车辆安全、保修、保险和法规合规风险由使用者自行承担。
