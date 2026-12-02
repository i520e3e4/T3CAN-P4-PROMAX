# T3CAN-P4-PROMAX 专用固件

本仓库是 `P4can-universal-noreboot-plus 3.35.3.8` 针对 T3CAN-P4-PROMAX 定制 PCB 的专项适配版本。

## 目标硬件

```text
模组：Waveshare ESP32-P4-Module-32MB
SKU：32604
版本：普通版，不带 -U
无线协处理器：模组内置 ESP32-C6
Flash：32 MB
PSRAM：已启用
收发器：3 × TJA1051T/3
```

不支持：ESP32-P4-Module-32MB-U、ESP32-C5、16 MB Flash、MCP2515、Flipper Zero 或其他 P4 板型。

## PCB 引脚定义

```text
CAN1 / BODY     TX GPIO20  RX GPIO21
CAN2 / CHASSIS  TX GPIO22  RX GPIO23
CAN3 / PARTY    TX GPIO26  RX GPIO27
```

对应 U0 模组焊盘：

```text
CAN1：U0 Pad 29/30 = GPIO20/21
CAN2：U0 Pad 31/32 = GPIO22/23
CAN3：U0 Pad 53/54 = GPIO26/27
```

GPIO 编号不是 U0 物理脚号。例如 U0 Pad 31 是 GPIO22，U0 Pad 32 是 GPIO23。证据链见 [`T3CAN-P4-PROMAX-VERIFICATION.md`](T3CAN-P4-PROMAX-VERIFICATION.md)。

## P4 与 C6 内部链路

P4 和 C6 已集成在同一个模组内，Hosted/SDIO 不需要在外部 PCB 上重新布线：

```text
CLK GPIO18   CMD GPIO19
D0 GPIO14    D1 GPIO15    D2 GPIO16    D3 GPIO17
RESET GPIO54
```

这些 GPIO 不是外部 CAN 引脚。普通版模组的 C6 射频信号从 U0 Pad 2 `LNA_OUT` 进入 PCB 天线匹配网络。

## J_CAN 与 X179 接线

| PCB J_CAN | 总线 | X179 车辆侧 | 信号 |
|---:|---|---:|---|
| 1 | CAN1 / BODY | 9 | Body CAN_H |
| 2 | CAN1 / BODY | 10 | Body CAN_L |
| 3 | CAN2 / CHASSIS | 13 | Chassis CAN_H |
| 4 | CAN2 / CHASSIS | 14 | Chassis CAN_L |
| 5 | CAN3 / PARTY | 2 | Party CAN_H |
| 6 | CAN3 / PARTY | 3 | Party CAN_L |
| 7 | GND 参考地（可选） | 20 | 仅供明确需求的实验接线 |
| 8 | LV_RAW 低压输入（可选） | 1 | 不建议接车辆 12V |

接线图：[`docs/T3CAN-P4-PROMAX-X179-WIRING.svg`](docs/T3CAN-P4-PROMAX-X179-WIRING.svg)

J_CAN 7/8 是可选的地和低压输入路径，不是 CAN 信号。**不建议通过车辆 12V 取电**，可能造成空调或车身供电系统损坏，并产生不可预知风险。本 PCB 按设计通过 USB-C 5V 供电。只有在完整核对 PCB 电源路径、保险和防反接保护后，才可由具备资质的人员进行封闭台架实验；默认不要接。

## 控制面板预览

下图来自中文版固件内嵌的「无线连接」和「诊断」页面。截图时未连接板子，界面显示「已断开」；温度、运行时间等没有实测数据，其他状态也可能只是界面的默认值。

<p align="center">
  <img src="docs/images/firmware-wireless-zh-CN.png" alt="中文固件离线截图：无线连接" width="340" />
  <img src="docs/images/firmware-diagnostics-zh-CN.png" alt="中文固件离线截图：诊断" width="340" />
</p>

## 编译与刷写

环境要求：Arduino CLI、Arduino-ESP32 3.3.12、Python 3。

```text
FlashSize=32M
Partition=app5M_fat24M_32MB
PSRAM=enabled
USB=hwcdc
CDC on boot=enabled
Hosted=C6
```

```powershell
cd T3CAN-P4-PROMAX
powershell -NoProfile -ExecutionPolicy Bypass -File .\Compile-T3CAN-P4-PROMAX-C6.ps1
```

### 烧录前选择 P4 芯片版本

**烧录工具可以识别芯片，但不会替你在两个 `.bin` 文件之间选版本。** 用 USB-C 数据线连接板子，先用 esptool 5.x 读取实际芯片修订版和 Flash 容量（此命令不写入 Flash）：

```powershell
esptool --chip esp32p4 --port COMx flash-id
```

将 `COMx` 换成实际串口号。查看输出中的 `Chip type`、`revision` 和 `Detected flash size`。确认是 ESP32-P4 且 Flash 为 32 MB，再按下表选择：

| 实物 P4 修订版 | Arduino-ESP32 3.3.12 的 `ChipVariant` | 本项目文件名后缀 |
| --- | --- | --- |
| 低于 `v3.00`，如 `v1.x`、`v2.x` | `prev3` | `REV1.X`（历史命名，也包含低于 `v3.00` 的其他修订版） |
| `v3.00` 及以上，如 `v3.2` | `postv3` | `REV3.X` |

`REV1.X` / `REV3.X` 指的是 P4 芯片修订版，不是 PCB 版本，也不是固件版本号。只知道模组是 `ESP32-P4-Module-32MB` 还不足以选定镜像。专用脚本默认构建 `postv3`，需要 `prev3` 时加 `-IncludePrev3`，会同时构建两种修订版。

首次 USB 烧录选对应修订版的 **`C6.zh-CN.FULLFLASH`** 镜像。`OTA` 包仅用于已有匹配分区表的设备，更新时仍须选择相同芯片变体。

**刷错可能出现无法启动、反复重启或外设工作异常。** 两种构建使用不同的底层芯片配置和默认 CPU 频率；即使烧录进度到 100%，也不代表镜像匹配。如果烧错，保持车辆线束断开，让板子进入 P4 ROM 下载模式，再通过 USB 使用正确修订版的完整镜像恢复。读不到修订版或容量时，先不要猜选、不要强刷。

## 首次测试

1. 断电检查 5V-GND、3V3-GND 是否短路；
2. 检查 U0 Pad 31 → U2 TXD、U0 Pad 32 → U2 RXD；
3. 检查 CAN2 没有误接 GPIO50/49；
4. 确认 TJA1051 的 VCC=5V、VIO=3.3V、S=GND；
5. 确认 120Ω 终端电阻按设计保持 DNP；
6. 不连接车辆，先通过 USB 刷写并查看启动日志；
7. 确认日志显示 CAN1/2/3 为 20/21、22/23、26/27；
8. 使用独立 CAN 台架逐路验证；
9. 再验证 C6 Wi-Fi/BLE 和 Dashboard。

## 二次开发来源

本项目基于 [`VictorHall6055/P4can-universal-noreboot-plus`](https://github.com/VictorHall6055/P4can-universal-noreboot-plus) 二次开发，针对 T3CAN-P4-PROMAX PCB 做了模组、C6 Hosted、三路 CAN GPIO 和 X179 接线适配。感谢该项目及其贡献者，并感谢其上游 `CARyanChan/P4can-universal-noreboot`、`06066060606060/P4can-universal-unlock`、`baicyber/P4can-No-Reboot` 与 `kl79613/P4Can-automatic-shifting` 的代码和研究工作。

## 安全注意事项

- 不要把 C5、-U、16 MB 或其他 P4 板固件刷入本板；
- 不建议从车辆 12V 取电；
- 刷写和改线前断开车辆与外部 CAN 总线；
- 首次测试不要连接真实车辆；
- CAN 注入可能影响灯光、制动提示、换挡、辅助驾驶和车身控制；
- 未验证功能只能在封闭场地使用；
- 不要将 CAN GPIO 改成与 PCB 不一致的引脚。
