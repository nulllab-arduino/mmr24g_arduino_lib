# Nulllab MMR-24G Arduino Lib

English | [简体中文](README.zh-CN.md)

## Overview

**Nulllab MMR-24G Arduino Lib** (`nulllab_mmr24g`) is an Arduino library for the **MMR-24G** 24 GHz mmWave radar module. The host accesses the module over I2C (default address `0x48`). The module exposes motion/presence status, target distance and confidence, and an on-board light sensor value through fixed registers; the driver also lets you configure sensitivity and detection range limits.

Key features:

- Reads device ID, firmware version and module name;
- Resets the module and enables/disables the radar;
- Configures motion and presence sensitivity (0–49) and min/max detection distances (motion up to 1500 cm, presence up to 1000 cm);
- Reads detection results (`detected`, `status` bit mask, `range_mm`, `range_confidence`) and the light sensor value (0–1023);
- One-call `PopDetectedInfo()` and `PopLightSensorValue()` helpers that trigger a refresh before reading;
- Configurable I2C address;
- Header-only C++ implementation with no dynamic memory allocation, built on cyf (cyfney-cpp).

**Startup delay:** Allow roughly **10 seconds** after power-on for the radar to settle before starting detection. The bundled example waits 10 seconds in `setup()`.

## Hardware Requirements

### Hardware

- An MMR-24G 24 GHz mmWave radar module;
- Any Arduino-compatible board with an I2C bus.

### Wiring

The MMR-24G module connects to the host over I2C. A typical wiring (UNO shown as an example):

| MMR-24G module | Host board (UNO example) |
| -------------- | ------------------------ |
| VCC            | 3.3V / 5V (per spec)     |
| GND            | GND                      |
| SDA            | A4                       |
| SCL            | A5                       |

> Use the supply voltage specified by your module's datasheet and make sure the I2C logic levels match the host board. For other boards, refer to their own I2C pin definitions. The module's default I2C address is `0x48`; pass a custom address when constructing the `Mmr24g` object if the address has been changed.

## Installation

This library depends on [cyfney-cpp](https://github.com/cyfney/cyfney-cpp-arduino) (the cyf base library, version 5.3.0 or later). Install both libraries yourself through the Arduino Library Manager:

1. In the Arduino IDE, open **Tools → Manage Libraries**;
2. Search for `cyfney-cpp` and install the cyf base library;
3. Search for `nulllab_mmr24g` and install this library;
4. Once installed, `#include "nulllab_mmr24g.h"` in your sketch to start using it.

> If you use arduino-cli or PlatformIO, install both `cyfney-cpp` and `nulllab_mmr24g` before compiling.

## Example

The bundled example `examples/mmr24g/mmr24g.ino` initializes the radar, configures detection parameters and prints detection results every 100 ms — it is the best place to start. Open it in the Arduino IDE via **File → Examples → nulllab_mmr24g → mmr24g**, or browse the source directly: [examples/mmr24g/mmr24g.ino](examples/mmr24g/mmr24g.ino).

### How it works

- `setup()` starts the serial port at 115200 bps and initializes the I2C bus with `Wire.begin()`. The `Mmr24g` object is constructed with the global `Wire` instance and the default address `0x48`; it prints `device_id()` and `firmware_version()`, then enables the radar with `SetRadarEnabled(true)`;
- `setup()` sets motion and presence sensitivity to `4` and both detection distance ranges to `0–500 cm`, reads back the active values, then waits 10 seconds before printing `start detecting...`;
- `loop()` calls `PopDetectedInfo()` and `PopLightSensorValue()` every 100 ms and prints `detected`, `status`, `range_mm`, `range_confidence` and `light_sensor_value`.

### Expected serial output (115200 bps)

```text
00.00.00.000 I mmr24g.ino:20 setup] MMR-24G demo
00.00.00.001 I mmr24g.ino:21 setup] device id: 0x48
00.00.00.002 I mmr24g.ino:24 setup] firmware version: 1.0.0
00.00.00.010 I mmr24g.ino:34 setup] motion sensitivity: 4, min: 0cm, max: 500cm,
presence sensitivity: 4, min: 0cm, max: 500cm
00.00.10.011 I mmr24g.ino:42 setup] start detecting...
00.00.10.115 I mmr24g.ino:48 loop] detected=1, status=0x14, range_mm=1250, range_confidence=18, light_sensor_value=312
00.00.10.216 I mmr24g.ino:48 loop] detected=1, status=0x10, range_mm=1310, range_confidence=16, light_sensor_value=310
...
```

> The numbers above are illustrative only; actual readings depend on the module and the environment. The log format (timestamp, level, source line) comes from cyf's logging module.

## Configuration and API

### I2C address

The default address is `0x48`. If the module's address was changed, pass it to the constructor:

```cpp
nulllab::Mmr24g mmr24g(Wire, 0x49);  // custom I2C address
```

### Measurement and configuration registers

| Function                               | Register                 | Type / unit    | Notes                                    |
| -------------------------------------- | ------------------------ | -------------- | ---------------------------------------- |
| Device ID                              | `0x00`                   | `uint8_t`      | —                                        |
| Major / Minor / Patch version          | `0x01` / `0x02` / `0x03` | `uint8_t`      | `firmware_version()`                     |
| Name                                   | `0x04`                   | 8 bytes        | NUL-terminated string                    |
| Reset                                  | `0x18`                   | write `1`      | `Reset()`                                |
| Desired / Active radar enabled         | `0x19` / `0x1A`          | `uint8_t`      | `1` = enabled, `0` = disabled            |
| Desired / Active motion sensitivity    | `0x1B` / `0x1C`          | `uint8_t`      | 0–49                                     |
| Desired / Active presence sensitivity  | `0x1F` / `0x20`          | `uint8_t`      | 0–49                                     |
| Desired / Active motion min distance   | `0x22` / `0x24`          | `uint16_t`, cm | up to 1500 cm                            |
| Desired / Active motion max distance   | `0x26` / `0x28`          | `uint16_t`, cm | up to 1500 cm                            |
| Desired / Active presence min distance | `0x32` / `0x34`          | `uint16_t`, cm | up to 1000 cm                            |
| Desired / Active presence max distance | `0x36` / `0x38`          | `uint16_t`, cm | up to 1000 cm                            |
| Refresh detection info                 | `0x3A`                   | write `1`      | Triggers a new detection                 |
| Detected                               | `0x3C`                   | `uint8_t`      | `0` or `1`                               |
| Status                                 | `0x3D`                   | `uint8_t`      | Bit mask: `0x04` motion, `0x10` presence |
| Range                                  | `0x3E`                   | `uint16_t`, mm | Little-endian                            |
| Range confidence                       | `0x44`                   | `uint8_t`      | `>= 12` considered reliable              |
| Refresh light sensor value             | `0x46`                   | write `1`      | Triggers a new light reading             |
| Light sensor value                     | `0x48`                   | `uint16_t`     | 0–1023                                   |

`PopDetectedInfo()` writes `1` to `0x3A`, reads 4 consecutive bytes starting at `0x3C` (`detected`, `status`, `range_mm` low byte, `range_mm` high byte), and then reads `range_confidence` from `0x44`. `PopLightSensorValue()` writes `1` to `0x46` and then reads `0x48`. When using `range_mm`, check `range_confidence >= Mmr24g::kReliableRangeConfidence` (12).

### API

| Method                                                                        | Description                                                  |
| ----------------------------------------------------------------------------- | ------------------------------------------------------------ |
| `Mmr24g(TwoWire& wire, uint8_t address = 0x48)`                               | Constructor; takes the I2C instance and the device address   |
| `device_id()`                                                                 | Read the device ID                                           |
| `firmware_version()`                                                          | Read the 3-byte firmware version as `cyf::Array<uint8_t, 3>` |
| `Name()`                                                                      | Read the module name as `String` (up to 8 bytes)             |
| `Reset()`                                                                     | Reset the module                                             |
| `SetRadarEnabled(bool)` / `ActiveRadarEnabled()`                              | Enable/disable the radar and read back its active state      |
| `SetDesiredMotionSensitivity(uint8_t)` / `ActiveMotionSensitivity()`          | Set/read the motion sensitivity (0–49)                       |
| `SetDesiredPresenceSensitivity(uint8_t)` / `ActivePresenceSensitivity()`      | Set/read the presence sensitivity (0–49)                     |
| `SetDesiredMotionMinDistanceCm(uint16_t)` / `ActiveMotionMinDistanceCm()`     | Set/read the motion minimum distance in cm                   |
| `SetDesiredMotionMaxDistanceCm(uint16_t)` / `ActiveMotionMaxDistanceCm()`     | Set/read the motion maximum distance in cm                   |
| `SetDesiredPresenceMinDistanceCm(uint16_t)` / `ActivePresenceMinDistanceCm()` | Set/read the presence minimum distance in cm                 |
| `SetDesiredPresenceMaxDistanceCm(uint16_t)` / `ActivePresenceMaxDistanceCm()` | Set/read the presence maximum distance in cm                 |
| `RefreshDetectionInfo()`                                                      | Trigger a detection refresh                                  |
| `Detected()` / `Status()` / `RangeMm()` / `RangeConfidence()`                 | Read individual detection fields                             |
| `PopDetectedInfo()`                                                           | Refresh and return the complete `DetectionInfo`              |
| `RefreshLightSensorValue()` / `LightSensorValue()` / `PopLightSensorValue()`  | Refresh and/or read the light sensor value                   |

**Implementation details:** For implementation details and the complete API reference, see the header file: [src/nulllab_mmr24g.h](src/nulllab_mmr24g.h).

## Troubleshooting

**Q: I2C bus scan cannot find `0x48`?**

Check VCC/GND/SDA/SCL wiring and the module's supply voltage, confirm the host board's I2C pins (A4/A5 on an UNO), and verify whether the module's address has been changed.

**Q: `detected` stays `0` all the time?**

Confirm `SetRadarEnabled(true)` was called, wait about 10 seconds after power-on for the radar to settle, and check that sensitivity and min/max distance limits are appropriate for the target's distance (0–500 cm in the example).

**Q: `range_mm` looks unstable?**

Check `range_confidence`: values below `kReliableRangeConfidence` (12) should be discarded. Also make sure the target is within the configured detection range.

**Q: I2C read fails and the sketch stops?**

The underlying cyf I2C helper treats a failed transmission or a short read as fatal and calls `abort()`. If the sketch halts on a measurement call, the problem is the I2C link rather than the parameter conversion.

**Q: Nothing at all on the serial monitor?**

The example uses a 115200 bps baud rate — make sure the serial monitor matches.

## License

This project is released under the [MIT License](LICENSE).
