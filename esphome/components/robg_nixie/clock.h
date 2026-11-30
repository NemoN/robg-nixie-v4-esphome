#ifndef CLOCK_H
#define CLOCK_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t hour, minute, second;
} ClockTime;

typedef struct {
    uint8_t mode24, brightness, effect, separator;
} Settings;

typedef struct {
    ClockTime time;
    Settings settings;
    uint8_t menu;           /* 0: clock, 1..6: settings */
    uint8_t time_dirty, settings_dirty;
    uint8_t time_valid;
    uint32_t last_action;
} Clock;

#define BLANK_DIGIT 10
void clock_init(Clock *c, Settings s);
uint8_t settings_valid(Settings s);
void clock_button(Clock *c, uint8_t button, uint32_t now);
void clock_timeout(Clock *c, uint32_t now);
/* phase_ms is elapsed wall-clock time within the current second (0..999). */
uint16_t clock_next_frame_ms(const Clock *c, uint16_t phase_ms, uint8_t visible);
void clock_frame_for_visibility(const Clock *c, uint32_t now, uint8_t visible, uint8_t digits[4], uint8_t *colon,
                                uint8_t *brightness);
#ifdef __cplusplus
}
#endif
#endif
