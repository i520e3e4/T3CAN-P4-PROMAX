# T3CAN-P4-PROMAX 硬件匹配核验

## 已核对结论

本仓库的活动 CAN 定义与 T3CAN-P4-PROMAX PCB 工程一致：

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

## 固件定义

`pin_config.h` 当前活动定义为：

```cpp
#define CAN_BODY_TX 20
#define CAN_BODY_RX 21
#define CAN_CHASSIS_TX 22
#define CAN_CHASSIS_RX 23
#define CAN_PARTY_TX 26
#define CAN_PARTY_RX 27
```

P4 与模组内部 ESP32-C6 的 Hosted/SDIO 定义仍然保留：`CLK=18`、`CMD=19`、`D0..D3=14..17`、`RESET=54`。这些是模组内部连接，不是外部 CAN 接线。

## 尚未由软件证明的首件项目

设计文件核对不等于实物通电验证。首件上电前仍应断电用万用表确认：

1. U0 Pad 31 → U2 TXD、U0 Pad 32 → U2 RXD；
2. CAN2 没有误接 GPIO50/49；
3. 三颗 TJA1051 的 VCC=5 V、VIO=3.3 V、S=GND；
4. 120 Ω 终端电阻是否按设计保持 DNP；
5. 普通版 Pad 2 的天线匹配网络完整。

首次应先用 USB 和独立 CAN 台架测试，不连接车辆。启动日志应打印 CAN1/2/3 为 `20/21`、`22/23`、`26/27`。在完成这些测试前，本项目的匹配结论表示“源码与设计文件一致”，不表示已完成实物或车辆验证。
