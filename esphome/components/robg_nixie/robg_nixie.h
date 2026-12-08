#pragma once

#include <optional>
#include <driver/gptimer.h>
#include "countdown.h"
#include "display_scan.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/number/number.h"
#include "esphome/components/select/select.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/time/real_time_clock.h"
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"

namespace esphome::robg_nixie {

class RobgNixie : public Component {
  SUB_SWITCH(display)
  SUB_SELECT(effect)
  SUB_SELECT(separator)
  SUB_SWITCH(hour_24)
  SUB_NUMBER(brightness)
  SUB_BINARY_SENSOR(time_valid)
  SUB_SENSOR(countdown_remaining)

 public:
  void set_time(time::RealTimeClock *value) { rtc_ = value; }
  void set_reverse_tubes(bool value) { reverse_tubes_ = value; }
  void set_use_buffer(bool value) { use_buffer_ = value; }
  void setup() override;
  void on_shutdown() override;
  float get_setup_priority() const override { return setup_priority::HARDWARE; }

  void set_ota_active(bool value);
  void start_countdown(int32_t seconds);
  void start_number_countdown(int32_t value);
  void cancel_countdown();
  void set_display_enabled(bool value);
  void set_motion_display_enabled(std::optional<bool> value);
  void set_24_hour(bool value);
  void set_brightness(float value);
  void set_effect(uint8_t value);
  void set_separator(uint8_t value);

  const Settings &settings() const { return clock_.settings; }
  bool time_valid() const { return clock_.time_valid; }

 private:
  // Keep the existing five-byte NVS record and option indices across OTA.
  struct SavedSettings {
    Settings settings;
    uint8_t display_mode;
  };
  static_assert(sizeof(SavedSettings) == 5);

  void restore_settings_();
  void configure_scan_();
  void start_scan_();
  void stop_scan_();
  void show_startup_digit_(uint8_t digit);
  bool check_driver_(esp_err_t result, const char *operation);
  void update_();
  bool display_enabled() const { return motion_display_enabled_.value_or(manual_display_enabled_); }
  void save_();
  template<typename Entity>
  void change_(uint8_t &field, uint8_t value, Entity *entity) {
    if (field == value) return;
    field = value;
    update_();
    save_();
    PUBLISH_STATE(entity, value);
  }
  static bool IRAM_ATTR scan_alarm_(gptimer_handle_t, const gptimer_alarm_event_data_t *, void *);

  time::RealTimeClock *rtc_{nullptr};
  ESPPreferenceObject preference_;
  gptimer_handle_t timer_{nullptr};
  robg_display::Scan scan_;
  Clock clock_{};
  Countdown countdown_;
  time_t last_epoch_{-1};
  bool manual_display_enabled_{false};
  std::optional<bool> motion_display_enabled_;
  bool startup_test_active_{false};
  bool reverse_tubes_{true};
  bool use_buffer_{true};
  bool scanning_{false};
  bool ota_active_{false};
};

}  // namespace esphome::robg_nixie
