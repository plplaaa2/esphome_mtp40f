#pragma once

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/sensor/sensor.h"
#ifdef USE_SWITCH
#include "esphome/components/switch/switch.h"
#endif
#ifdef MTP40F_LEGACY_ACTION
#include "esphome/core/automation.h"
#endif

namespace esphome::mtp40f {

class MTP40FComponent : public PollingComponent, public uart::UARTDevice {
 public:
  void setup() override;
  void update() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  void set_co2_sensor(sensor::Sensor *sensor) { co2_sensor_ = sensor; }
  void set_air_pressure_reference_sensor(sensor::Sensor *sensor) { air_pressure_reference_sensor_ = sensor; }
  void set_air_pressure_reference(uint16_t hpa);
  void set_external_air_pressure_sensor(sensor::Sensor *sensor);
  void on_external_air_pressure_update(float pressure_hpa);

  void set_self_calibration_enabled(bool enabled) { self_calibration_ = enabled; }
  void set_warmup_seconds(uint32_t seconds) { warmup_seconds_ = seconds; }
  void enable_self_calibration() { apply_self_calibration(true); }
  void disable_self_calibration() { apply_self_calibration(false); }
  void apply_self_calibration(bool enabled);
  void calibrate_400ppm();
  int get_last_error() const { return last_error_; }
#ifdef USE_SWITCH
  void set_calibration_switch(switch_::Switch *sw) { calibration_switch_ = sw; }
#endif

 protected:
  bool request_(uint8_t command, const uint8_t *data, size_t length, uint8_t *response, size_t response_length);
  sensor::Sensor *co2_sensor_{nullptr};
  sensor::Sensor *air_pressure_reference_sensor_{nullptr};
#ifdef USE_SWITCH
  switch_::Switch *calibration_switch_{nullptr};
#endif
  bool self_calibration_{true};
  bool warmup_complete_{false};
  uint32_t warmup_seconds_{60};
  uint32_t started_at_{0};
  uint32_t last_read_millis_{0};
  int last_error_{0};
};

#ifdef USE_SWITCH
class MTP40FSelfCalibrationSwitch : public switch_::Switch {
 public:
  void set_parent(MTP40FComponent *parent) {
    parent_ = parent;
    parent->set_calibration_switch(this);
  }

 protected:
  void write_state(bool state) override { parent_->apply_self_calibration(state); }
  MTP40FComponent *parent_{nullptr};
};
#endif

#ifdef MTP40F_LEGACY_ACTION
template<typename... Ts> class MTP40FCalibrate400ppmAction : public Action<Ts...> {
 public:
  explicit MTP40FCalibrate400ppmAction(MTP40FComponent *parent) : parent_(parent) {}
  void play(Ts... x) override { parent_->calibrate_400ppm(); }

 protected:
  MTP40FComponent *parent_;
};
#endif

}  // namespace esphome::mtp40f
