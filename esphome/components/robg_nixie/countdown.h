#pragma once

#include <stdint.h>
#include <optional>

namespace esphome::robg_nixie {

enum class CountdownFormat { MinutesSeconds, Decimal };

struct CountdownFrame {
  uint16_t seconds;
  uint16_t next_ms;  // Zero when the clock should resume its normal display.
  CountdownFormat format;

  void digits(uint8_t out[4]) const {
    const unsigned base = format == CountdownFormat::Decimal ? 100 : 60;
    const unsigned left_pair = seconds / base;
    const unsigned right_pair = seconds % base;
    out[0] = left_pair / 10;
    out[1] = left_pair % 10;
    out[2] = right_pair / 10;
    out[3] = right_pair % 10;
  }
};

class Countdown {
 public:
  bool start(int32_t seconds, uint64_t now_ms, CountdownFormat format = CountdownFormat::MinutesSeconds) {
    if (format == CountdownFormat::Decimal) {
      if (seconds < 0 || seconds > 9999) return false;
    } else if (seconds < 1 || seconds > 99 * 60 + 59) {
      return false;
    }
    format_ = format;
    deadline_ms_ = now_ms + seconds * 1000;
    return true;
  }

  void cancel() { deadline_ms_.reset(); }

  CountdownFrame frame(uint64_t now_ms) const {
    constexpr uint16_t zero_hold_ms = 3000;
    if (!deadline_ms_ || now_ms >= *deadline_ms_ + zero_hold_ms) return {};
    if (now_ms >= *deadline_ms_) {
      return {0, static_cast<uint16_t>(*deadline_ms_ + zero_hold_ms - now_ms), format_};
    }
    const uint32_t left_ms = static_cast<uint32_t>(*deadline_ms_ - now_ms);
    return {static_cast<uint16_t>((left_ms + 999) / 1000),
            static_cast<uint16_t>((left_ms - 1) % 1000 + 1), format_};
  }

 private:
  std::optional<uint64_t> deadline_ms_;
  CountdownFormat format_{CountdownFormat::MinutesSeconds};
};

}  // namespace esphome::robg_nixie
