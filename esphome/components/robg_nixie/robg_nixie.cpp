#include "robg_nixie.h"

#include <cmath>
#include <driver/gpio.h>
#include <esp_system.h>
#include <sys/time.h>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::robg_nixie {
namespace {
constexpr const char *TAG = "robg_nixie";
constexpr uint32_t PreferenceKey = 0x524E5801;
// Values of display_mode in the existing NVS record. Legacy schedule now starts off.
enum StoredDisplayMode : uint8_t { LegacyScheduled = 0, On = 1, Off = 2 };
constexpr uint32_t TestDigitDurationMs = 500;
}  // namespace

void RobgNixie::setup() {
  scan_.set_separator_enabled(separator_select_ != nullptr);
  configure_scan_();
  restore_settings_();
  if (is_failed()) return;

  if (esp_reset_reason() == ESP_RST_POWERON) {
    ESP_LOGI(TAG, "Cold start: testing digits 0000 through 9999");
    startup_test_active_ = true;
    show_startup_digit_(0);
  }
  update_();
  ESP_LOGCONFIG(TAG, "Display ready, reversed tubes: %s, GPIO26 buffer enabled: %s, GPIO23 separator enabled: %s",
                YESNO(reverse_tubes_), YESNO(use_buffer_), YESNO(separator_select_ != nullptr));
}

void RobgNixie::restore_settings_() {
  SavedSettings config{{1, 9, 0, 2}, Off};
  SavedSettings saved{};
  preference_ = global_preferences->make_preference<SavedSettings>(PreferenceKey);
  if (preference_.load(&saved) && settings_valid(saved.settings) && saved.display_mode <= Off)
    config = saved;

  clock_init(&clock_, config.settings);
  manual_display_enabled_ = config.display_mode == On;
  PUBLISH_STATE(display_switch_, display_enabled());
  PUBLISH_STATE(effect_select_, clock_.settings.effect);
  PUBLISH_STATE(separator_select_, clock_.settings.separator);
  PUBLISH_STATE(hour_24_switch_, clock_.settings.mode24);
  PUBLISH_STATE(brightness_number_, clock_.settings.brightness);
}

bool IRAM_ATTR RobgNixie::scan_alarm_(gptimer_handle_t, const gptimer_alarm_event_data_t *, void *context) {
  static_cast<robg_display::Scan *>(context)->tick();
  return false;
}

bool RobgNixie::check_driver_(esp_err_t result, const char *operation) {
  if (result == ESP_OK) return true;
  scan_.blank();
  scan_.idle_outputs(use_buffer_);
  ESP_LOGE(TAG, "%s: %s", operation, esp_err_to_name(result));
  mark_failed();
  return false;
}

void RobgNixie::configure_scan_() {
  // Preload inactive levels before enabling the output drivers.
  scan_.idle_outputs(use_buffer_);
  gpio_config_t outputs{};
  outputs.pin_bit_mask = scan_.output_mask(use_buffer_);
  outputs.mode = GPIO_MODE_OUTPUT;
  if (!check_driver_(gpio_config(&outputs), "gpio_config")) return;

  gptimer_config_t config{};
  config.clk_src = GPTIMER_CLK_SRC_DEFAULT;
  config.direction = GPTIMER_COUNT_UP;
  config.resolution_hz = 1000000;
  if (!check_driver_(gptimer_new_timer(&config, &timer_), "gptimer_new_timer")) return;

  gptimer_alarm_config_t alarm{};
  alarm.alarm_count = 1000;  // 1 ms per tube, 250 Hz per complete display.
  alarm.flags.auto_reload_on_alarm = true;
  gptimer_event_callbacks_t callbacks{};
  callbacks.on_alarm = scan_alarm_;
  if (!check_driver_(gptimer_set_alarm_action(timer_, &alarm), "gptimer_set_alarm_action") ||
      !check_driver_(gptimer_register_event_callbacks(timer_, &callbacks, &scan_), "gptimer_register_event_callbacks")) {
    gptimer_del_timer(timer_);
    timer_ = nullptr;
  }
}

void RobgNixie::start_scan_() {
  if (scanning_ || !check_driver_(gptimer_enable(timer_), "gptimer_enable")) return;
  if (!check_driver_(gptimer_start(timer_), "gptimer_start")) {
    gptimer_disable(timer_);
    return;
  }
  scanning_ = true;
  if (use_buffer_) REG_WRITE(GPIO_OUT_W1TC_REG, robg_display::EnableMask);
}

void RobgNixie::stop_scan_() {
  if (!scanning_) return;
  scan_.blank();
  check_driver_(gptimer_stop(timer_), "gptimer_stop");
  check_driver_(gptimer_disable(timer_), "gptimer_disable");
  scan_.idle_outputs(use_buffer_);
  scanning_ = false;
}

void RobgNixie::show_startup_digit_(uint8_t digit) {
  const uint8_t digits[4] = {digit, digit, digit, digit};
  scan_.set_frame(digits, 0, 0, reverse_tubes_);
  start_scan_();
  if (is_failed()) return;

  // Schedule from the displayed frame so a slow startup never skips a cathode.
  set_timeout(TestDigitDurationMs, [this, digit]() {
    if (!startup_test_active_) return;
    if (digit < 9) {
      show_startup_digit_(digit + 1);
    } else {
      startup_test_active_ = false;
      update_();
    }
  });
}

void RobgNixie::on_shutdown() { set_ota_active(true); }

void RobgNixie::set_ota_active(bool value) {
  ota_active_ = value;
  if (value) {
    cancel_timeout("frame");
    startup_test_active_ = false;
    stop_scan_();
  } else {
    update_();
  }
}

void RobgNixie::update_() {
  if (timer_ == nullptr || is_failed() || ota_active_) return;

  timeval wall{};
  gettimeofday(&wall, nullptr);
  if (wall.tv_sec != last_epoch_) {
    const auto local = rtc_->now();
    const bool valid = local.is_valid();
    const bool report = last_epoch_ == -1 || valid != time_valid();
    last_epoch_ = local.timestamp;
    clock_.time_valid = valid;
    clock_.time = {local.hour, local.minute, local.second};
    if (report) PUBLISH_STATE(time_valid_binary_sensor_, valid);
  }

  const CountdownFrame countdown = countdown_.frame(millis_64());
  if (countdown_remaining_sensor_ && countdown_remaining_sensor_->get_raw_state() != countdown.seconds)
    countdown_remaining_sensor_->publish_state(countdown.seconds);

  // Clock effects follow wall time. Countdown frames follow the monotonic deadline.
  const uint16_t phase_ms = wall.tv_sec == last_epoch_ ? wall.tv_usec / 1000 : 0;
  const bool visible = display_enabled() && !startup_test_active_;
  // Ignore saved blink settings on a board without lamps. Keep them for a later profile change.
  Clock frame_clock = clock_;
  if (separator_select_ == nullptr) frame_clock.settings.separator = 0;
  const uint16_t next_ms = countdown.next_ms ? countdown.next_ms : clock_next_frame_ms(&frame_clock, phase_ms, visible);
  set_timeout("frame", next_ms, [this]() { update_(); });

  if (startup_test_active_) return;
  uint8_t digits[4], colon, brightness;
  if (countdown.next_ms) {
    countdown.digits(digits);
    colon = countdown.format == CountdownFormat::MinutesSeconds && separator_select_ != nullptr;
    brightness = clock_.settings.brightness;
  } else if (time_valid() && visible) {
    clock_frame_for_visibility(&frame_clock, phase_ms, true, digits, &colon, &brightness);
  } else {
    stop_scan_();
    return;
  }
  scan_.set_frame(digits, colon, brightness, reverse_tubes_);
  start_scan_();
}

void RobgNixie::start_countdown(int32_t seconds) {
  if (countdown_.start(seconds, millis_64())) {
    update_();
  } else {
    ESP_LOGW(TAG, "Countdown duration must be between 1 and 5999 seconds");
  }
}

void RobgNixie::start_number_countdown(int32_t value) {
  if (countdown_.start(value, millis_64(), CountdownFormat::Decimal)) {
    update_();
  } else {
    ESP_LOGW(TAG, "Number countdown must start between 0 and 9999");
  }
}

void RobgNixie::cancel_countdown() {
  countdown_.cancel();
  update_();
}

void RobgNixie::set_display_enabled(bool value) {
  if (manual_display_enabled_ != value) {
    manual_display_enabled_ = value;
    save_();
  }
  if (motion_display_enabled_.has_value()) motion_display_enabled_ = value;
  update_();
  PUBLISH_STATE(display_switch_, value);
}

void RobgNixie::set_motion_display_enabled(std::optional<bool> value) {
  const bool was_enabled = display_enabled();
  motion_display_enabled_ = value;
  const bool enabled = display_enabled();
  if (enabled == was_enabled) return;
  update_();
  PUBLISH_STATE(display_switch_, enabled);
}

void RobgNixie::set_24_hour(bool value) { change_(clock_.settings.mode24, value, hour_24_switch_); }

void RobgNixie::set_brightness(float value) {
  if (value >= 0 && value <= 9 && std::trunc(value) == value)
    change_(clock_.settings.brightness, static_cast<uint8_t>(value), brightness_number_);
}

void RobgNixie::set_effect(uint8_t value) {
  if (value <= 2) change_(clock_.settings.effect, value, effect_select_);
}

void RobgNixie::set_separator(uint8_t value) {
  if (value <= 3) change_(clock_.settings.separator, value, separator_select_);
}

void RobgNixie::save_() {
  const SavedSettings saved{clock_.settings, manual_display_enabled_ ? On : Off};
  if (!preference_.save(&saved)) ESP_LOGW(TAG, "Could not save display settings");
}

}  // namespace esphome::robg_nixie
