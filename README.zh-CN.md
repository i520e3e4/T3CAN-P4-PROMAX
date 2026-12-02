# T3CAN-P4-PROMAX 专用固件

本仓库是 `P4can-universal-noreboot-plus 3.35.3.8` 针对 **T3CAN-P4-PROMAX 定制 PCB 集成板**的专项适配版本。

## 目标硬件（必须匹配）

本项目只支持：

```text
模组：Waveshare ESP32-P4-Module-32MB
SKU：32604
版本：普通版，不带 -U，不是 SKU 35058
无线协处理器：模组内置 ESP32-C6
Flash：32 MB
PSRAM：已启用
CAN：3 路 ESP32-P4 原生 TWAI
收发器：3 × TJA1051T/3
```

不支持以下硬件：

- `ESP32-P4-Module-32MB-U`（SKU 35058）；
- ESP32-C5 伴侣芯片；
- 16 MB Flash 板；
- MCP2515/MCP2518 外置 CAN 控制器；
- Flipper Zero CAN 扩展板。

## 已核对的 PCB 引脚

```text
CAN1 / BODY     TX GPIO20  RX GPIO21
CAN2 / CHASSIS  TX GPIO22  RX GPIO23
CAN3 / PARTY    TX GPIO26  RX GPIO27
```

对应模组焊盘为：

```text
CAN1：U0 Pad 29/30 = GPIO20/21
CAN2：U0 Pad 31/32 = GPIO22/23
CAN3：U0 Pad 53/54 = GPIO26/27
```

这里的 GPIO 编号不是 U0 的物理脚号。例如：

```text
U0 Pad 31 = GPIO22
U0 Pad 32 = GPIO23
```

PCB 网表、板级复核记录、Waveshare 官方引脚表和源码定义的证据链见：

[`T3CAN-P4-PROMAX-VERIFICATION.md`](T3CAN-P4-PROMAX-VERIFICATION.md)

## P4 与 C6 的内部链路

P4 和 C6 已经集成在同一个 Waveshare 模组内，Hosted/SDIO 连接不需要在外部 PCB 上重新布线。固件仍需保留这些内部通信定义：

```text
CLK   GPIO18
CMD   GPIO19
D0    GPIO14
D1    GPIO15
D2    GPIO16
D3    GPIO17
RESET GPIO54
```

这些 GPIO 不是外部 CAN 引脚，也不能拿来接 TJA1051。

普通版模组的 C6 射频信号从 U0 Pad 2 `LNA_OUT` 进入 PCB 的天线匹配/天线网络。不要按带 IPEX 天线座的 `-U` 版本理解本板。

## 功能范围

本适配版保留上游功能，包括：

- TLSSC `0x331` 防重启；
- 三路原生 TWAI；
- CAN 抓包和诊断；
- Web Dashboard；
- Wi-Fi AP/STA/NAPT 中继；
- ESP32-C6 2.4 GHz Wi-Fi 6；
- S3XY BLE；
- Lighting；
- SmartShift（Beta）；
- Battery Preheat（Beta）；
- Continuous AP；
- Service Mode；
- FSD Visualization；
- R79/Summon 相关逻辑。

部分功能依赖车型、Tesla 软件版本和实际 CAN 总线布局，界面存在不代表车辆一定执行。未经验证的灯光、换挡、辅助驾驶和注入功能只能在封闭环境逐项测试。

## X179 接线

PCB 的 `J_CAN` 与车辆 X179 的一一对应关系如下：

| PCB J_CAN | 总线 | X179 车辆侧 | 信号 |
|---:|---|---:|---|
| 1 | CAN1 / BODY | 9 | Body CAN_H |
| 2 | CAN1 / BODY | 10 | Body CAN_L |
| 3 | CAN2 / CHASSIS | 13 | Chassis CAN_H |
| 4 | CAN2 / CHASSIS | 14 | Chassis CAN_L |
| 5 | CAN3 / PARTY | 2 | Party CAN_H |
| 6 | CAN3 / PARTY | 3 | Party CAN_L |

可视化接线图：[`docs/T3CAN-P4-PROMAX-X179-WIRING.svg`](docs/T3CAN-P4-PROMAX-X179-WIRING.svg)

X179 的 Pin 1 是车辆 `+12V`，Pin 20 是车辆 `GND`，**都不要接入 PCB 的 J_CAN**。本 PCB 按设计通过 USB-C 5V 供电。接线时按 X179 的 Vehicle Side 方向阅读，换线前断开车辆和 PCB 电源。

## 编译

环境要求：

```text
Arduino CLI
Arduino-ESP32 3.3.12
Python 3
ChipVariant：按实际 P4 芯片版本选择，默认 postv3
FlashSize：32M
Partition：app5M_fat24M_32MB
PSRAM：enabled
USB：hwcdc
CDC on boot：enabled
Hosted：C6
```

只使用本板专用 C6 构建入口：

```powershell
cd T3CAN-P4-PROMAX
powershell -NoProfile -ExecutionPolicy Bypass -File .\Compile-T3CAN-P4-PROMAX-C6.ps1
```

第一次 USB 刷写使用：

```text
*.C6.*.FULLFLASH.REV3.X.merged.bin
```

已经运行匹配分区表的设备，后续应用更新才使用：

```text
*.C6.*.OTA.REV3.X.bin
```

## 首次上电和测试顺序

1. 断电检查 5V-GND、3V3-GND 是否短路；
2. 检查 U0 Pad 31 → U2 TXD、U0 Pad 32 → U2 RXD；
3. 检查 CAN2 没有误接 GPIO50/49；
4. 确认 TJA1051 的 VCC=5V、VIO=3.3V、S=GND；
5. 确认 120Ω 终端电阻按设计保持 DNP；
6. 不连接车辆，先通过 USB 刷写并查看启动日志；
7. 确认日志显示 CAN1/2/3 为 20/21、22/23、26/27；
8. 使用独立 CAN 台架逐路验证；
9. 再验证 C6 Wi-Fi/BLE 和 Dashboard；
10. 最后才逐项启用车辆相关主动功能。

设计文件核对不等于实物通电、无线或车辆验证。首件测试完成前，不应把固件视为已经在车辆上验证通过。

## 二次开发来源

本项目是基于 [`VictorHall6055/P4can-universal-noreboot-plus`](https://github.com/VictorHall6055/P4can-universal-noreboot-plus) 的二次开发，针对 T3CAN-P4-PROMAX PCB 做了模组、C6 Hosted、三路 CAN GPIO 和接线文档适配。感谢该项目及其贡献者，并感谢其上游 `CARyanChan/P4can-universal-noreboot`、`06066060606060/P4can-universal-unlock`、`baicyber/P4can-No-Reboot` 与 `kl79613/P4Can-automatic-shifting` 的代码和研究工作。

## 安全注意事项

- 不要把 C5、`-U`、16 MB 或其他 P4 板固件刷入本板；
- 刷写和改线前断开车辆与外部 CAN 总线；
- 首次测试不要连接真实车辆；
- CAN 注入可能影响灯光、制动提示、换挡、辅助驾驶和车身控制；
- 未验证功能只能在封闭场地使用；
- 不要将 CAN GPIO 动态设置改成与 PCB 不一致的引脚；
- 生产默认引脚是 GPIO20/21、22/23、26/27；
- 固件按 GPL-3.0-or-later 提供，与 Tesla 无关联。
