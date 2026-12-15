# Tunnel Monitoring Firmware Suite / 隧道监测固件集

> 本仓库包含一套隧道/井下监测系统的两个相关嵌入式固件工程。
> This repository contains two related embedded firmware projects for a tunnel / downhole monitoring system.

## 工程总览 / Projects Overview

| 目录 Directory | 说明 Description | MCU |
|---|---|---|
| [`multi-sensor/`](multi-sensor) | 多传感器数据采集与通信系统（监测主板）/ Multi-sensor data acquisition & communication system (main board) | STM32F107 |
| [`HTV/`](HTV) | 无线孔内电视子系统 + Qt 上位机 / Wireless borehole camera subsystem + Qt host app | STM32F107RB |

两个工程同属一套监测系统：`multi-sensor` 负责多传感器（温度、gamma、电机/执行机构、Flash 存储等）的数据采集与通信；`HTV` 是孔内电视探头端固件，通过编码器测量探头下放深度，与上位机交互命令与数据包，并附带配套的 Qt 上位机工程。

Both projects belong to one monitoring system: `multi-sensor` handles data acquisition and communication from multiple sensors (temperature, gamma, actuator/ motor, Flash storage, etc.); `HTV` is the borehole-camera probe firmware that measures probe depth via an encoder, exchanges commands and data packets with the host, and ships with its companion Qt host application.

## 目录结构 / Repository Layout

```
.
├── multi-sensor/   # 多传感器采集通信主板固件 (STM32CubeMX 风格)
├── HTV/            # 无线孔内电视固件 + Qt 上位机 (正点原子标准库风格)
├── LICENSE         # MIT License
└── README.md       # 本文件
```

## 构建 / Build

每个子工程的编译方式请见其各自目录下的 README：

- `multi-sensor`：用 **Keil MDK-ARM** 打开 `multi-sensor/MDK-ARM/work_11.uvprojx`，按 F7 编译。
- `HTV`：用 **Keil MDK-ARM** 打开 `HTV/PROJECT/HTV.uvprojx`，按 F7 编译；上位机用 **Qt Creator** 打开 `HTV/qt/HTV.pro`。

See the README in each sub-directory for detailed build instructions.

## 许可证 / License

本仓库所有工程均基于 **MIT License** 开源，详见 [LICENSE](LICENSE)。

All projects in this repository are released under the **MIT License**. See [LICENSE](LICENSE).
