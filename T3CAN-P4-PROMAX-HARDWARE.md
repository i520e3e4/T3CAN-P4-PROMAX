# T3CAN-P4-PROMAX 硬件适配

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

| 物理总线 | ESP32-P4 TX | ESP32-P4 RX | 模组焊盘 | 收发器数字侧 |
|---|---:|---:|---|---|
| CAN1 / BODY | GPIO20 | GPIO21 | U0 Pad 29 / 30 | U1 TXD / RXD |
| CAN2 / CHASSIS | GPIO22 | GPIO23 | U0 Pad 31 / 32 | U2 TXD / RXD |
| CAN3 / PARTY | GPIO26 | GPIO27 | U0 Pad 53 / 54 | U3 TXD / RXD |

这里的 GPIO 编号不是 U0 的物理脚号。例如：

```text
U0 Pad 31 = ESP32-P4 GPIO22
U0 Pad 32 = ESP32-P4 GPIO23
```

因此不能把 `GPIO22/23` 理解为 U0 的第 22/23 脚。

## Hosted/SDIO 内部连接

| P4 GPIO | Hosted 信号 | 用途 |
|---:|---|---|
| GPIO18 | CLK | P4 ↔ 模组内 C6 |
| GPIO19 | CMD | P4 ↔ 模组内 C6 |
| GPIO14 | D0 | P4 ↔ 模组内 C6 |
| GPIO15 | D1 | P4 ↔ 模组内 C6 |
| GPIO16 | D2 | P4 ↔ 模组内 C6 |
| GPIO17 | D3 | P4 ↔ 模组内 C6 |
| GPIO54 | RESET | 模组内 C6 复位 |

这些 GPIO 不连接外部 CAN 收发器。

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

## X179 接线

完整指导图：[`docs/T3CAN-P4-PROMAX-X179-WIRING.svg`](docs/T3CAN-P4-PROMAX-X179-WIRING.svg)

| PCB J_CAN | 总线 | X179 车辆侧 | 信号 |
|---:|---|---:|---|
| 1 | CAN1 / BODY | 9 | Body CAN_H |
| 2 | CAN1 / BODY | 10 | Body CAN_L |
| 3 | CAN2 / CHASSIS | 13 | Chassis CAN_H |
| 4 | CAN2 / CHASSIS | 14 | Chassis CAN_L |
| 5 | CAN3 / PARTY | 2 | Party CAN_H |
| 6 | CAN3 / PARTY | 3 | Party CAN_L |

| 7 | GND 参考地（可选） | X179 Pin 20（GND） | 仅供有明确需求的实验接线 |
| 8 | LV_RAW 预留低压输入（可选） | X179 Pin 1（+12V） | 不建议接车辆 12V |

J_CAN 7/8 是可选的地和低压输入路径，并非 CAN 信号。即使自行改线尝试，也不建议从车辆线束取 12V：可能损坏空调/车身供电相关系统，并产生不可预知风险。T3CAN-P4-PROMAX 按本板设计通过 USB-C 5V 供电。X179 Pin 1 是车辆 `+12V`、Pin 20 是车辆 `GND`；只有在完整核对 PCB 电源路径、保险和防反接保护后，才可由具备资质的人员进行封闭台架实验。默认不要接。
