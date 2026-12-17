#include "mtp40f.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include <cinttypes>

namespace esphome::mtp40f {

static const char *const TAG = "mtp40f";
static constexpr uint8_t SET_PRESSURE = 0x01;
static constexpr uint8_t GET_PRESSURE = 0x02;
static constexpr uint8_t GET_CO2 = 0x03;
static constexpr uint8_t CALIBRATE = 0x04;
static constexpr uint8_t SET_SELF_CALIBRATION = 0x06;

static uint16_t checksum(const uint8_t *data, size_t length) {
  uint16_t sum = 0;
  for (size_t i = 0; i < length; i++)
    sum += data[i];
  return sum;
}

void MTP40FComponent::setup() {
  this->started_at_ = millis();
  this->apply_self_calibration(this->self_calibration_);
}

void MTP40FComponent::update() {
  const uint32_t now = millis();
  if (!this->warmup_complete_) {
    if (now - this->started_at_ < this->warmup_seconds_ * 1000UL) {
      this->status_set_warning();
      ESP_LOGW(TAG, "MTP40F warming up");
      return;
    }
    this->warmup_complete_ = true;
  }
  if (now - this->last_read_millis_ < 2000)
    return;
  this->last_read_millis_ = now;

  uint8_t response[14];
  if (!this->request_(GET_CO2, nullptr, 0, response, sizeof(response))) {
    this->status_set_warning();
    return;
  }
  if (response[11] != 0) {
    this->last_error_ = 0x02;
    ESP_LOGW(TAG, "Invalid gas level status: 0x%02X", response[11]);
    this->status_set_warning();
    return;
  }
  const uint32_t ppm = (uint32_t(response[7]) << 24) | (uint32_t(response[8]) << 16) |
                       (uint32_t(response[9]) << 8) | response[10];
  ESP_LOGD(TAG, "CO2: %" PRIu32 " ppm", ppm);
  this->status_clear_warning();
  this->co2_sensor_->publish_state(ppm);

  if (this->air_pressure_reference_sensor_ != nullptr && this->request_(GET_PRESSURE, nullptr, 0, response, 11)) {
    this->air_pressure_reference_sensor_->publish_state((response[7] << 8) | response[8]);
  }
}

void MTP40FComponent::set_external_air_pressure_sensor(sensor::Sensor *sensor) {
  sensor->add_on_state_callback([this](float value) { this->on_external_air_pressure_update(value); });
}

void MTP40FComponent::on_external_air_pressure_update(float pressure_hpa) {
  if (pressure_hpa > 700 && pressure_hpa < 1100)
    this->set_air_pressure_reference(static_cast<uint16_t>(pressure_hpa));
}

void MTP40FComponent::set_air_pressure_reference(uint16_t hpa) {
  if (hpa < 700 || hpa > 1100) {
    ESP_LOGW(TAG, "Invalid pressure: %u hPa", hpa);
    return;
  }
  const uint8_t data[] = {static_cast<uint8_t>(hpa >> 8), static_cast<uint8_t>(hpa)};
  // Preserve the tested send-only behavior for pressure writes.
  this->request_(SET_PRESSURE, data, sizeof(data), nullptr, 0);
}

void MTP40FComponent::calibrate_400ppm() {
  const uint8_t data[] = {0, 0, 0x01, 0x90};
  uint8_t response[10];
  this->request_(CALIBRATE, data, sizeof(data), response, sizeof(response));
}

void MTP40FComponent::apply_self_calibration(bool enabled) {
  const uint8_t data = enabled ? 0x00 : 0xFF;
  uint8_t response[9];
  if (!this->request_(SET_SELF_CALIBRATION, &data, 1, response, sizeof(response)))
    return;
#ifdef USE_SWITCH
  if (this->calibration_switch_ != nullptr)
    this->calibration_switch_->publish_state(enabled);
#endif
}

bool MTP40FComponent::request_(uint8_t command, const uint8_t *data, size_t length, uint8_t *response,
                               size_t response_length) {
  this->last_error_ = 0;
  uint8_t frame[13] = {0x42, 0x4D, 0xA0, 0, command, 0, static_cast<uint8_t>(length)};
  if (length > sizeof(frame) - 9)
    return false;
  for (size_t i = 0; i < length; i++)
    frame[7 + i] = data[i];
  const uint16_t sum = checksum(frame, 7 + length);
  frame[7 + length] = sum >> 8;
  frame[8 + length] = sum & 0xFF;

  uint8_t unused;
  size_t pending = this->available();
  while (pending > 0 && this->read_byte(&unused))
    --pending;
  this->write_array(frame, 9 + length);
  this->flush();
  if (response_length == 0)
    return true;

  const uint32_t start = millis();
  size_t received = 0;
  while (received < response_length) {
    if (millis() - start > 1000) {
      this->last_error_ = 0xFFFF;
      ESP_LOGW(TAG, "Command 0x%02X timed out (%zu/%zu bytes)", command, received, response_length);
      return false;
    }
    if (this->available() && this->read_byte(&response[received]))
      ++received;
    yield();
  }
  const uint16_t expected = (response[response_length - 2] << 8) | response[response_length - 1];
  if (checksum(response, response_length - 2) != expected) {
    this->last_error_ = 0x10;
    ESP_LOGW(TAG, "Command 0x%02X: invalid checksum", command);
    return false;
  }
  return true;
}

void MTP40FComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "MTP40F:");
  LOG_SENSOR("  ", "CO2", this->co2_sensor_);
  LOG_SENSOR("  ", "Air Pressure Reference", this->air_pressure_reference_sensor_);
  ESP_LOGCONFIG(TAG, "  Self-calibration on boot: %s", YESNO(this->self_calibration_));
  ESP_LOGCONFIG(TAG, "  Warmup time: %" PRIu32 " s", this->warmup_seconds_);
}

}  // namespace esphome::mtp40f
