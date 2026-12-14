# Multi-sensor Data Acquisition & Communication System for Tunnel Monitoring

![License](https://img.shields.io/badge/license-MIT-green)
![MCU](https://img.shields.io/badge/MCU-STM32F103xB-blue)
![IDE](https://img.shields.io/badge/IDE-Keil%20MDK--ARM-orange)

[English](#english) | [中文](#中文)

---

## English

Firmware for a tunnel-monitoring sensor node built on **STM32F103 (Cortex-M3, 72 MHz)**.
The node integrates an **IM948 AHRS/INS module**, a **MAX31865 + PT100** high-precision
temperature channel and a **serial gamma radiation detector**, aggregates all readings and
reports them to a host (upper computer) over a binary frame protocol. It also provides
LED brightness control, DC motor control with timed auto-stop, and on-chip flash
parameter storage.

### Features

- **Attitude & displacement reporting** — IM948 module streams Euler angles (×100) and
  3-axis displacement (×1000, mm) at up to 10 Hz; forwarded to the host on new data
  (100 ms gating).
- **High-precision temperature** — MAX31865 (PT100, 3-wire, 430 Ω reference, 50 Hz
  filter) driven by a non-blocking three-state machine, reported every ~1 s.
- **Gamma count-rate acquisition** — periodic 1 s polling with RX-timeout watchdog,
  forwarded transparently to the host.
- **Environmental frames** — barometric temperature / pressure / height from the IM948,
  reported every 1 s.
- **Binary frame protocol** — `FF AA/AB | len | cmd | data | sum` with checksum
  validation, byte-gap re-synchronization and DMA TX on the host UART.
- **Host commands** — LED dimming, motor run (direction / speed / timed stop),
  16-byte parameter groups stored in flash (2 pages), and full transparent pass-through
  of IM948 configuration commands.
- **Geological attitude solver** — Euler-to-stratification conversion
  (strike / dip direction / dip angle) included in `geo_transform.c`.

### Hardware Architecture

| Peripheral | Configuration | Connected Device |
|------------|---------------|------------------|
| USART1 | 115200 baud | IM948 AHRS/INS module |
| USART2 | 9600 baud, DMA TX | Host (upper computer) |
| USART3 | 115200 baud | Gamma radiation detector |
| SPI2 | — | MAX31865 (PT100, 3-wire, CS = PB12) |
| TIM3 CH1 + PB5 | PWM | DC motor (speed + direction) |
| TIM2 CH1 | PWM | LED brightness |
| TIM1 | — | Pulse counter (reserved) |
| SPI1 | — | Reserved (SCL3300 / RM3100 CS pins defined) |

### Frame Protocol

```
| 0xFF | 0xAA(Host) / 0xAB(IM948) | len | cmd | data... | sum |
```
`len` counts `cmd + data` bytes; `sum` is the 8-bit additive checksum of
`len ... data` bytes.

Uplink frames:

| cmd | Size | Payload |
|-----|------|---------|
| 0x07 | 17 B | Attitude: Euler ×3 (int16 BE, ×100) + offset ×3 (int16 BE, ×1000 mm) |
| 0x09 | 9 B  | Gamma count-rate (uint32 BE) |
| 0x10 | 9 B  | Precise temperature (int32 BE, ×100 °C) |
| 0x11 | 11 B | Env: temp (int16, ×100) / pressure (int16, ×10 hPa) / height (int16 mm) |
| 0x33 | 7 B  | Flash-write acknowledgement |
| 0x35 / 0x37 | 21 B | Flash-read reply (16 B payload) |
| 0xAB | 6 B  | IM948 pass-through response |

Downlink commands (host → node):

| cmd | Function |
|-----|----------|
| 0x0B | LED brightness 0–100 |
| 0x0C | Motor: direction (0x01 CW / 0x10 CCW) + speed 0–100 + run time (4 ms/LSB) |
| 0x31 / 0x32 | Write 16-byte parameter group 1/2 to flash |
| 0x34 / 0x36 | Read parameter group 1/2 |
| 0xAB frames | Transparent IM948 command channel (Cmd_02 … Cmd_51) |

### Project Structure

```
├── Core/
│   ├── Inc/                  # CubeMX headers
│   └── Src/                  # main.c (init + scheduler + ISR dispatch), peripheral init
├── Drivers/                  # STM32F1xx HAL
├── MDK-ARM/
│   ├── work_11.uvprojx       # Keil project
│   └── code/                 # Application modules
│       ├── app_protocol.*    # Host protocol: framing, DMA TX, RX state machine, dispatch
│       ├── app_flash.*       # Flash parameter storage
│       ├── app_motor.*       # Motor / LED control
│       ├── app_temp.*        # MAX31865 application layer
│       ├── app_gamma.*       # Gamma application layer
│       ├── gamma.*           # Gamma detector driver
│       ├── max31865.*        # MAX31865 driver
│       ├── im948_CMD.*       # IM948 official serial library (V1.05)
│       ├── geo_transform.*   # Euler -> geological attitude solver
│       ├── bsp_usart.*       # UART BSP (printf redirect, IM948 TX)
│       └── headfile.h        # Aggregate header
└── work_11.ioc               # STM32CubeMX project
```

### Build & Flash

1. Open `MDK-ARM/work_11.uvprojx` in **Keil MDK-ARM** (ARM Compiler 5, C99).
2. Build (F7), then download via ST-Link / J-Link.
3. The CubeMX project `work_11.ioc` can be used to regenerate peripheral code;
   all user code lives inside `USER CODE` sections and `MDK-ARM/code/`.

---

## 中文

基于 **STM32F103（Cortex-M3，72 MHz）** 的隧道监测多传感器数据采集节点固件。
节点集成 **IM948 惯导模块**（姿态 + 空间位移）、**MAX31865 + PT100** 高精度温度通道、
**串口伽马射线探测器**，统一汇总后通过二进制帧协议上报上位机；同时支持 LED 调光、
直流电机控制（含定时自动停机）与片上 Flash 参数存储。

### 功能特性

- **姿态/位移上报**：IM948 输出欧拉角（×100）与三轴位移（×1000，mm），有新数据即上报（100 ms 节流）
- **高精度温度**：MAX31865（PT100、三线制、430 Ω 参考电阻、50 Hz 滤波），非阻塞三态状态机采集，约 1 s 周期上报
- **伽马计数率采集**：1 s 周期轮询 + 接收超时看门狗，结果透传上位机
- **环境数据帧**：IM948 气压温度/气压/高度，1 s 周期上报
- **二进制帧协议**：`FF AA/AB | len | cmd | data | sum`，带校验和验证、字节间隔断帧重同步、上位机串口 DMA 发送
- **主机命令**：LED 调光、电机运行（方向/速度/定时停机）、16 字节参数组 Flash 存储（2 页）、IM948 配置命令全透传
- **地质产状解算**：欧拉角 → 走向/倾向/倾角（`geo_transform.c`）

### 硬件架构

| 外设 | 配置 | 连接设备 |
|------|------|----------|
| USART1 | 115200 | IM948 惯导模块 |
| USART2 | 9600，DMA 发送 | 上位机 |
| USART3 | 115200 | 伽马射线探测器 |
| SPI2 | — | MAX31865（PT100、三线制、片选 PB12） |
| TIM3 CH1 + PB5 | PWM | 直流电机（调速 + 方向） |
| TIM2 CH1 | PWM | LED 调光 |
| TIM1 | — | 脉冲计数（预留） |
| SPI1 | — | 预留（已定义 SCL3300 / RM3100 片选引脚） |

### 通信协议

```
| 0xFF | 0xAA(主机) / 0xAB(IM948) | len | cmd | data... | sum |
```
`len` 为 `cmd + data` 字节数；`sum` 为从 `len` 到最后一个 `data` 字节的 8 位累加和。

上行帧：

| cmd | 长度 | 内容 |
|-----|------|------|
| 0x07 | 17 字节 | 姿态：欧拉角 ×3（int16 大端，×100）+ 位移 ×3（int16 大端，×1000 mm） |
| 0x09 | 9 字节  | 伽马计数率（uint32 大端） |
| 0x10 | 9 字节  | 精确温度（int32 大端，×100 ℃） |
| 0x11 | 11 字节 | 环境：温度（int16，×100）/ 气压（int16，×10 hPa）/ 高度（int16 mm） |
| 0x33 | 7 字节  | 写参数应答 |
| 0x35 / 0x37 | 21 字节 | 读参数返回（携带 16 字节数据） |
| 0xAB | 6 字节  | IM948 转发应答 |

下行命令（主机 → 节点）：

| cmd | 功能 |
|-----|------|
| 0x0B | LED 亮度 0~100 |
| 0x0C | 电机：方向（0x01 正转 / 0x10 反转）+ 速度 0~100 + 运行时长（4 ms/LSB） |
| 0x31 / 0x32 | 写 16 字节参数组 1/2 到 Flash |
| 0x34 / 0x36 | 读参数组 1/2 |
| 0xAB 帧 | IM948 命令透传通道（Cmd_02 … Cmd_51） |

### 编译与烧录

1. 使用 **Keil MDK-ARM**（ARM Compiler 5，已启用 C99）打开 `MDK-ARM/work_11.uvprojx`
2. 编译（F7）后通过 ST-Link / J-Link 下载
3. `work_11.ioc` 为 CubeMX 工程文件，可重新生成外设代码；用户代码全部位于
   `USER CODE` 区域及 `MDK-ARM/code/` 目录，重新生成不会丢失

## License

Released under the [MIT License](LICENSE).
