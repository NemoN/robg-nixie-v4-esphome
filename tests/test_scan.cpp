// GPIO register spy for the real scan path; no ESP32 hardware is needed.
#include <cassert>
#include <cstdint>

enum { GPIO_OUT_W1TC_REG, GPIO_OUT_W1TS_REG };
static uint32_t touched;
static uint32_t levels;
static void write_register(unsigned reg, uint32_t mask) {
    touched |= mask;
    if (reg == GPIO_OUT_W1TS_REG) levels |= mask;
    else levels &= ~mask;
}
#define REG_WRITE(reg, mask) write_register(reg, mask)
static void esp_rom_delay_us(unsigned) {}
#include "display_scan.h"

static void check_scan(bool has_separator, bool use_buffer) {
    using namespace robg_display;
    Scan scan;
    scan.set_separator_enabled(has_separator);
    const uint32_t expected = AnodeMask | ResetMask | ClockMask | LedMask |
        (has_separator ? SeparatorMask : 0U) | (use_buffer ? EnableMask : 0U);
    assert(scan.output_mask(use_buffer) == expected);

    // A high sentinel detects an accidental clear on a pin owned by another circuit.
    levels = SeparatorMask;
    touched = 0;
    scan.idle_outputs(use_buffer);
    assert(touched == expected);
    assert(static_cast<bool>(levels & SeparatorMask) == !has_separator);
    assert(levels & LedMask);

    const uint8_t digits[4] = {1, 2, 3, 4};
    for (unsigned colon = 0; colon <= 1; ++colon) {
        touched = 0;
        scan.set_frame(digits, colon, 9, false);
        for (unsigned tube = 0; tube < 4; ++tube) {
            scan.tick();
            assert((levels & AnodeMask) == (1U << (FirstAnode + tube)));
            assert(!(levels & LedMask));
            assert(static_cast<bool>(levels & SeparatorMask) == (!has_separator || colon));
        }
        assert(static_cast<bool>(touched & SeparatorMask) == has_separator);
    }

    scan.blank();
    scan.tick();
    assert(!(levels & AnodeMask) && (levels & LedMask));
    assert(static_cast<bool>(levels & SeparatorMask) == !has_separator);
}

int main() {
    check_scan(false, false);
    check_scan(true, false);
    check_scan(false, true);
    check_scan(true, true);
}
