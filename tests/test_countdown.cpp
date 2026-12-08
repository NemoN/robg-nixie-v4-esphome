#include <array>
#include <cassert>
#include "countdown.h"

using esphome::robg_nixie::Countdown;
using esphome::robg_nixie::CountdownFormat;

static void decimal_countdown() {
    Countdown timer;
    constexpr uint64_t start_ms = UINT32_MAX - 500ULL;
    assert(timer.start(9999, start_ms, CountdownFormat::Decimal));
    for (unsigned elapsed = 0; elapsed <= 9999; ++elapsed) {
        const auto frame = timer.frame(start_ms + elapsed * 1000ULL);
        assert(frame.format == CountdownFormat::Decimal && frame.seconds == 9999 - elapsed);
        assert(frame.next_ms == (elapsed == 9999 ? 3000 : 1000));
        std::array<uint8_t, 4> digits{};
        frame.digits(digits.data());
        unsigned value = 0;
        for (auto digit : digits) {
            assert(digit < 10);
            value = value * 10 + digit;
        }
        assert(value == 9999 - elapsed);
    }
    assert(timer.frame(start_ms + 9999000 + 3000).next_ms == 0);
}

static void switch_countdown_formats() {
    Countdown timer;
    assert(timer.start(0, 0, CountdownFormat::Decimal));
    assert(timer.frame(0).next_ms == 3000);
    assert(timer.start(100, 1000));
    assert(!timer.start(10000, 1100, CountdownFormat::Decimal));
    assert(!timer.start(-1, 1200, CountdownFormat::Decimal));
    assert(timer.frame(1500).format == CountdownFormat::MinutesSeconds);
    assert(timer.frame(1500).seconds == 100 && timer.frame(1500).next_ms == 500);
    assert(timer.start(100, 1500, CountdownFormat::Decimal));
    std::array<uint8_t, 4> digits{};
    timer.frame(2500).digits(digits.data());
    assert((digits == std::array<uint8_t, 4>{0, 0, 9, 9}));
    assert(timer.start(100, 2500));
    timer.frame(2500).digits(digits.data());
    assert((digits == std::array<uint8_t, 4>{0, 1, 4, 0}));
    assert(timer.start(42, 3000, CountdownFormat::Decimal));
    timer.cancel();
    assert(timer.frame(3000).next_ms == 0);
}

int main() {
    decimal_countdown();
    switch_countdown_formats();
    Countdown timer;
    constexpr uint64_t start_ms = UINT32_MAX - 500ULL;
    assert(timer.frame(start_ms).next_ms == 0);
    assert(timer.start(5999, start_ms));

    // Sample after the start of each second to exercise delayed callbacks and long uptimes.
    for (unsigned left = 5999; left > 0; --left) {
        const auto frame = timer.frame(start_ms + (5999 - left) * 1000 + 723);
        assert(frame.seconds == left && frame.next_ms == 277);
        std::array<uint8_t, 4> digits{};
        frame.digits(digits.data());
        assert(digits[0] < 10 && digits[1] < 10 && digits[2] < 6 && digits[3] < 10);
        assert((digits[0] * 10U + digits[1]) * 60 + digits[2] * 10 + digits[3] == left);
    }

    const uint64_t restart = start_ms + 5999000;
    assert(timer.start(1, restart));
    for (int32_t invalid : {-1, 0, 6000, INT32_MAX}) assert(!timer.start(invalid, restart));
    assert(timer.frame(restart).seconds == 1 && timer.frame(restart).next_ms == 1000);
    assert(timer.frame(restart + 999).seconds == 1 && timer.frame(restart + 999).next_ms == 1);
    const auto zero = timer.frame(restart + 1000);
    assert(zero.seconds == 0 && zero.next_ms == 3000);
    assert(timer.frame(restart + 3999).next_ms == 1);
    assert(timer.frame(restart + 4000).next_ms == 0);

    assert(timer.start(60, restart + 5000));
    assert(timer.start(330, restart + 5200));
    assert(timer.frame(restart + 5200).seconds == 330);
    timer.cancel();
    assert(timer.frame(restart + 5200).next_ms == 0);
}
