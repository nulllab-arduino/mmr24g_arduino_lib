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
   * @brief Detection result returned by GetDetectionInfo().
   *
   * detected (whether a target is detected), status (status bit mask),
   * range_mm (target distance in mm), range_confidence (confidence of range_mm).
   */
  /**
   * @~Chinese
   * @brief GetDetectionInfo() 返回的检测结果。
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

  /**
   * @~English
   * @brief Detection state decoded from the status bit mask.
   *
   * None = no motion/presence, Motion = motion bit (0x04) set,
   * Presence = presence bit (0x10) set. Both bits may be set at once;
   * the two status helpers report them independently.
   */
  /**
   * @~Chinese
   * @brief 由 status 位掩码解析出的检测状态。
   *
   * None = 无运动/无存在，Motion = 运动位（0x04）置位，
   * Presence = 存在位（0x10）置位。两位可同时置位，两个状态函数分别独立判断。
   */
  enum class Status : uint8_t {
    None = 0,
    Motion = 1,
    Presence = 2,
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
  inline String name() const {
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
   * @brief Set the desired motion sensitivity.
   * @param sensitivity Motion sensitivity, 0 to 49.
   */
  /**
   * @~Chinese
   * @brief 设置期望的运动灵敏度。
   * @param sensitivity 运动灵敏度，0~49。
   */
  inline void SetDesiredMotionSensitivity(uint8_t sensitivity) const {
    cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressDesiredMotionSensitivity, sensitivity);
  }

  /**
   * @~English
   * @brief Set the desired presence sensitivity.
   * @param sensitivity Presence sensitivity, 0 to 49.
   */
  /**
   * @~Chinese
   * @brief 设置期望的存在灵敏度。
   * @param sensitivity 存在灵敏度，0~49。
   */
  inline void SetDesiredPresenceSensitivity(uint8_t sensitivity) const {
    cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressDesiredPresenceSensitivity, sensitivity);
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
   * @brief Trigger a detection refresh and read the complete detection result.
   * @return The DetectionInfo containing detected, status, range_mm and range_confidence.
   *
   * Writes 1 to 0x3A to refresh, then reads detected (0x3C), status (0x3D),
   * range_mm (0x3E, uint16_t, little-endian) and range_confidence (0x44)
   * separately. Discard range_mm when range_confidence is below
   * kReliableRangeConfidence (12).
   */
  /**
   * @~Chinese
   * @brief 触发检测刷新并读取完整检测结果。
   * @return 包含 detected、status、range_mm 与 range_confidence 的 DetectionInfo。
   *
   * 先向 0x3A 写 1 触发刷新，再分别读取 detected（0x3C）、status（0x3D）、
   * range_mm（0x3E，uint16_t，小端序）与 range_confidence（0x44）。
   * 当 range_confidence 低于 kReliableRangeConfidence（12）时应舍弃 range_mm。
   */
  inline DetectionInfo GetDetectionInfo() const {
    cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressRefreshDetectionInfo, 1);
    DetectionInfo info;
    info.detected = cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressDetected) != 0;
    info.status = cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressStatus);
    info.range_mm = cyf::i2c::Read<uint16_t>(wire_, i2c_address_, kAddressRangeMm);
    info.range_confidence = cyf::i2c::Read<uint8_t>(wire_, i2c_address_, kAddressRangeConfidence);
    return info;
  }

  /**
   * @~English
   * @brief Decode the motion state from a status bit mask.
   * @param status The raw status byte (from DetectionInfo::status).
   * @return Status::Motion if the motion bit is set, otherwise Status::None.
   */
  /**
   * @~Chinese
   * @brief 从 status 位掩码解析运动状态。
   * @param status 原始 status 字节（来自 DetectionInfo::status）。
   * @return 运动位置位返回 Status::Motion，否则返回 Status::None。
   */
  inline Status MotionStatus(uint8_t status) const { return (status & kStatusMotionBit) != 0 ? Status::Motion : Status::None; }

  /**
   * @~English
   * @brief Decode the presence state from a status bit mask.
   * @param status The raw status byte (from DetectionInfo::status).
   * @return Status::Presence if the presence bit is set, otherwise Status::None.
   */
  /**
   * @~Chinese
   * @brief 从 status 位掩码解析存在状态。
   * @param status 原始 status 字节（来自 DetectionInfo::status）。
   * @return 存在位置位返回 Status::Presence，否则返回 Status::None。
   */
  inline Status PresenceStatus(uint8_t status) const {
    return (status & kStatusPresenceBit) != 0 ? Status::Presence : Status::None;
  }

  /**
   * @~English
   * @brief Trigger a light sensor sampling and read the value.
   * @return The light sensor value, 0 to 1023.
   *
   * Writes 1 to 0x46 to trigger a sampling, then reads 0x48.
   */
  /**
   * @~Chinese
   * @brief 触发光照采样并读取光照值。
   * @return 光照值，0~1023。
   *
   * 先向 0x46 写 1 触发采样，再读取 0x48。
   */
  inline uint16_t GetLightSensorValue() const {
    cyf::i2c::Write<uint8_t>(wire_, i2c_address_, kAddressRefreshLightSensorValue, 1);
    return cyf::i2c::Read<uint16_t>(wire_, i2c_address_, kAddressLightSensorValue);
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

  static constexpr uint8_t kStatusMotionBit = 0x04;
  static constexpr uint8_t kStatusPresenceBit = 0x10;

  TwoWire& wire_;
  const uint8_t i2c_address_;
};
}  // namespace nulllab
