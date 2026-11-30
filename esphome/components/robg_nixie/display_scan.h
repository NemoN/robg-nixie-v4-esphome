#pragma once

#include <esp_attr.h>
#include <esp_rom_sys.h>
#include <soc/gpio_reg.h>
#include <soc/soc.h>
#include <stdint.h>
#include "clock.h"

namespace robg_display {
// These are the ESP32 signal pins on the RobG V4 adapter.
constexpr uint8_t FirstAnode = 16;
constexpr uint8_t CounterReset = 21;
constexpr uint8_t CounterClock = 22;
constexpr uint8_t Separator = 23;
constexpr uint8_t Led = 25;
constexpr uint8_t BufferEnable = 26; // Active low, if fitted.
constexpr uint32_t AnodeMask = 0xFUL << FirstAnode;
constexpr uint32_t ResetMask = 1UL << CounterReset;
constexpr uint32_t ClockMask = 1UL << CounterClock;
constexpr uint32_t SeparatorMask = 1UL << Separator;
constexpr uint32_t LedMask = 1UL << Led;
constexpr uint32_t EnableMask = 1UL << BufferEnable;

class Scan {
public:
    // Configure before enabling the GPIO drivers or starting the scan timer.
    void set_separator_enabled(bool enabled) { separator_mask_ = enabled ? SeparatorMask : 0; }

    uint32_t output_mask(bool use_buffer) const {
        return AnodeMask | ResetMask | ClockMask | separator_mask_ | LedMask | (use_buffer ? EnableMask : 0U);
    }

    void idle_outputs(bool use_buffer = true) const {
        REG_WRITE(GPIO_OUT_W1TS_REG, LedMask | (use_buffer ? EnableMask : 0U));
        REG_WRITE(GPIO_OUT_W1TC_REG, AnodeMask | ResetMask | ClockMask | separator_mask_);
    }

    void set_frame(const uint8_t digits[4], uint8_t colon, uint8_t brightness, bool reverse_tubes) {
        uint32_t next = (static_cast<uint32_t>(brightness) << 17) | (static_cast<uint32_t>(colon) << 16);
        for (unsigned position = 0; position < 4; ++position) {
            const unsigned slot = reverse_tubes ? 3 - position : position;
            next |= static_cast<uint32_t>(digits[position]) << (4 * slot);
        }
        __atomic_store_n(&frame_, next, __ATOMIC_RELAXED);
    }

    void blank() { __atomic_store_n(&frame_, BlankFrame, __ATOMIC_RELAXED); }

    // Inline into the IRAM timer callbacks on both ESP32 frameworks.
    __attribute__((always_inline)) inline void tick() {
        const uint32_t current = __atomic_load_n(&frame_, __ATOMIC_RELAXED);
        const uint8_t digit = (current >> (4 * position_)) & 0xFU;

        REG_WRITE(GPIO_OUT_W1TC_REG, AnodeMask);
        if (digit < BLANK_DIGIT) {
            REG_WRITE(GPIO_OUT_W1TS_REG, ResetMask);
            esp_rom_delay_us(2);
            REG_WRITE(GPIO_OUT_W1TC_REG, ResetMask);
            esp_rom_delay_us(2);
            for (uint8_t pulse = 0; pulse < digit; ++pulse) {
                REG_WRITE(GPIO_OUT_W1TS_REG, ClockMask);
                esp_rom_delay_us(2);
                REG_WRITE(GPIO_OUT_W1TC_REG, ClockMask);
                esp_rom_delay_us(2);
            }
            REG_WRITE(GPIO_OUT_W1TS_REG, 1UL << (FirstAnode + position_));
        }
        if (separator_mask_ != 0) {
            REG_WRITE((current & (1UL << 16)) ? GPIO_OUT_W1TS_REG : GPIO_OUT_W1TC_REG, separator_mask_);
        }
        REG_WRITE(pwm_ < (current >> 17) ? GPIO_OUT_W1TC_REG : GPIO_OUT_W1TS_REG, LedMask);
        position_ = (position_ + 1) & 3;
        if (++pwm_ == 9) pwm_ = 0;
    }

private:
    // The ESP32 can exchange a complete frame atomically with the timer ISR.
    static_assert(__atomic_always_lock_free(sizeof(uint32_t), nullptr), "frame must be lock-free");
    static constexpr uint32_t BlankFrame = 0x1111U * BLANK_DIGIT;
    uint32_t frame_ = BlankFrame;
    uint32_t separator_mask_ = SeparatorMask;
    uint8_t position_ = 0;
    uint8_t pwm_ = 0;
};
} // namespace robg_display
