# Nulllab MMR-24G Arduino Lib

[English](README.md) | 简体中文

## 概述

**Nulllab MMR-24G Arduino Lib**（`nulllab_mmr24g`）是用于 **MMR-24G** 24GHz 毫米波雷达模块的 Arduino 库。主机侧通过 I2C 总线（默认地址 `0x48`）与模块通信，提供设备信息读取、雷达使能与参数配置、检测结果（运动/存在、目标距离与置信度）以及板载光照传感器读数。

主要能力：

- 读取设备 ID、固件版本与模块名称；
- 复位模块、开启/关闭雷达；
- 配置运动与存在灵敏度（0~49）以及探测距离上下限（运动最大 1500 cm，存在最大 1000 cm）；
- 触发检测刷新，以 `DetectionInfo` 返回完整结果（`detected`、`status`、`range_mm`、`range_confidence`）；
- 将 `status` 解析为三态 `Status` 枚举（`None`、`Motion`、`Presence`）；
- 触发光照采样并读取光照值（0~1023）；
- 可配置 I2C 地址；
- 纯头文件 C++ 实现，基于 cyf（cyfney-cpp）构建。

**启动时序：** 调用 `Reset()` 后需短暂等待雷达稳定（示例中延时 500 ms），再使能雷达并配置参数。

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

随库提供两个示例，可在 Arduino IDE 中通过 **文件 → 示例 → nulllab_mmr24g** 打开。

### base.ino（基础用法）

最小用法：`setup()` 以 115200 bps 启动串口并通过 `Wire.begin()` 初始化 I2C，打印 `device_id()` 与 `firmware_version()`，复位并延时 500 ms 后调用 `SetRadarEnabled(true)` 开启雷达；`loop()` 每 100 ms 调用 `GetDetectionInfo()` 与 `GetLightSensorValue()`，打印 `detected`、`status`、`motion`、`presence`、`range_mm`、`range_confidence` 与 `light_sensor_value`。`MotionStatus()` 与 `PresenceStatus()` 直接解析 `detection.status`，不产生额外的 I2C 读取。源码见 [examples/base/base.ino](examples/base/base.ino)。

预期串口输出（115200 bps）：

```text
00.00.00.000 I base.ino:13 setup] MMR-24G demo
00.00.00.001 I base.ino:14 setup] device id: 0x48
00.00.00.002 I base.ino:17 setup] firmware version: 1.0.0
00.00.00.510 I base.ino:27 loop] detected=1, status=0x04, motion=1, presence=0, range_mm=1250, range_confidence=18, light_sensor_value=312
00.00.00.611 I base.ino:27 loop] detected=1, status=0x10, motion=0, presence=2, range_mm=1310, range_confidence=16, light_sensor_value=310
...
```

### set_parameters.ino（配置检测参数）

在基础用法上，将运动与存在灵敏度均设为 `4`，运动与存在检测距离范围均设为 `0~500 cm`，然后打印 `start detecting...` 并进入同样的检测循环。源码见 [examples/set_parameters/set\_parameters.ino](examples/set_parameters/set_parameters.ino)。

预期串口输出（115200 bps，`loop` 输出格式与 `base.ino` 相同）：

```text
00.00.00.000 I set_parameters.ino:20 setup] MMR-24G demo
00.00.00.001 I set_parameters.ino:21 setup] device id: 0x48
00.00.00.002 I set_parameters.ino:24 setup] firmware version: 1.0.0
00.00.00.510 I set_parameters.ino:37 setup] start detecting...
00.00.00.610 I set_parameters.ino:43 loop] detected=1, status=0x04, motion=1, presence=0, range_mm=1250, range_confidence=18, light_sensor_value=312
00.00.00.711 I set_parameters.ino:43 loop] detected=1, status=0x10, motion=0, presence=2, range_mm=1310, range_confidence=16, light_sensor_value=310
...
```

> 上述数值仅为示例，实际读数取决于模块与环境。日志格式（时间戳、级别、源码行号）来自 cyf 的日志模块。

## 配置与 API 说明

### I2C 地址

默认地址为 `0x48`。如模块地址被修改，可在构造时传入：

```cpp
nulllab::Mmr24g mmr24g(Wire, 0x49);  // 自定义 I2C 地址
```

### 数据类型

| 类型              | 说明                                                                                                                |
| --------------- | ----------------------------------------------------------------------------------------------------------------- |
| `DetectionInfo` | `GetDetectionInfo()` 的返回结构：`bool detected`、`uint8_t status`、`uint16_t range_mm`（单位 mm）、`uint8_t range_confidence` |
| `Status`        | 检测状态枚举：`None`（0）、`Motion`（1）、`Presence`（2）。`MotionStatus()` 与 `PresenceStatus()` 分别独立判断运动与存在                      |

使用 `range_mm` 时，建议判断 `range_confidence >= Mmr24g::kReliableRangeConfidence`（12），低于该值的距离读数应舍弃。

### API

| API                                                               | 说明                                      |
| ----------------------------------------------------------------- | --------------------------------------- |
| `Mmr24g(TwoWire& wire, uint8_t i2c_address = kDefaultI2cAddress)` | 构造函数，指定 I2C 实例与设备地址                     |
| `device_id()`                                                     | 读取设备 ID                                 |
| `firmware_version()`                                              | 读取 3 字节固件版本，返回 `cyf::Array<uint8_t, 3>` |
| `name()`                                                          | 读取模块名称，返回 `String`（最多 `kNameSize` 字节）   |
| `Reset()`                                                         | 复位模块，复位后需重新配置参数                         |
| `SetRadarEnabled(bool enabled)`                                   | 使能或关闭雷达                                 |
| `SetDesiredMotionSensitivity(uint8_t sensitivity)`                | 设置运动灵敏度（0~49）                           |
| `SetDesiredPresenceSensitivity(uint8_t sensitivity)`              | 设置存在灵敏度（0~49）                           |
| `SetDesiredMotionMinDistanceCm(uint16_t cm)`                      | 设置运动检测最小距离，单位 cm（最大 1500）               |
| `SetDesiredMotionMaxDistanceCm(uint16_t cm)`                      | 设置运动检测最大距离，单位 cm（最大 1500）               |
| `SetDesiredPresenceMinDistanceCm(uint16_t cm)`                    | 设置存在检测最小距离，单位 cm（最大 1000）               |
| `SetDesiredPresenceMaxDistanceCm(uint16_t cm)`                    | 设置存在检测最大距离，单位 cm（最大 1000）               |
| `GetDetectionInfo()`                                              | 触发检测刷新并返回完整的 `DetectionInfo`            |
| `MotionStatus(uint8_t status)`                                    | 从 `DetectionInfo::status` 解析运动状态        |
| `PresenceStatus(uint8_t status)`                                  | 从 `DetectionInfo::status` 解析存在状态        |
| `GetLightSensorValue()`                                           | 触发光照采样并返回光照值（0~1023）                    |

### 常量

| 常量                         | 值      | 说明             |
| -------------------------- | ------ | -------------- |
| `kDefaultI2cAddress`       | `0x48` | 默认 I2C 设备地址    |
| `kNameSize`                | `8`    | 模块名称最大字节数      |
| `kMotionSensitivityMax`    | `49`   | 运动灵敏度上限        |
| `kPresenceSensitivityMax`  | `49`   | 存在灵敏度上限        |
| `kMotionDistanceCmMax`     | `1500` | 运动检测最大距离，单位 cm |
| `kPresenceDistanceCmMax`   | `1000` | 存在检测最大距离，单位 cm |
| `kReliableRangeConfidence` | `12`   | 距离读数可信的最低置信度   |
| `kLightSensorValueMax`     | `1023` | 光照值上限          |

**实现细节说明：** 实现细节与完整 API 注释以头文件为准，详见 [src/nulllab\_mmr24g.h](src/nulllab_mmr24g.h)。

## 常见问题

**Q：I2C 扫描不到 `0x48` 设备？**

检查 VCC/GND/SDA/SCL 接线与模块供电电压，确认主控板 I2C 引脚（UNO 为 A4/A5），并核对模块地址是否被修改过。

**Q：`detected` 始终为 `0`？**

确认已调用 `SetRadarEnabled(true)`，复位并使能后留出稳定时间，并检查灵敏度与距离上下限是否覆盖了目标所在距离（`set_parameters.ino` 为 0~500 cm）。

**Q：`range_mm` 波动较大？**

关注 `range_confidence`：低于 `kReliableRangeConfidence`（12）的读数应丢弃。同时确认目标处于配置的探测距离范围内。

**Q：I2C 读取失败，程序停止运行？**

底层 cyf I2C 工具会把传输失败或读取长度不足视为致命错误并调用 `abort()`。若程序在读值时停止，问题出在 I2C 连接而非参数换算。

**Q：串口看不到任何输出？**

示例使用 115200 bps 波特率，请确认串口监视器波特率一致。

## 许可证

本项目基于 [MIT License](LICENSE) 开源。
