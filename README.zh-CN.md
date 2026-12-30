# Nulllab MMR-24G Arduino Lib

[English](README.md) | 简体中文

## 概述

**Nulllab MMR-24G Arduino Lib**（`nulllab_mmr24g`）是用于 **MMR-24G** 24GHz 毫米波雷达模块的 Arduino 库。主机侧通过 I2C 总线（默认地址 0x48）访问模块，模块在固定寄存器中提供运动/存在状态、目标距离与置信度，以及板载光照传感器读数；本库同时提供灵敏度与探测距离上下限的配置能力。

主要能力：

- 读取设备 ID、固件版本与模块名称；
- 复位模块、开启/关闭雷达；
- 配置运动与存在灵敏度（0~49）以及探测距离上下限（运动最大 1500 cm，存在最大 1000 cm）；
- 读取检测结果（`detected`、`status` 位掩码、`range_mm`、`range_confidence`）与光照值（0~1023）；
- 提供 `PopDetectedInfo()`、`PopLightSensorValue()` 一键刷新并读取的接口；
- 可配置 I2C 地址；
- 纯头文件 C++ 实现，无动态内存分配，基于 cyf（cyfney-cpp）构建。

**启动等待：** 上电后建议等待约 **10 秒**，待雷达稳定后再开始检测。随库示例在 `setup()` 中延时了 10 秒。

## 前置条件

### 硬件

- MMR-24G 24GHz 毫米波雷达模块；
- 任意支持 I2C 的 Arduino 兼容开发板。

### 接线

MMR-24G 模块通过 I2C 与主机连接，典型接法如下（以 UNO 为例）：

| MMR-24G 模块 | 主控板（UNO 示例）         |
| ---------- | ------------------- |
| VCC        | 3.3V 或 5V（以模块规格书为准） |
| GND        | GND                 |
| SDA        | A4                  |
| SCL        | A5                  |

> 请按模块规格书供电，并确认 I2C 电平与主控板匹配。其它板卡请参照各自的 I2C 引脚定义。模块默认 I2C 地址为 `0x48`，如地址被修改，可在构造 `Mmr24g` 对象时传入自定义地址。

## 安装

本库依赖 [cyfney-cpp](https://github.com/cyfney/cyfney-cpp-arduino)（cyf 基础库，版本不低于 5.3.0），请通过 Arduino 库管理器自行安装以下两个库：

1. 打开 Arduino IDE，依次进入 **工具 → 管理库**（Tools → Manage Libraries）；
2. 搜索 `cyfney-cpp`，安装 cyf 基础库；
3. 搜索 `nulllab_mmr24g`，安装本库；
4. 安装完成后，在工程中 `#include "nulllab_mmr24g.h"` 即可使用。

> 若使用 arduino-cli 或 PlatformIO，请分别安装 `cyfney-cpp` 与 `nulllab_mmr24g` 两个库后再编译。

## 示例

`examples/mmr24g/mmr24g.ino` 完成雷达初始化、参数配置，并每 100 ms 打印一次检测结果，建议从这里入手。可在 Arduino IDE 中通过 **文件 → 示例 → nulllab_mmr24g → mmr24g** 打开，或直接查看源码：[examples/mmr24g/mmr24g.ino](examples/mmr24g/mmr24g.ino)。

### 工作流程

- `setup()` 以 115200 bps 启动串口，并通过 `Wire.begin()` 初始化 I2C 总线；`Mmr24g` 对象使用全局 `Wire` 实例与默认地址 `0x48` 构造；打印 `device_id()` 与 `firmware_version()`，再调用 `SetRadarEnabled(true)` 开启雷达；
- `setup()` 将运动与存在灵敏度均设为 `4`、探测距离范围均设为 `0~500 cm`，回读生效值后延时 10 秒，打印 `start detecting...`；
- `loop()` 每 100 ms 调用 `PopDetectedInfo()` 与 `PopLightSensorValue()`，打印 `detected`、`status`、`range_mm`、`range_confidence` 与 `light_sensor_value`。

### 预期串口输出（115200 bps）

```text
00.00.00.000 I mmr24g.ino:20 setup] MMR-24G demo
00.00.00.001 I mmr24g.ino:21 setup] device id: 0x48
00.00.00.002 I mmr24g.ino:24 setup] firmware version: 1.0.0
00.00.00.010 I mmr24g.ino:35 setup] motion sensitivity: 4, min: 0cm, max: 500cm,
presence sensitivity: 4, min: 0cm, max: 500cm
00.00.10.011 I mmr24g.ino:43 setup] start detecting...
00.00.10.115 I mmr24g.ino:49 loop] detected=1, status=0x14, range_mm=1250, range_confidence=18, light_sensor_value=312
00.00.10.216 I mmr24g.ino:49 loop] detected=1, status=0x10, range_mm=1310, range_confidence=16, light_sensor_value=310
...
```

> 上述数值仅为示例，实际读数取决于模块与环境。日志格式（时间戳、级别、源码行号）来自 cyf 的日志模块。

## 配置与 API 说明

### I2C 地址

默认地址为 `0x48`。如模块地址被修改，可在构造时传入：

```cpp
nulllab::Mmr24g mmr24g(Wire, 0x49);  // 自定义 I2C 地址
```

### 测量与配置寄存器

| 功能            | 寄存器                      | 类型 / 单位       | 说明                      |
| ------------- | ------------------------ | ------------- | ----------------------- |
| 设备 ID         | `0x00`                   | `uint8_t`     | —                       |
| 主 / 次 / 补丁版本  | `0x01` / `0x02` / `0x03` | `uint8_t`     | `firmware_version()`    |
| 名称            | `0x04`                   | 8 字节          | 以 `\0` 结尾的字符串           |
| 复位            | `0x18`                   | 写 `1`         | `Reset()`               |
| 期望 / 生效雷达使能   | `0x19` / `0x1A`          | `uint8_t`     | `1` 开启，`0` 关闭           |
| 期望 / 生效运动灵敏度  | `0x1B` / `0x1C`          | `uint8_t`     | 0~49                    |
| 期望 / 生效存在灵敏度  | `0x1F` / `0x20`          | `uint8_t`     | 0~49                    |
| 期望 / 生效运动最小距离 | `0x22` / `0x24`          | `uint16_t`，cm | 最大 1500 cm              |
| 期望 / 生效运动最大距离 | `0x26` / `0x28`          | `uint16_t`，cm | 最大 1500 cm              |
| 期望 / 生效存在最小距离 | `0x32` / `0x34`          | `uint16_t`，cm | 最大 1000 cm              |
| 期望 / 生效存在最大距离 | `0x36` / `0x38`          | `uint16_t`，cm | 最大 1000 cm              |
| 刷新检测信息        | `0x3A`                   | 写 `1`         | 触发一次新检测                 |
| 检测到目标         | `0x3C`                   | `uint8_t`     | `0` 或 `1`               |
| 状态            | `0x3D`                   | `uint8_t`     | 位掩码：`0x04` 运动，`0x10` 存在 |
| 距离            | `0x3E`                   | `uint16_t`，mm | 小端序                     |
| 距离置信度         | `0x44`                   | `uint8_t`     | `>= 12` 视为可信            |
| 刷新光照值         | `0x46`                   | 写 `1`         | 触发一次光照采样                |
| 光照值           | `0x48`                   | `uint16_t`    | 0~1023                  |

`PopDetectedInfo()` 会先向 `0x3A` 写 `1` 触发刷新，再从 `0x3C` 连续读取 4 字节（`detected`、`status`、`range_mm` 低字节、`range_mm` 高字节），最后读取 `0x44` 的距离置信度；`PopLightSensorValue()` 先向 `0x46` 写 `1` 再读取 `0x48`。使用 `range_mm` 时，建议判断 `range_confidence >= Mmr24g::kReliableRangeConfidence`（12）。

### API

| API                                                                           | 说明                                      |
| ----------------------------------------------------------------------------- | --------------------------------------- |
| `Mmr24g(TwoWire& wire, uint8_t address = 0x48)`                               | 构造函数，指定 I2C 实例与设备地址                     |
| `device_id()`                                                                 | 读取设备 ID                                 |
| `firmware_version()`                                                          | 读取 3 字节固件版本，返回 `cyf::Array<uint8_t, 3>` |
| `Name()`                                                                      | 读取模块名称，返回 `String`（最多 8 字节）             |
| `Reset()`                                                                     | 复位模块                                    |
| `SetRadarEnabled(bool)` / `ActiveRadarEnabled()`                              | 开启/关闭雷达，或读取当前生效状态                       |
| `SetDesiredMotionSensitivity(uint8_t)` / `ActiveMotionSensitivity()`          | 设置/读取运动灵敏度（0~49）                        |
| `SetDesiredPresenceSensitivity(uint8_t)` / `ActivePresenceSensitivity()`      | 设置/读取存在灵敏度（0~49）                        |
| `SetDesiredMotionMinDistanceCm(uint16_t)` / `ActiveMotionMinDistanceCm()`     | 设置/读取运动最小距离，单位 cm                       |
| `SetDesiredMotionMaxDistanceCm(uint16_t)` / `ActiveMotionMaxDistanceCm()`     | 设置/读取运动最大距离，单位 cm                       |
| `SetDesiredPresenceMinDistanceCm(uint16_t)` / `ActivePresenceMinDistanceCm()` | 设置/读取存在最小距离，单位 cm                       |
| `SetDesiredPresenceMaxDistanceCm(uint16_t)` / `ActivePresenceMaxDistanceCm()` | 设置/读取存在最大距离，单位 cm                       |
| `RefreshDetectionInfo()`                                                      | 触发检测刷新                                  |
| `Detected()` / `Status()` / `RangeMm()` / `RangeConfidence()`                 | 分别读取单个检测字段                              |
| `PopDetectedInfo()`                                                           | 刷新并返回完整的 `DetectionInfo`                |
| `RefreshLightSensorValue()` / `LightSensorValue()` / `PopLightSensorValue()`  | 刷新和/或读取光照值                              |

**实现细节说明：** 实现细节与完整 API 注释以头文件为准，详见 [src/nulllab_mmr24g.h](src/nulllab_mmr24g.h)。

## 常见问题

**Q：I2C 扫描不到 `0x48` 设备？**

检查 VCC/GND/SDA/SCL 接线与模块供电电压，确认主控板 I2C 引脚（UNO 为 A4/A5），并核对模块地址是否被修改过。

**Q：`detected` 始终为 `0`？**

确认已调用 `SetRadarEnabled(true)`，上电后等待约 10 秒让雷达稳定，并检查灵敏度与距离上下限是否覆盖了目标所在距离（示例为 0~500 cm）。

**Q：`range_mm` 波动较大？**

关注 `range_confidence`：低于 `kReliableRangeConfidence`（12）的读数应丢弃。同时确认目标处于配置的探测距离范围内。

**Q：I2C 读取失败，程序停止运行？**

底层 cyf I2C 工具会把传输失败或读取长度不足视为致命错误并调用 `abort()`。若程序在读值时停止，问题出在 I2C 连接而非参数换算。

**Q：串口看不到任何输出？**

示例使用 115200 bps 波特率，请确认串口监视器波特率一致。

## 许可证

本项目基于 [MIT License](LICENSE) 开源。
