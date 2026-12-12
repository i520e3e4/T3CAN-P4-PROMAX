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

| 通道 | P4 TX | P4 RX | 模组焊盘 | 收发器 | J2 |
| --- | ---: | ---: | --- | --- | --- |
| CAN1 | GPIO20 | GPIO21 | U0 Pad 29 / 30 | U2 | 1H / 2L |
| CAN2 | GPIO22 | GPIO23 | U0 Pad 31 / 32 | U3 | 3H / 4L |
| CAN3 | GPIO26 | GPIO27 | U0 Pad 53 / 54 | U4 | 5H / 6L |

这里的 GPIO 编号不是 U0 的物理脚号。例如：

```text
U0 Pad 31 = ESP32-P4 GPIO22
U0 Pad 32 = ESP32-P4 GPIO23
```

因此不能把 `GPIO22/23` 理解为 U0 的第 22/23 脚。

CAN1/2/3 是物理通道，不是总线名。通道对应哪条总线由 X179 线束组（A/B/C）决定，不由通道号、年款或车型名决定；A/B/C 的孔位和角色见下文“J2 与 X179 线束”。固件源码里的 `CAN_BODY_*`、`CAN_CHASSIS_*` 宏沿用历史命名，只对应物理通道 CAN1、CAN2，不代表车辆的总线角色。`BODY`、`CHASSIS` 也不是固定焊在某个通道上的物理名字。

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

只接 1–6 这六根信号线。7 脚在板上是 GND，但默认不接车端；不要把它接到 X179-20，也不要借它从车辆取地。板子只从 USB-C 取电。

X179 是 20 孔连接器。本文所有变体都装 **7 个端子**：下表列出的六个 CAN 孔，加 20 脚（GND）。1 脚为空，**没有 +12V 定义**；未列出的孔均为空。转接线只走六根 CAN 信号；20 脚是 GND，但 J2 7 脚留空，不要自行把 20 脚接到 J2 7 脚。每对孔 H/L 顺序：9=H、10=L；13=H、14=L；4=H、5=L；2=H、3=L。J2 每对：1=H、2=L；3=H、4=L；5=H、6=L。

> **旧 R16 的 8 针 `J_CAN` 不能混用。** R16 的 1–6 是三组 CAN H/L，7 是 GND，8 是 `LV_RAW` 低压输入；V3.2 FINAL 改成了 7 针 `J2`，针号、功能和线束都不同。不要把 R16 的 8 针线束或接线表套到 V3.2 FINAL 上。

### 按 Tesla SOP 选线束组

先按车辆**工厂日期**查 Tesla 电气 SOP，不按年款，也不按“哪一对孔有端子”猜：

1. 从门框标签或 VIN 对应的 Tesla EPC 读出工厂和生产日期。
2. 打开 [Tesla Model Y Electrical Reference](https://service.tesla.com/docs/ModelY/ElectricalReference/)，按工厂和日期筛选，得到 SOP（SOP1–SOP11）。SOP 编号是文档代次，不是年款。
3. 用下表核对 X179 壳体/零件号和孔位。
4. 最后才选或改固件总线角色 profile。预设名只是软件标签，不代表车辆兼容；本表组合均未实车验证。

A/B/C 是本文的文档分组，不是 Tesla 车型或固件预设。B4–B7 是 B 组（SOP4–9）的四个子变体。BD/CH/VH/PARTY/BFT 是 Tesla 总线标签，不是固件 profile 名。

| 组 | Tesla SOP / 来源 | X179 壳体 / 零件号 | J2 1/2（CAN1） | J2 3/4（CAN2） | J2 5/6（CAN3） | 图 |
| --- | --- | --- | --- | --- | --- | --- |
| A | [SOP1–3 · prog-52](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-52/connector/x179/) | 1042620-02-A · Sumitomo 6098-5620 | X179 9/10 · **BD** | X179 13/14 · **CH** | X179 2/3 · **BFT 或 PARTY** | [X179-A.svg](docs/X179-A.svg) |
| B4 | [SOP4 · prog-196](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-196/connector/x179/) | 同 A 壳 | X179 9/10 · **VH** | X179 13/14 · **CH** | X179 2/3 · **PARTY** | [X179-B4.svg](docs/X179-B4.svg) |
| B5 | [SOP5 · prog-201](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-201/connector/x179/) | 1849225-03-A · KSE K30M31004 | X179 9/10 · **VH** | X179 13/14 · **CH** | X179 2/3 · **PARTY** | [X179-B5.svg](docs/X179-B5.svg) |
| B6 | [SOP6 · prog-202](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-202/connector/x179/) | 1849225-02-A · KSE K30M31003 | X179 9/10 · **VH** | X179 13/14 · **CH** | X179 2/3 · **PARTY** | [X179-B6.svg](docs/X179-B6.svg) |
| B7 | [SOP7–9 · prog-254](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-254/connector/x179/) | 1849225-03-B · KSE K30M31014 | X179 9/10 · **VH** | X179 13/14 · **CH** | X179 2/3 · **PARTY** | [X179-B7.svg](docs/X179-B7.svg) |
| C | [SOP10–11 · prog-289](https://service.tesla.com/docs/ModelY/ElectricalReference/prog-289/connector/x179/) | 同 B7 壳 | X179 9/10 · **VH** | X179 **4/5** · **BD** | X179 2/3 · **PARTY** | [X179-C.svg](docs/X179-C.svg) |

A 与 B 孔位相同、角色不同：9/10 在 A 是 BD，在 B 是 VH；2/3 在 A 是 BFT 或 PARTY，在 B 是 PARTY。B7 与 C 同壳、孔位不同：C 的 CAN2 从 13/14 移到 4/5。先对行，再对车。CAN1/2/3 是物理通道，单元格里的 BD/CH/VH/PARTY/BFT 才是总线角色。一行跨多个 SOP 时，点号后的链接是本文整理所用的 Tesla 连接器页；具体车辆请从索引打开对应 SOP。

<p align="center">
  <img src="docs/X179-A.svg" alt="X179-A：SOP1–3，1042620-02-A，9/10 BD，13/14 CH，2/3 BFT 或 PARTY" width="32%" />
  <img src="docs/X179-B7.svg" alt="X179-B7：SOP7–9，1849225-03-B，9/10 VH，13/14 CH，2/3 PARTY" width="32%" />
  <img src="docs/X179-C.svg" alt="X179-C：SOP10–11，同 B7 壳，9/10 VH，4/5 BD，2/3 PARTY" width="32%" />
</p>

三张主图：A（SOP1–3）、B7（SOP7–9）、C（SOP10–11）。上表即六图索引；B4、B5、B6 是 SOP4–6 的中间壳体。

- 接线前断开车辆和 USB 电源，逐孔用万用表核对；读孔位要正视线束插合面，不要看插线背面，图中颜色只用于区分通道，不是实际线色。不要带电改针，也不要试插。
- 线束应恰好有表中列的 7 个端子；如果 13/14 和 4/5 同时有端子，或孔位与所在 SOP 行不符，停下来核对，不要靠孔位数猜 profile。
- X179 20 脚是 GND，1 脚为空；J2 7 脚留空。看错孔位或改针，可能把 GND 或错误的总线送进 CAN 收发器。
- 本表按 Tesla 连接器页和线束图整理，尚未实车验证；装车前按实际车辆逐孔核对。

## 证据与边界

模组引脚和 Hosted/SDIO 的证据见 [T3CAN-P4-PROMAX-VERIFICATION.md](T3CAN-P4-PROMAX-VERIFICATION.md)。该文记录的是 R16 首板和模组引脚核验，其中的 BODY/CHASSIS 写法只是历史宏名，不代表 A/B/C 线束的总线角色；J2、V3.2 FINAL 的接线以本文为准。X179 的孔位和零件号以 Tesla Electrical Reference 对应 SOP 页为准；本文的 A/B/C 表是整理，不替代原厂页面。
