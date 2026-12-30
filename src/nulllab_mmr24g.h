#pragma once

#include <Arduino.h>
#include <stdint.h>

#include "Wire.h"
#include "cyf.h"
#include "cyf/array.h"
#include "cyf/i2c.h"

namespace nulllab {

class Mmr24g {
 public:
  /**
   * @~English
   * @brief Detection result returned by PopDetectedInfo().
   *
   * detected (whether a target is detected), status (status bit mask),
   * range_mm (target distance in mm), range_confidence (confidence of range_mm).
   */
  /**
   * @~Chinese
   * @brief PopDetectedInfo() 返回的检测结果。
   *
   * detected（是否检测到目标）、status（状态位掩码）、
   * range_mm（目标距离，单位 mm）、range_confidence（距离置信度）。
   */
  struct DetectionInfo {
    bool detected;
    uint8_t status;
    uint16_t range_mm;
    uint8_t range_confidence;
  };

  static constexpr uint8_t kDefaultI2cAddress = 0x48;

  static constexpr uint8_t kNameSize = 8;
  static constexpr uint8_t kMotionSensitivityMax = 49;
  static constexpr uint8_t kPresenceSensitivityMax = 49;
  static constexpr uint16_t kMotionDistanceCmMax = 1500;
  static constexpr uint16_t kPresenceDistanceCmMax = 1000;
  static constexpr uint8_t kReliableRangeConfidence = 12;
  static constexpr uint16_t kLightSensorValueMax = 1023;

  /**
   * @~English
   * @brief Constructor
   * @param wire The TwoWire instance.
   * @param i2c_address The 7-bit I2C device address, defaults to kDefaultI2cAddress.
   */
  /**
   * @~Chinese
   * @brief 构造函数
   * @param wire TwoWire 实例。
   * @param i2c_address 7 位 I2C 设备地址，默认为 kDefaultI2cAddress。
   */
  constexpr Mmr24g(TwoWire& wire, uint8_t i2c_address = kDefaultI2cAddress) : wire_(wire), i2c_address_(i2c_address) {}

  /**
   * @~English
   * @brief Read the device ID.
   * @return The device ID.
   */
  /**
   * @~Chinese
   * @brief 读取设备 ID。
   * @return 设备 ID。
   */
  inline uint8_t device_id() const { return cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressDeviceId); }

  /**
   * @~English
   * @brief Read the firmware version.
   * @return The firmware version (major, minor, patch).
   */
  /**
   * @~Chinese
   * @brief 读取固件版本。
   * @return 固件版本（主版本、次版本、修订号）。
   */
  inline cyf::Array<uint8_t, 3> firmware_version() const {
    cyf::Array<uint8_t, 3> version;
    cyf::i2c::Read(wire_, i2c_address_, kAddressMajorVersion, version.data, version.size());
    return version;
  }

  /**
   * @~English
   * @brief Read the module name.
   * @return The module name, up to kNameSize bytes.
   */
  /**
   * @~Chinese
   * @brief 读取模块名称。
   * @return 模块名称，最多 kNameSize 字节。
   */
  inline String Name() const {
    uint8_t buffer[kNameSize] = {};
    cyf::i2c::Read(wire_, i2c_address_, kAddressName, buffer, sizeof(buffer));
    String name;
    for (uint8_t i = 0; i < sizeof(buffer); i++) {
      if (buffer[i] == 0) {
        break;
      }
      name += static_cast<char>(buffer[i]);
    }
    return name;
  }

  /**
   * @~English
   * @brief Reset the module.
   *
   * Writes 1 to the reset register. After a reset, configuration parameters must
   * be set again and the radar needs time to settle before detection.
   */
  /**
   * @~Chinese
   * @brief 复位模块。
   *
   * 向复位寄存器写 1。复位后需要重新配置参数，并等待雷达稳定后再开始检测。
   */
  inline void Reset() const { cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressReset, 1); }

  /**
   * @~English
   * @brief Enable or disable the radar.
   * @param enabled True to enable, false to disable.
   */
  /**
   * @~Chinese
   * @brief 使能或关闭雷达。
   * @param enabled true 为使能，false 为关闭。
   */
  inline void SetRadarEnabled(bool enabled) const {
    cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressDesiredRadarEnabled, enabled ? uint8_t{1} : uint8_t{0});
  }

  /**
   * @~English
   * @brief Read whether the radar is enabled.
   * @return True if enabled, false otherwise.
   */
  /**
   * @~Chinese
   * @brief 读取雷达当前生效的使能状态。
   * @return 已使能返回 true，否则返回 false。
   */
  inline bool ActiveRadarEnabled() const {
    return cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressActiveRadarEnabled) != 0;
  }

  /**
   * @~English
   * @brief Set the desired motion sensitivity.
   * @param sensitivity Motion sensitivity, 0 to 49.
   *
   * This writes the desired value; read back the effective value with
   * ActiveMotionSensitivity().
   */
  /**
   * @~Chinese
   * @brief 设置期望的运动灵敏度。
   * @param sensitivity 运动灵敏度，0~49。
   *
   * 写入的是期望值，实际生效值可通过 ActiveMotionSensitivity() 回读。
   */
  inline void SetDesiredMotionSensitivity(uint8_t sensitivity) const {
    cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressDesiredMotionSensitivity, sensitivity);
  }

  /**
   * @~English
   * @brief Read the effective motion sensitivity.
   * @return The motion sensitivity (0 to 49).
   */
  /**
   * @~Chinese
   * @brief 读取生效的运动灵敏度。
   * @return 运动灵敏度（0~49）。
   */
  inline uint8_t ActiveMotionSensitivity() const {
    return cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressActiveMotionSensitivity);
  }

  /**
   * @~English
   * @brief Set the desired presence sensitivity.
   * @param sensitivity Presence sensitivity, 0 to 49.
   *
   * This writes the desired value; read back the effective value with
   * ActivePresenceSensitivity().
   */
  /**
   * @~Chinese
   * @brief 设置期望的存在灵敏度。
   * @param sensitivity 存在灵敏度，0~49。
   *
   * 写入的是期望值，实际生效值可通过 ActivePresenceSensitivity() 回读。
   */
  inline void SetDesiredPresenceSensitivity(uint8_t sensitivity) const {
    cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressDesiredPresenceSensitivity, sensitivity);
  }

  /**
   * @~English
   * @brief Read the effective presence sensitivity.
   * @return The presence sensitivity (0 to 49).
   */
  /**
   * @~Chinese
   * @brief 读取生效的存在灵敏度。
   * @return 存在灵敏度（0~49）。
   */
  inline uint8_t ActivePresenceSensitivity() const {
    return cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressActivePresenceSensitivity);
  }

  /**
   * @~English
   * @brief Set the desired minimum motion detection distance.
   * @param cm Distance in cm, up to 1500.
   */
  /**
   * @~Chinese
   * @brief 设置期望的运动检测最小距离。
   * @param cm 距离，单位 cm，最大 1500。
   */
  inline void SetDesiredMotionMinDistanceCm(uint16_t cm) const {
    cyf::i2c::Write<uint16_t>(wire_, i2c_address_, kAddressDesiredMotionMinDistanceCm, cm);
  }

  /**
   * @~English
   * @brief Read the effective minimum motion detection distance.
   * @return Distance in cm.
   */
  /**
   * @~Chinese
   * @brief 读取生效的运动检测最小距离。
   * @return 距离，单位 cm。
   */
  inline uint16_t ActiveMotionMinDistanceCm() const {
    return cyf::i2c::Read<uint16_t>(wire_, i2c_address_, kAddressActiveMotionMinDistanceCm);
  }

  /**
   * @~English
   * @brief Set the desired maximum motion detection distance.
   * @param cm Distance in cm, up to 1500.
   */
  /**
   * @~Chinese
   * @brief 设置期望的运动检测最大距离。
   * @param cm 距离，单位 cm，最大 1500。
   */
  inline void SetDesiredMotionMaxDistanceCm(uint16_t cm) const {
    cyf::i2c::Write<uint16_t>(wire_, i2c_address_, kAddressDesiredMotionMaxDistanceCm, cm);
  }

  /**
   * @~English
   * @brief Read the effective maximum motion detection distance.
   * @return Distance in cm.
   */
  /**
   * @~Chinese
   * @brief 读取生效的运动检测最大距离。
   * @return 距离，单位 cm。
   */
  inline uint16_t ActiveMotionMaxDistanceCm() const {
    return cyf::i2c::Read<uint16_t>(wire_, i2c_address_, kAddressActiveMotionMaxDistanceCm);
  }

  /**
   * @~English
   * @brief Set the desired minimum presence detection distance.
   * @param cm Distance in cm, up to 1000.
   */
  /**
   * @~Chinese
   * @brief 设置期望的存在检测最小距离。
   * @param cm 距离，单位 cm，最大 1000。
   */
  inline void SetDesiredPresenceMinDistanceCm(uint16_t cm) const {
    cyf::i2c::Write<uint16_t>(wire_, i2c_address_, kAddressDesiredPresenceMinDistanceCm, cm);
  }

  /**
   * @~English
   * @brief Read the effective minimum presence detection distance.
   * @return Distance in cm.
   */
  /**
   * @~Chinese
   * @brief 读取生效的存在检测最小距离。
   * @return 距离，单位 cm。
   */
  inline uint16_t ActivePresenceMinDistanceCm() const {
    return cyf::i2c::Read<uint16_t>(wire_, i2c_address_, kAddressActivePresenceMinDistanceCm);
  }

  /**
   * @~English
   * @brief Set the desired maximum presence detection distance.
   * @param cm Distance in cm, up to 1000.
   */
  /**
   * @~Chinese
   * @brief 设置期望的存在检测最大距离。
   * @param cm 距离，单位 cm，最大 1000。
   */
  inline void SetDesiredPresenceMaxDistanceCm(uint16_t cm) const {
    cyf::i2c::Write<uint16_t>(wire_, i2c_address_, kAddressDesiredPresenceMaxDistanceCm, cm);
  }

  /**
   * @~English
   * @brief Read the effective maximum presence detection distance.
   * @return Distance in cm.
   */
  /**
   * @~Chinese
   * @brief 读取生效的存在检测最大距离。
   * @return 距离，单位 cm。
   */
  inline uint16_t ActivePresenceMaxDistanceCm() const {
    return cyf::i2c::Read<uint16_t>(wire_, i2c_address_, kAddressActivePresenceMaxDistanceCm);
  }

  /**
   * @~English
   * @brief Trigger a detection refresh.
   *
   * Writes 1 to the refresh register; the detection fields can then be read with
   * Detected(), Status(), RangeMm() and RangeConfidence().
   */
  /**
   * @~Chinese
   * @brief 触发一次检测刷新。
   *
   * 向刷新寄存器写 1，随后可通过 Detected()、Status()、RangeMm()、
   * RangeConfidence() 读取检测结果。
   */
  inline void RefreshDetectionInfo() const { cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressRefreshDetectionInfo, 1); }

  /**
   * @~English
   * @brief Read whether a target is detected.
   * @return True if a target is detected, false otherwise.
   */
  /**
   * @~Chinese
   * @brief 读取是否检测到目标。
   * @return 检测到目标返回 true，否则返回 false。
   */
  inline bool Detected() const { return cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressDetected) != 0; }

  /**
   * @~English
   * @brief Read the detection status bit mask.
   * @return The status bit mask: 0x04 for motion, 0x10 for presence.
   *
   * Bits may be combined, e.g. 0x14 means both motion and presence were detected.
   */
  /**
   * @~Chinese
   * @brief 读取检测状态位掩码。
   * @return 状态位掩码：0x04 表示运动，0x10 表示存在。
   *
   * 各 bit 可按位或组合，如 0x14 表示同时检测到运动与存在。
   */
  inline uint8_t Status() const { return cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressStatus); }

  /**
   * @~English
   * @brief Read the target distance.
   * @return The distance in mm (16-bit little-endian).
   *
   * Check RangeConfidence() before trusting the value: use it only when the
   * confidence is at least kReliableRangeConfidence (12).
   */
  /**
   * @~Chinese
   * @brief 读取目标距离。
   * @return 距离，单位 mm（16 位小端序）。
   *
   * 使用前建议结合 RangeConfidence() 判断：置信度不小于
   * kReliableRangeConfidence（12）时认为测距可信。
   */
  inline uint16_t RangeMm() const { return cyf::i2c::Read<uint16_t>(wire_, i2c_address_, kAddressRangeMm); }

  /**
   * @~English
   * @brief Read the confidence of the measured distance.
   * @return The range confidence; values >= kReliableRangeConfidence (12) are reliable.
   */
  /**
   * @~Chinese
   * @brief 读取距离置信度。
   * @return 距离置信度；不小于 kReliableRangeConfidence（12）时视为可信。
   */
  inline uint8_t RangeConfidence() const { return cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressRangeConfidence); }

  /**
   * @~English
   * @brief Trigger a detection refresh and read the complete detection result.
   * @return The DetectionInfo containing detected, status, range_mm and range_confidence.
   *
   * Writes 1 to 0x3A to refresh, reads 4 consecutive bytes from 0x3C
   * (detected, status, range_mm low byte, range_mm high byte), and then reads
   * range_confidence from 0x44. Discard range_mm when range_confidence is below
   * kReliableRangeConfidence (12).
   */
  /**
   * @~Chinese
   * @brief 触发检测刷新并一次性读取完整检测结果。
   * @return 包含 detected、status、range_mm 与 range_confidence 的 DetectionInfo。
   *
   * 先向 0x3A 写 1 触发刷新，再从 0x3C 连续读 4 字节（detected、status、
   * range_mm 低字节、range_mm 高字节），最后从 0x44 读取距离置信度。
   * 当 range_confidence 低于 kReliableRangeConfidence（12）时应舍弃 range_mm。
   */
  inline DetectionInfo PopDetectedInfo() const {
    cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressRefreshDetectionInfo, 1);
    uint8_t buffer[4] = {};
    cyf::i2c::Read(wire_, i2c_address_, kAddressDetected, buffer, sizeof(buffer));
    DetectionInfo info;
    info.detected = buffer[0] != 0;
    info.status = buffer[1];
    info.range_mm = static_cast<uint16_t>(buffer[2]) | (static_cast<uint16_t>(buffer[3]) << 8);
    info.range_confidence = cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressRangeConfidence);
    return info;
  }

  /**
   * @~English
   * @brief Trigger a light sensor sampling.
   *
   * Writes 1 to the refresh register; read the result with LightSensorValue().
   */
  /**
   * @~Chinese
   * @brief 触发一次光照传感器采样。
   *
   * 向刷新寄存器写 1，随后可通过 LightSensorValue() 读取采样值。
   */
  inline void RefreshLightSensorValue() const {
    cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressRefreshLightSensorValue, 1);
  }

  /**
   * @~English
   * @brief Read the light sensor value.
   * @return The light sensor value, 0 to 1023.
   */
  /**
   * @~Chinese
   * @brief 读取光照传感器值。
   * @return 光照值，0~1023。
   */
  inline uint16_t LightSensorValue() const { return cyf::i2c::Read<uint16_t>(wire_, i2c_address_, kAddressLightSensorValue); }

  /**
   * @~English
   * @brief Trigger a light sensor sampling and read the value.
   * @return The light sensor value, 0 to 1023.
   */
  /**
   * @~Chinese
   * @brief 触发光照采样并读取光照值。
   * @return 光照值，0~1023。
   */
  inline uint16_t PopLightSensorValue() const {
    RefreshLightSensorValue();
    return LightSensorValue();
  }

 private:
  static constexpr uint8_t kAddressDeviceId = 0x00;
  static constexpr uint8_t kAddressMajorVersion = 0x01;
  static constexpr uint8_t kAddressMinorVersion = 0x02;
  static constexpr uint8_t kAddressPatchVersion = 0x03;
  static constexpr uint8_t kAddressName = 0x04;

  static constexpr uint8_t kAddressReset = 0x18;
  static constexpr uint8_t kAddressDesiredRadarEnabled = 0x19;
  static constexpr uint8_t kAddressActiveRadarEnabled = 0x1A;

  static constexpr uint8_t kAddressDesiredMotionSensitivity = 0x1B;
  static constexpr uint8_t kAddressActiveMotionSensitivity = 0x1C;
  static constexpr uint8_t kAddressDesiredPresenceSensitivity = 0x1F;
  static constexpr uint8_t kAddressActivePresenceSensitivity = 0x20;
  static constexpr uint8_t kAddressDesiredMotionMinDistanceCm = 0x22;
  static constexpr uint8_t kAddressActiveMotionMinDistanceCm = 0x24;
  static constexpr uint8_t kAddressDesiredMotionMaxDistanceCm = 0x26;
  static constexpr uint8_t kAddressActiveMotionMaxDistanceCm = 0x28;
  static constexpr uint8_t kAddressDesiredPresenceMinDistanceCm = 0x32;
  static constexpr uint8_t kAddressActivePresenceMinDistanceCm = 0x34;
  static constexpr uint8_t kAddressDesiredPresenceMaxDistanceCm = 0x36;
  static constexpr uint8_t kAddressActivePresenceMaxDistanceCm = 0x38;

  static constexpr uint8_t kAddressRefreshDetectionInfo = 0x3A;
  static constexpr uint8_t kAddressDetected = 0x3C;
  static constexpr uint8_t kAddressStatus = 0x3D;
  static constexpr uint8_t kAddressRangeMm = 0x3E;
  static constexpr uint8_t kAddressRangeConfidence = 0x44;
  static constexpr uint8_t kAddressRefreshLightSensorValue = 0x46;
  static constexpr uint8_t kAddressLightSensorValue = 0x48;

  TwoWire& wire_;
  const uint8_t i2c_address_;
};
}  // namespace nulllab
