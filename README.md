# Nulllab MMR-24G Arduino Lib

English | [简体中文](README.zh-CN.md)

## Overview

**Nulllab MMR-24G Arduino Lib** (`nulllab_mmr24g`) is an Arduino library for the **MMR-24G** 24 GHz mmWave radar module. The host communicates with the module over I2C (default address `0x48`). The library provides device identification, radar control, sensitivity and detection-range configuration, detection results (motion/presence, target distance and confidence), and the on-board light sensor value.

Key features:

- Reads device ID, firmware version and module name;
- Resets the module and enables/disables the radar;
- Configures motion and presence sensitivity (0–49) and min/max detection distances (motion up to 1500 cm, presence up to 1000 cm);
- Triggers a detection refresh and returns the complete result as `DetectionInfo` (`detected`, `status`, `range_mm`, `range_confidence`);
- Decodes motion/presence states from `status` into the three-state `Status` enum (`None`, `Motion`, `Presence`);
- Triggers a light sensor sampling and reads the light value (0–1023);
- Configurable I2C address;
- Header-only C++ implementation , built on cyf (cyfney-cpp).

**Startup timing:** After `Reset()`, allow a short settling delay (the examples wait 500 ms) before enabling the radar and applying configuration.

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

## Examples

Two sketches are bundled; open them in the Arduino IDE via **File → Examples → nulllab_mmr24g**.

### base.ino (basic usage)

Minimal setup: `setup()` starts the serial port at 115200 bps, initializes the I2C bus with `Wire.begin()`, prints `device_id()` and `firmware_version()`, resets the module, waits 500 ms, and enables the radar with `SetRadarEnabled(true)`. `loop()` calls `GetDetectionInfo()` and `GetLightSensorValue()` every 100 ms and prints `detected`, `status`, `motion`, `presence`, `range_mm`, `range_confidence` and `light_sensor_value`. `MotionStatus()` and `PresenceStatus()` decode `detection.status` directly, without extra I2C reads. Source: [examples/mmr24g/base.ino](examples/mmr24g/base.ino).

Expected serial output (115200 bps):

```text
00.00.00.000 I base.ino:13 setup] MMR-24G demo
00.00.00.001 I base.ino:14 setup] device id: 0x48
00.00.00.002 I base.ino:17 setup] firmware version: 1.0.0
00.00.00.510 I base.ino:27 loop] detected=1, status=0x04, motion=1, presence=0, range_mm=1250, range_confidence=18, light_sensor_value=312
00.00.00.611 I base.ino:27 loop] detected=1, status=0x10, motion=0, presence=2, range_mm=1310, range_confidence=16, light_sensor_value=310
...
```

### set_parameters.ino (configuring detection parameters)

Builds on the basic setup by setting motion and presence sensitivity to `4` and both detection distance ranges to `0–500 cm`, then prints `start detecting...` and enters the same detection loop. Source: [examples/set_parameters/set_parameters.ino](examples/set_parameters/set_parameters.ino).

Expected serial output (115200 bps; the `loop` format matches `base.ino`):

```text
00.00.00.000 I set_parameters.ino:20 setup] MMR-24G demo
00.00.00.001 I set_parameters.ino:21 setup] device id: 0x48
00.00.00.002 I set_parameters.ino:24 setup] firmware version: 1.0.0
00.00.00.510 I set_parameters.ino:37 setup] start detecting...
00.00.00.610 I set_parameters.ino:43 loop] detected=1, status=0x04, motion=1, presence=0, range_mm=1250, range_confidence=18, light_sensor_value=312
00.00.00.711 I set_parameters.ino:43 loop] detected=1, status=0x10, motion=0, presence=2, range_mm=1310, range_confidence=16, light_sensor_value=310
...
```

> The numbers above are illustrative only; actual readings depend on the module and the environment. The log format (timestamp, level, source line) comes from cyf's logging module.

## Configuration and API

### I2C address

The default address is `0x48`. If the module's address was changed, pass it to the constructor:

```cpp
nulllab::Mmr24g mmr24g(Wire, 0x49);  // custom I2C address
```

### Data types

| Type            | Description                                                                                                                                       |
| --------------- | ------------------------------------------------------------------------------------------------------------------------------------------------- |
| `DetectionInfo` | Result of `GetDetectionInfo()`: `bool detected`, `uint8_t status`, `uint16_t range_mm` (mm), `uint8_t range_confidence`                           |
| `Status`        | Detection state enum: `None` (0), `Motion` (1), `Presence` (2). `MotionStatus()` and `PresenceStatus()` report motion and presence independently. |

When using `range_mm`, check `range_confidence >= Mmr24g::kReliableRangeConfidence` (12); discard low-confidence distance readings.

### API

| Method | Description |
| ------ | ----------- |
| `Mmr24g(TwoWire& wire, uint8_t i2c_address = kDefaultI2cAddress)` | Constructor; takes the I2C instance and the device address |
| `device_id()` | Read the device ID |
| `firmware_version()` | Read the 3-byte firmware version as `cyf::Array<uint8_t, 3>` |
| `name()` | Read the module name as `String` (up to `kNameSize` bytes) |
| `Reset()` | Reset the module; reconfigure parameters afterwards |
| `SetRadarEnabled(bool enabled)` | Enable or disable the radar |
| `SetDesiredMotionSensitivity(uint8_t sensitivity)` | Set motion sensitivity (0–49) |
| `SetDesiredPresenceSensitivity(uint8_t sensitivity)` | Set presence sensitivity (0–49) |
| `SetDesiredMotionMinDistanceCm(uint16_t cm)` | Set minimum motion detection distance in cm (up to 1500) |
| `SetDesiredMotionMaxDistanceCm(uint16_t cm)` | Set maximum motion detection distance in cm (up to 1500) |
| `SetDesiredPresenceMinDistanceCm(uint16_t cm)` | Set minimum presence detection distance in cm (up to 1000) |
| `SetDesiredPresenceMaxDistanceCm(uint16_t cm)` | Set maximum presence detection distance in cm (up to 1000) |
| `GetDetectionInfo()` | Trigger a detection refresh and return the complete `DetectionInfo` |
| `MotionStatus(uint8_t status)` | Decode the motion state from `DetectionInfo::status` |
| `PresenceStatus(uint8_t status)` | Decode the presence state from `DetectionInfo::status` |
| `GetLightSensorValue()` | Trigger a light sampling and return the light sensor value (0–1023) |

### Constants

| Constant | Value | Meaning |
| -------- | ----- | ------- |
| `kDefaultI2cAddress` | `0x48` | Default I2C device address |
| `kNameSize` | `8` | Maximum module name length in bytes |
| `kMotionSensitivityMax` | `49` | Maximum motion sensitivity |
| `kPresenceSensitivityMax` | `49` | Maximum presence sensitivity |
| `kMotionDistanceCmMax` | `1500` | Maximum motion detection distance in cm |
| `kPresenceDistanceCmMax` | `1000` | Maximum presence detection distance in cm |
| `kReliableRangeConfidence` | `12` | Minimum confidence for reliable distance readings |
| `kLightSensorValueMax` | `1023` | Maximum light sensor value |

**Implementation details:** For implementation details and the complete API reference, see the header file: [src/nulllab_mmr24g.h](src/nulllab_mmr24g.h).

## Troubleshooting

**Q: I2C bus scan cannot find `0x48`?**

Check VCC/GND/SDA/SCL wiring and the module's supply voltage, confirm the host board's I2C pins (A4/A5 on an UNO), and verify whether the module's address has been changed.

**Q: `detected` stays `0` all the time?**

Confirm `SetRadarEnabled(true)` was called, allow the radar to settle after `Reset()` and enable, and check that sensitivity and min/max distance limits are appropriate for the target's distance (0–500 cm in `set_parameters.ino`).

**Q: `range_mm` looks unstable?**

Check `range_confidence`: values below `kReliableRangeConfidence` (12) should be discarded. Also make sure the target is within the configured detection range.

**Q: I2C read fails and the sketch stops?**

The underlying cyf I2C helper treats a failed transmission or a short read as fatal and calls `abort()`. If the sketch halts on a measurement call, the problem is the I2C link rather than the parameter conversion.

**Q: Nothing at all on the serial monitor?**

The examples use a 115200 bps baud rate — make sure the serial monitor matches.

## License

This project is released under the [MIT License](LICENSE).
