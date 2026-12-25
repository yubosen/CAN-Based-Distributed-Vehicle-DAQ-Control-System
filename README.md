# SmartDrive Cockpit — 基于 CAN 总线的多节点智能车载仪表与驾驶辅助系统

**CAN-Based Distributed Vehicle DAQ, Digital Cockpit & Driving Assistance System**

> 基于 STM32F407 + LVGL v8 + STM32F103 + FreeRTOS 构建的分布式车载智能仪表与数据采集控制系统，支持 500 kbit/s CAN 2.0B 多节点通信、OBD-II 诊断模拟、驾驶行为评分持久化及语音 AI 扩展接口。
>
> A distributed automotive digital cockpit, sensor DAQ, and driving assistance system built on STM32F407 (LVGL v8), STM32F103, and FreeRTOS over a 500 kbit/s CAN 2.0B bus, featuring OBD-II diagnostics, Flash-persisted driving score history, and a CAN voice-assistant protocol.

---

## 目录 / Table of Contents

- [系统架构 / System Architecture](#系统架构--system-architecture)
- [仓库结构 / Repository Structure](#仓库结构--repository-structure)
- [核心功能 / Key Features](#核心功能--key-features)
- [硬件配置 / Hardware Overview](#硬件配置--hardware-overview)
- [CAN 通信协议 / CAN Bus Protocol](#can-通信协议--can-bus-protocol)
- [构建与调试 / Build & Testing](#构建与调试--build--testing)

---

## 系统架构 / System Architecture

系统采用“一主两从、CAN 总线互联”的分布式架构（总线波特率 **500 kbit/s**，标准 11 位帧）：

The system uses a distributed **1-Master + 2-Slave** architecture interconnected over a **500 kbit/s** CAN 2.0B bus (standard 11-bit frames):

```text
+--------------------------------------------+
|   Master Node: STM32F407ZGT6 (gen_dashboard) |
|   FreeRTOS + LVGL v8 + 2.8" LCD + XPT2046  |
+---------------------+----------------------+
                      |  CAN Bus (500 kbit/s, 120 Ω termination)
        +-------------+----------------------------+
        |                                          |
+-------v-------------------------+   +------------v-----------------------+
| Slave 1: STM32F103C8T6 (F103_CAN)|   | Slave 2: ESP32-S3 (Voice AI Node) |
| MPU6050 / SHT30 / BMP280 / ADC  |   | Xiaozhi AI + INMP441 + MAX98357    |
| MG310 Encoder + PWM + LED/Buzzer|   | (External node; CAN 0x1D0 / 0x1D1) |
+---------------------------------+   +------------------------------------+
```

- **本仓库包含**：主控仪表节点固件（`gen_dashboard/`）、传感器采集与执行节点固件（`F103_CAN/`）、PCAN 上位机 OBD 模拟脚本及完整项目设计文档（`.docx`）。
- **Included in this repo**: Master dashboard firmware (`gen_dashboard/`), sensor DAQ & actuator slave firmware (`F103_CAN/`), PCAN ECU responder script, and the V1.0 design & test specification (`.docx`).

---

## 仓库结构 / Repository Structure

```text
.
├── gen_dashboard/            # STM32F407ZGT6 主控仪表节点 (Keil MDK-ARM / IAR EWARM)
│   ├── Core/                 # STM32CubeMX HAL 外设与 FreeRTOS 配置 (CAN/FSMC/TIM)
│   ├── lvgl/                 # LVGL v8 图形库源码
│   ├── lv_port/              # FSMC 8080 LCD 驱动、XPT2046 电阻触摸与调试串口移植
│   ├── ui/                   # 五页仪表界面、OBD/CAN 解析、驾驶评分 Flash 存储、自绘中文字库
│   ├── can_test/             # CAN 通信单元测试模块
│   └── pcan_responder.ps1    # PCAN-USB 上位机 OBD-II ECU 模拟应答脚本
├── F103_CAN/                 # STM32F103C8T6 采集与执行从节点 (CMake / STM32CubeMX)
│   ├── Core/Hardware/        # MPU6050、SHT30、OLED 等传感器外设驱动
│   ├── Core/Task/            # FreeRTOS 任务 (Task_Sensor / Task_can / Task_LED / App_Data)
│   └── CMakeLists.txt        # ARM GCC / STARM-Clang CMake 构建配置
└── 基于CAN总线的多节点智能车载仪表与驾驶辅助系统项目文档.docx  # 完整系统设计与测试文档 (V1.0)
```

---

## 核心功能 / Key Features

### 1. 主控仪表节点 (`gen_dashboard` — STM32F407ZGT6)
- **五页 LVGL v8 触控界面 / 5-Tab LVGL v8 Touch UI**（320×240 RGB565，支持四点触摸校准与 16px 自绘中文字库 `my_font_16`）：
  1. **仪表页 (Dashboard)**：车速、转速指针/数字显示、里程、水温与电压等实时数据。
  2. **驾驶分析页 (Driving Analysis)**：统计瞬时/平均车速、累计里程、急刹车与急加速次数，综合计算驾驶评分，并将最近 **10 次历史评分** 持久化至内部 Flash 以柱状图展示。
  3. **环境监测页 (Environment)**：实时展示座舱温度、湿度、大气压及双路电位器模拟量。
  4. **告警页 (Alarms)**：超速、高温、低压、高转速、故障码（DTC）、疲劳驾驶及急刹/急加速事件告警，联动下发 `0x1E0` 声光控制指令。
  5. **AI 语音助手页 (Xiaozhi AI)**：对话记录与快捷指令交互界面，预留与 ESP32-S3 语音节点的 CAN 双向通信协议。
- **OBD-II 诊断支持 / OBD-II Diagnostics**：周期轮询 `0x7DF` 并解析 `0x7E8` ECU 应答帧（支持转速、车速、冷却液温度、电瓶电压等标准 PID）。

### 2. 数据采集与执行从节点 (`F103_CAN` — STM32F103C8T6)
- **多传感器融合采集 / Multi-Sensor DAQ**：
  - `MPU6050`（I2C1）：六轴加速度/陀螺仪采样与急刹车、急加速事件阈值判定。
  - `SHT30`（I2C1）：座舱温度与相对湿度采集。
  - `BMP280`（I2C1）：大气压采集。
  - `MG310` 直流编码电机：`TIM2_CH1` 1 kHz PWM 调速 + `TIM3` 霍尔 A/B 相 4 倍频测速。
  - `RK097NS` ×2（ADC）：两路模拟电位器输入。
- **执行器控制 / Actuator Control**：接收主控 `0x1E0` 指令控制有源蜂鸣器、双色状态 LED 与电机 PWM 占空比，并在状态帧回传执行标志。

---

## 硬件配置 / Hardware Overview

| 节点 / Node | 主控芯片 / MCU | 核心外设 / Key Peripherals | 操作系统与框架 / RTOS & Stack |
| :--- | :--- | :--- | :--- |
| **主控节点 (Master)** | STM32F407ZGT6 (168 MHz) | 2.8" 320×240 FSMC LCD、XPT2046 SPI 触摸、CAN1 (PA11/PA12)、USART1 | FreeRTOS + LVGL v8 + STM32 HAL |
| **采集从节点 (Slave)** | STM32F103C8T6 (72 MHz) | CAN1 (PA11/PA12)、I2C1 (PB6/PB7)、TIM2 PWM、TIM3 编码器、ADC、蜂鸣器/LED | FreeRTOS (CMSIS-RTOS v2) + STM32 HAL |
| **语音 AI 节点 (External)** | ESP32-S3 N16R8 | INMP441 I2S 麦克风、MAX98357 I2S 功放、3370 扬声器、TWAI/CAN | 小智 AI 语音固件 (CAN 0x1D0/0x1D1) |

---

## CAN 通信协议 / CAN Bus Protocol

总线参数：**500 kbit/s**，标准 11 位标识符（Standard ID），两端接 120 Ω 终端电阻。

| 帧 ID / Frame ID | 方向 / Direction | 说明 / Description |
| :--- | :--- | :--- |
| `0x1F0` | 采集节点 → 主控节点 | 周期上送 8 字节数据帧（默认 100 ms）：`D0` 车速、`D1` 转速/10、`D2` 温度+40、`D3` 湿度、`D4` 气压/2、`D5..D6` 电位器 1/2、`D7` 状态与急刹/急加速标志位 |
| `0x1E0` | 主控节点 → 采集节点 | 2 字节控制帧 `[cmd, param]`：`0x01` LED1、`0x02` LED2、`0x03` 蜂鸣器、`0x04` 电机 PWM (0–100) |
| `0x7DF` / `0x7E8` | 主控节点 ↔ ECU / 上位机 | 标准 OBD-II Mode 01 诊断请求帧与应答帧 |
| `0x1D0` / `0x1D1` | 语音 AI 节点 ↔ 主控节点 | 语音唤醒/指令/UTF-8 文本上报（`0x1D0`）与 TTS 语音播报/停止下发（`0x1D1`） |

---

## 构建与调试 / Build & Testing

### `F103_CAN`（CMake / STM32CubeMX）
1. 安装 `arm-none-eabi-gcc`、CMake (>= 3.22) 与 Ninja。
2. 在 `F103_CAN/` 目录下使用预设构建：
   ```bash
   cmake --preset Debug
   cmake --build --preset Debug
   ```

### `gen_dashboard`（Keil MDK-ARM / IAR）
1. 使用 Keil uVision5 打开 `gen_dashboard/MDK-ARM/gen_dashboard.uvprojx`（或 IAR 打开 `gen_dashboard/EWARM/Project.eww`）编译并烧录至 STM32F407ZGT6 开发板。
2. 无实车或采集节点时，可配合 PCAN-USB 与 `gen_dashboard/pcan_responder.ps1` 在上位机模拟 OBD-II ECU 应答进行联调。

详细硬件接线、引脚分配与测试记录请参见根目录文档：[基于CAN总线的多节点智能车载仪表与驾驶辅助系统项目文档.docx](./基于CAN总线的多节点智能车载仪表与驾驶辅助系统项目文档.docx)。
