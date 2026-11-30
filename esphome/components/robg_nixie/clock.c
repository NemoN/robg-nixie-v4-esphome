#include "clock.h"

uint8_t settings_valid(Settings s) {
    return s.mode24 <= 1 && s.brightness <= 9 && s.effect <= 2 && s.separator <= 3;
}
void clock_init(Clock *c, Settings s) {
    c->time.hour = c->time.minute = c->time.second = 0;
    c->settings = s;
    c->menu = c->time_dirty = c->settings_dirty = 0;
    c->time_valid = 0;
    c->last_action = 0;
}
void clock_button(Clock *c, uint8_t button, uint32_t now) {
    c->last_action = now;
    if (button == 1) {
        c->menu = (uint8_t)((c->menu + 1) % 7);
    } else if (button == 2 && c->menu) {
        switch (c->menu) {
        case 1: c->time.hour = (uint8_t)((c->time.hour + 1) % 24); c->time_dirty = 1; break;
        case 2: c->time.minute = (uint8_t)((c->time.minute + 1) % 60); c->time.second = 0; c->time_dirty = 1; break;
        case 3: c->settings.mode24 ^= 1; c->settings_dirty = 1; break;
        case 4: c->settings.brightness = (uint8_t)((c->settings.brightness + 1) % 10); c->settings_dirty = 1; break;
        case 5: c->settings.effect = (uint8_t)((c->settings.effect + 1) % 3); c->settings_dirty = 1; break;
        case 6: c->settings.separator = (uint8_t)((c->settings.separator + 1) % 4); c->settings_dirty = 1; break;
        default: break;
        }
    }
}
void clock_timeout(Clock *c, uint32_t now) {
    if (c->menu && (uint32_t)(now - c->last_action) >= 5000) c->menu = 0;
}
static uint8_t display_hour(const Clock *c) {
    uint8_t hour = c->time.hour;
    if (!c->settings.mode24) { hour %= 12; if (!hour) hour = 12; }
    return hour;
}
static uint8_t double_blink(const Clock *c) {
    return c->settings.separator == 3 && !c->settings.mode24 && c->time.hour >= 12;
}
static uint8_t interval_blank(const Clock *c) {
    return c->settings.effect == 2 && c->time.second % 10 >= 2;
}
static uint8_t slot_active(const Clock *c) {
    return c->settings.effect == 1 && c->time.minute % 15 == 0 && c->time.second < 5;
}

/* The caller also checks time synchronization on each new second. */
uint16_t clock_next_frame_ms(const Clock *c, uint16_t phase_ms, uint8_t visible) {
    uint16_t next = 1000;
    if (visible && c->time_valid && !c->menu && !interval_blank(c)) {
        if (double_blink(c)) {
            if (phase_ms < 375) next = (phase_ms / 125 + 1) * 125;
        } else if (c->settings.separator >= 2 && phase_ms < 500) {
            next = 500;
        }
        if (slot_active(c)) {
            uint16_t slot = (phase_ms / 200 + 1) * 200;
            if (slot < next) next = slot;
        }
    }
    return next - phase_ms;
}
static void clock_render(const Clock *c, uint32_t now, uint8_t d[4], uint8_t *colon) {
    uint8_t value = 0, hour = display_hour(c), phase;
    uint8_t pm = c->time.hour >= 12;
    *colon = 0;
    if (c->menu) {
        d[0] = c->menu; d[1] = BLANK_DIGIT;
        switch (c->menu) {
        case 1: value = hour; break;
        case 2: value = c->time.minute; break;
        case 3: value = c->settings.mode24 ? 24 : 12; break;
        case 4: value = c->settings.brightness; break;
        case 5: value = c->settings.effect; break;
        case 6: value = c->settings.separator; break;
        default: break;
        }
        d[2] = value / 10; d[3] = value % 10;
        if (c->menu == 1 && !c->settings.mode24) *colon = pm;
        return;
    }
    d[0] = hour / 10; d[1] = hour % 10;
    d[2] = c->time.minute / 10; d[3] = c->time.minute % 10;
    if (!c->settings.mode24 && hour < 10) d[0] = BLANK_DIGIT;
    if (c->settings.separator == 1) *colon = !c->settings.mode24 && pm;
    if (c->settings.separator >= 2) {
        phase = (uint8_t)(now % 1000 / 125);
        *colon = (phase < 4);
        if (double_blink(c))
            *colon = (phase == 0 || phase == 2);
    }
    if (interval_blank(c)) {
        d[0] = d[1] = d[2] = d[3] = BLANK_DIGIT;
        *colon = 0;
    }
    if (slot_active(c)) {
        uint8_t n = (uint8_t)((c->time.second * 5 + now % 1000 / 200) % 10);
        d[0] = n; d[1] = (n + 2) % 10; d[2] = (n + 4) % 10; d[3] = (n + 6) % 10;
    }
}

void clock_frame_for_visibility(const Clock *c, uint32_t now, uint8_t visible, uint8_t d[4], uint8_t *colon,
                                uint8_t *brightness) {
    if (!c->menu && (!c->time_valid || !visible)) {
        d[0] = d[1] = d[2] = d[3] = BLANK_DIGIT;
        *colon = 0;
        *brightness = 0;
        return;
    }
    clock_render(c, now, d, colon);
    *brightness = c->settings.brightness;
}
