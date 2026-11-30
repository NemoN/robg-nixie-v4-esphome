#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "clock.h"

static void slot_machine_sequence(void) {
    Clock c;
    uint8_t digits[4], colon, brightness;
    clock_init(&c, (Settings){1, 6, 1, 2});
    c.time_valid = 1;
    c.time = (ClockTime){17, 15, 0};
    for (unsigned step = 0; step < 25; ++step) {
        c.time.second = step / 5;
        unsigned phase_ms = (step % 5) * 200;
        clock_frame_for_visibility(&c, phase_ms, 1, digits, &colon, &brightness);
        for (unsigned tube = 0; tube < 4; ++tube)
            assert(digits[tube] == (step + 2 * tube) % 10);
        assert(colon == (phase_ms < 500) && brightness == 6);
    }
    c.time.second = 5;
    clock_frame_for_visibility(&c, 0, 1, digits, &colon, &brightness);
    assert(digits[0] == 1 && digits[1] == 7 && digits[2] == 1 && digits[3] == 5);
}
/* Check every millisecond between scheduled transitions against the renderer. */
static void frame_deadlines(void) {
    Clock c;
    clock_init(&c, (Settings){1, 7, 0, 0});
    c.time_valid = 1;
    c.time.hour = 17;
    for (unsigned scenario = 0; scenario < 4; ++scenario) {
        c.time.minute = scenario < 2 ? 15 : 16;
        c.time.second = scenario % 2 ? 7 : 2;
        for (c.settings.mode24 = 0; c.settings.mode24 <= 1; ++c.settings.mode24)
            for (c.settings.effect = 0; c.settings.effect <= 2; ++c.settings.effect)
                for (c.settings.separator = 0; c.settings.separator <= 3; ++c.settings.separator) {
                    unsigned deadline = 0;
                    uint8_t frame[6] = {0}, expected[6];
                    for (unsigned ms = 0; ms < 1000; ++ms) {
                        clock_frame_for_visibility(&c, ms, 1, expected, expected + 4, expected + 5);
                        if (ms == deadline) {
                            memcpy(frame, expected, sizeof(frame));
                            deadline = ms + clock_next_frame_ms(&c, ms, 1);
                            assert(deadline > ms && deadline <= 1000);
                        }
                        assert(memcmp(frame, expected, sizeof(frame)) == 0);
                        assert(clock_next_frame_ms(&c, ms, 0) == 1000 - ms);
                    }
                    assert(deadline == 1000);
                }
    }
    c.time_valid = 0;
    assert(clock_next_frame_ms(&c, 450, 1) == 550);
}
static void remote_display_override(void) {
    Clock clock;
    uint8_t digits[4], colon, brightness;
    clock_init(&clock, (Settings){1, 7, 0, 2});
    clock.time = (ClockTime){21, 30, 0};
    clock_frame_for_visibility(&clock, 0, 1, digits, &colon, &brightness);
    assert(digits[0] == BLANK_DIGIT && !colon && !brightness);
    clock.time_valid = 1;
    clock_frame_for_visibility(&clock, 0, 1, digits, &colon, &brightness);
    assert(digits[0] == 2 && digits[1] == 1 && digits[2] == 3 && digits[3] == 0 && colon && brightness == 7);
    clock.time = (ClockTime){17, 0, 0};
    clock_frame_for_visibility(&clock, 0, 0, digits, &colon, &brightness);
    assert(digits[0] == BLANK_DIGIT && !colon && !brightness);
    clock_button(&clock, 1, 0);
    clock_frame_for_visibility(&clock, 0, 0, digits, &colon, &brightness);
    assert(digits[0] == 1 && brightness == 7);
}

int main(void) {
    slot_machine_sequence();
    frame_deadlines();
    remote_display_override();
    puts("Clock display tests passed");
    return 0;
}
