# HTV — 无线孔内电视 STM32 工程 / Wireless Borehole Camera Firmware

> 原始说明 Original note: `无线孔内电视STM32工程`（见 [README/README.txt](README/README.txt)）

## 中文说明

本目录是**无线孔内电视**探头端的 STM32 固件工程。主控为 **STM32F107RB（Cortex-M3）**，采用正点原子风格的 **STM32F10x 标准外设库**开发，并附带一套配套的 **Qt 上位机**工程（`qt/`）。

固件主循环周期执行：LED 任务、传感器命令任务（约每 10 ms）以及**深度任务**——通过正交编码器测量孔内电视探头的下放深度（圈数、脉冲数、方向），解析上位机下发的命令，经串口与上位机/无线模块通信，并对数据进行封包/解包处理。

### 硬件 / Hardware

| 项目 Item | 说明 Description |
|---|---|
| MCU | STM32F107RB（Cortex-M3） |
| 库 Library | STM32F10x 标准外设库 / StdPeriph_Driver |
| 深度测量 Depth | 正交编码器（圈数 / 脉冲数 / 方向） |
| 通信 Comm | UART（与上位机 / 无线模块交互命令与数据包） |
| 指示 Indicator | LED |
| 上位机 Host | Qt 工程（`qt/`） |

### 目录结构 / Project Structure

```
HTV/
├── LIBRARIES/                # 标准外设库：CMSIS + STM32F10x_StdPeriph_Driver
├── SYSTEM/                   # 系统级支持
├── USER/                     # 用户应用代码
│   ├── inc/                  #   头文件（includes.h, datastruct.h, macro.h ...）
│   └── src/                  #   源文件
│       ├── main.c            #   主循环：LED 任务 / 命令任务 / 深度任务
│       ├── bspinit.c         #   板级初始化
│       ├── cmdctrl.c         #   命令解析与控制
│       ├── encoderctrl.c     #   编码器 / 深度测量控制
│       ├── uartctrl.c        #   串口通信控制
│       ├── packoperate.c     #   数据包封包 / 解包
│       ├── ledctrl.c         #   LED 控制
│       ├── memerymanage.c    #   内存管理
│       └── global.c          #   全局配置与状态
├── PROJECT/                  # Keil MDK-ARM 工程（HTV.uvprojx）
├── qt/                       # Qt 上位机工程（HTV.pro）
├── README/                   # 原始说明（README.txt）
└── keilkilll.bat             # Keil 编译产物清理脚本
```

### 编译与烧录 / Build & Flash

1. 使用 **Keil MDK-ARM v5** 打开 [`PROJECT/HTV.uvprojx`](PROJECT/HTV.uvprojx)。
2. 选择目标 `HTV`，按 **F7** 编译。
3. 连接调试器（J-Link / ST-Link），按 **F8** 下载并运行。
4. 上位机：用 **Qt Creator** 打开 [`qt/HTV.pro`](qt/HTV.pro) 编译运行。

---

## English

This directory contains the STM32 firmware for the **wireless borehole camera** probe. The host MCU is **STM32F107RB (Cortex-M3)**, developed with the **STM32F10x standard peripheral library** in the 正点原子 (Alientek) style, and ships with a companion **Qt host application** (`qt/`).

The main loop runs periodically: an LED task, a sensor-command task (~every 10 ms), and a **depth task** — it measures the probe's descent depth via a quadrature encoder (cycles, pulse count, direction), parses commands from the host, communicates over UART with the host / wireless module, and packs/unpacks data packets.

### Hardware

| Item | Description |
|---|---|
| MCU | STM32F107RB (Cortex-M3) |
| Library | STM32F10x StdPeriph_Driver |
| Depth sensing | Quadrature encoder (cycles / pulses / direction) |
| Comm | UART (commands & data packets with host / wireless module) |
| Indicator | LED |
| Host | Qt project (`qt/`) |

### Project Structure

```
HTV/
├── LIBRARIES/                # StdPeriph libs: CMSIS + STM32F10x_StdPeriph_Driver
├── SYSTEM/                   # system-level support
├── USER/                     # user application code
│   ├── inc/                  #   headers (includes.h, datastruct.h, macro.h ...)
│   └── src/                  #   sources
│       ├── main.c            #   main loop: LED / command / depth tasks
│       ├── bspinit.c         #   board init
│       ├── cmdctrl.c         #   command parse & control
│       ├── encoderctrl.c     #   encoder / depth control
│       ├── uartctrl.c        #   UART control
│       ├── packoperate.c     #   packet pack / unpack
│       ├── ledctrl.c         #   LED control
│       ├── memerymanage.c    #   memory management
│       └── global.c          #   global config & state
├── PROJECT/                  # Keil MDK-ARM project (HTV.uvprojx)
├── qt/                       # Qt host application (HTV.pro)
├── README/                   # original note (README.txt)
└── keilkilll.bat             # Keil build-artifact cleaner script
```

### Build & Flash

1. Open [`PROJECT/HTV.uvprojx`](PROJECT/HTV.uvprojx) with **Keil MDK-ARM v5**.
2. Select target `HTV` and press **F7** to build.
3. Connect a debugger (J-Link / ST-Link) and press **F8** to download and run.
4. Host app: open [`qt/HTV.pro`](qt/HTV.pro) with **Qt Creator**, then build and run.

### License / 许可证

See [../LICENSE](../LICENSE) — MIT License.
