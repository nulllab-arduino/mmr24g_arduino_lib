#include "Wire.h"
#include "cyf.h"
#include "cyf/log.h"
#include "nulllab_mmr24g.h"

namespace {
constexpr uint8_t kMotionSensitivity = 4;
constexpr uint8_t kPresenceSensitivity = 4;
constexpr uint16_t kMotionDistanceCmMin = 0;
constexpr uint16_t kMotionDistanceCmMax = 500;
constexpr uint16_t kPresenceDistanceCmMin = 0;
constexpr uint16_t kPresenceDistanceCmMax = 500;

nulllab::Mmr24g g_mmr24g(Wire, nulllab::Mmr24g::kDefaultI2cAddress);
}  // namespace

void setup() {
  Serial.begin(115200);
  Wire.begin();
  CLOGI("MMR-24G demo");
  CLOGI("device id: 0x%02x", g_mmr24g.device_id());

  const auto firmware_version = g_mmr24g.firmware_version();
  CLOGI("firmware version: %u.%u.%u", firmware_version[0], firmware_version[1], firmware_version[2]);

  g_mmr24g.Reset();
  delay(500);

  g_mmr24g.SetRadarEnabled(true);
  g_mmr24g.SetDesiredMotionSensitivity(kMotionSensitivity);
  g_mmr24g.SetDesiredPresenceSensitivity(kPresenceSensitivity);
  g_mmr24g.SetDesiredMotionMinDistanceCm(kMotionDistanceCmMin);
  g_mmr24g.SetDesiredMotionMaxDistanceCm(kMotionDistanceCmMax);
  g_mmr24g.SetDesiredPresenceMinDistanceCm(kPresenceDistanceCmMin);
  g_mmr24g.SetDesiredPresenceMaxDistanceCm(kPresenceDistanceCmMax);

  CLOGI("start detecting...");
}

void loop() {
  const auto detection = g_mmr24g.GetDetectionInfo();
  const uint16_t light = g_mmr24g.GetLightSensorValue();
  CLOGI("detected=%u, status=0x%02x, motion=%u, presence=%u, range_mm=%u, range_confidence=%u, light_sensor_value=%u",
        static_cast<unsigned>(detection.detected), static_cast<unsigned>(detection.status),
        static_cast<unsigned>(g_mmr24g.MotionStatus(detection.status)),
        static_cast<unsigned>(g_mmr24g.PresenceStatus(detection.status)), static_cast<unsigned>(detection.range_mm),
        static_cast<unsigned>(detection.range_confidence), static_cast<unsigned>(light));

  delay(100);
}
