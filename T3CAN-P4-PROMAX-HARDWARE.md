# T3CAN-P4-PROMAX 硬件适配

本文对应 **V3.2 FINAL** 板（4 层，82 × 42 mm）。接线、连接器和总线角色以本文为准。旧 R16 首板资料只用于追溯，不能拿来接 V3.2 FINAL。

## 模组型号

本项目面向 **Waveshare ESP32-P4-Module-32MB**，SKU 32604。

这是普通版模组，**不是** `ESP32-P4-Module-32MB-U`（SKU 35058）。模组内部已经集成：

- ESP32-P4 主控；
- ESP32-C6 无线协处理器；
- 32 MB Flash；
- 32 MB PSRAM；
- P4 与 C6 之间的 Hosted/SDIO 内部连接。

P4 与 C6 的 Hosted/SDIO 信号不是外部 CAN 接线，已经在模组内部完成。固件仍需要保留正确的 Hosted GPIO 定义，才能访问模组内的 C6。

普通版模组的 C6 射频信号从 U0 Pad 2（`LNA_OUT`）进入用户 PCB 的天线匹配/天线网络。不要按带 `-U` 版本的 IPEX 天线座来描述或配置本板。

## 外部 CAN 接线

T3CAN-P4-PROMAX 的三个 CAN 收发器使用 ESP32-P4 原生 TWAI 控制器，固件默认引脚必须与 PCB 铜线一致：

| 通道 | P4 TX | P4 RX | 模组焊盘 | 收发器 | 标准三路 | Model Y L |
| --- | ---: | ---: | --- | --- | --- | --- |
| CAN1 | GPIO20 | GPIO21 | U0 Pad 29 / 30 | U2 | BODY | VH（VEHICLE） |
| CAN2 | GPIO22 | GPIO23 | U0 Pad 31 / 32 | U3 | CHASSIS | BODY |
| CAN3 | GPIO26 | GPIO27 | U0 Pad 53 / 54 | U4 | PARTY | PARTY |

这里的 GPIO 编号不是 U0 的物理脚号。例如：

```text
U0 Pad 31 = ESP32-P4 GPIO22
U0 Pad 32 = ESP32-P4 GPIO23
```

因此不能把 `GPIO22/23` 理解为 U0 的第 22/23 脚。

通道对应哪条总线由车型 profile 决定。标准三路是 BODY / CHASSIS / PARTY；焕新 Model Y 用 Model Y L profile，是 VH / BODY / PARTY。`BODY`、`CHASSIS` 不是固定焊在某个通道上的物理名字，写文档和排障时要说清“哪个 profile 下的哪条总线”。

固件源码里的 `CAN_BODY_*`、`CAN_CHASSIS_*` 宏沿用历史命名，只对应物理通道 CAN1、CAN2；实际总线角色仍由 profile 决定。

## Hosted/SDIO 内部连接

| P4 GPIO | Hosted 信号 | 用途 |
| ---: | --- | --- |
| GPIO18 | CLK | P4 ↔ 模组内 C6 |
| GPIO19 | CMD | P4 ↔ 模组内 C6 |
| GPIO14 | D0 | P4 ↔ 模组内 C6 |
| GPIO15 | D1 | P4 ↔ 模组内 C6 |
| GPIO16 | D2 | P4 ↔ 模组内 C6 |
| GPIO17 | D3 | P4 ↔ 模组内 C6 |
| GPIO54 | RESET | 模组内 C6 复位 |

这些 GPIO 不连接外部 CAN 收发器。

## 供电、指示与首板检查

- 单 USB-C 5V 供电、刷写和串口日志；没有车端 12V 输入，也没有双源切换。
- 5V 经 SY8089 降压到 3V3。三颗 TJA1051T/3 的 VCC 经 `R10`（0Ω）接 5V，VIO 接 3V3，`S` 接地。`R10` 可断开，用来单独隔离 CAN 供电。
- `LED4` 由 GPIO28 驱动，固件用它做心跳和 CAN 活动指示。
- 电源测试点：`TP1` GND、`TP2` VBUS、`TP3` 5V、`TP4` 3V3。
- 板上没有装 120Ω 终端；台架或线束需要时在外部加。
- 首板上电前断电检查：5V–GND、3V3–GND 不短路；三颗 TJA1051 的 VCC=5V、VIO=3.3V、S=GND；普通版 Pad 2 的天线匹配网络完整。
- 首测信号核对：CAN1 U0 Pad 29/30 → U2 TXD/RXD；CAN2 U0 Pad 31/32 → U3 TXD/RXD；CAN3 U0 Pad 53/54 → U4 TXD/RXD。
- 第一次只接 USB 和独立 CAN 台架，不接车。启动日志应显示 CAN1/2/3 为 `20/21`、`22/23`、`26/27`。
- 台架上逐路验证 CAN1/2/3 收发，再验证 C6 Wi-Fi/BLE 和网页面板。

## 构建约束

本板应使用：

```text
Hosted companion: ESP32-C6
Flash: 32M
PSRAM: enabled
Partition: app5M_fat24M_32MB
USB: hwcdc
CDC on boot: enabled
Arduino-ESP32: 3.3.12
```

不要为本板选择 C5 构建、16 MB 分区、MCP2515 构建或 Flipper Zero 构建。

## J2 与 X179 线束

V3.2 FINAL 的板端座是 `J2 = XY-HY2.0-7A21`（LCSC C19271364）：7 针、2.0 mm 间距、弯插、带自锁卡扣。方形焊盘是 1 脚，按 1→7 依次为：

| J2 | 网络 | 用途 |
| ---: | --- | --- |
| 1 | CAN1H | CAN1 高 |
| 2 | CAN1L | CAN1 低 |
| 3 | CAN2H | CAN2 高 |
| 4 | CAN2L | CAN2 低 |
| 5 | CAN3H | CAN3 高 |
| 6 | CAN3L | CAN3 低 |
| 7 | GND | 参考地，默认留空 |

只接 1–6 这六根信号线。7 脚在板上是 GND，但默认不接车端；不要用它替代 X179-20，也不要借它从车辆取地。X179 的 1 脚在老款图里是 +12V、在焕新图里未占用，两种都不接；20 脚（GND）也不接。板子只从 USB-C 取电。

> **旧 R16 的 8 针 `J_CAN` 不能混用。** R16 的 1–6 是三组 CAN H/L，7 是 GND，8 是 `LV_RAW` 低压输入；V3.2 FINAL 改成了 7 针 `J2`，针号、功能和线束都不同。不要把 R16 的 8 针线束或接线表套到 V3.2 FINAL 上。

### 线束孔位

先看 13/14 与 4/5 哪一对有端子，再按表选列；两对都有端子或都没有端子，说明线束与表不符，停下来核对。读孔位要正视线束插合面，不要看插线背面；图中颜色只用于区分通道，不是实际线色。以孔位为准，不要按年款猜。

| J2 | 标准老 Y（Standard） | 焕新 Y（Model Y L profile） | 通道 |
| --- | --- | --- | --- |
| 1 / 2 | 9 / 10 | 9 / 10 | CAN1：标准 BODY；焕新 VH |
| 3 / 4 | 13 / 14 | 4 / 5 | CAN2：标准 CHASSIS；焕新 BD（BODY） |
| 5 / 6 | 2 / 3 | 2 / 3 | CAN3：PARTY |
| 7 | — | — | GND 参考地，默认留空 |

每一对里，前一个孔是 H（P），后一个是 L（N）：9=H、10=L；13=H、14=L；4=H、5=L；2=H、3=L。焕新 Y 的 13/14 是空的。

接线图：[标准老 Y](docs/X179-Y.svg) · [焕新 Y](docs/X179-YL.svg)

- 用 13/14 与 4/5 的端子情况选列；看不准时停下来核对，不要试插或改针。
- 接线前逐孔用万用表核对。看错孔位或改针，就可能把 +12V 或地送进 CAN 收发器。
- 本表按线束图和固件 profile 整理，尚未实车验证；装车前按实际车辆逐孔核对。

## 证据与边界

模组引脚和 Hosted/SDIO 的证据见 [T3CAN-P4-PROMAX-VERIFICATION.md](T3CAN-P4-PROMAX-VERIFICATION.md)。该文记录的是 R16 首板和模组引脚核验，其中的 BODY/CHASSIS 写法只对应标准三路；J2、V3.2 FINAL 的接线以本文为准。
