#include "quantum.h"
#include "pocketterm35.h"
#include "raw_hid.h"
#include "usb_device_state.h"
#include <string.h>

// Three known-good states measured by manual GPIO probing tonight.
// PWM was tried for smoother dimming but the hardware only has two
// real backlight levels (bright/dim); "super dim" adds a third by
// disabling the backlight entirely via the enable pin instead.
enum pt35_brightness { PT35_BRIGHT = 0, PT35_DIM = 1, PT35_SUPER_DIM = 2 };
static uint8_t pt35_brightness = PT35_BRIGHT;

// Host-requested blanking (screen idle). Kept separate from the user's
// brightness level so waking restores whatever was set before.
#define PT35_BLANK_TIMEOUT_MS 20000
static bool     pt35_blanked = false;
static uint32_t pt35_blank_timer = 0;
// Pi is going to sleep: stay dark for as long as its USB is down.
static bool     pt35_hold = false;
// Fn+C: the user turned the light off by hand; any key brings it back.
static bool     pt35_user_off = false;

static void pt35_apply_brightness(void) {
    if (pt35_blanked || pt35_user_off) {
        writePin(PT35_BACKLIGHT_EN, 1);
        return;
    }
    switch (pt35_brightness) {
        case PT35_BRIGHT:
            writePin(PT35_BACKLIGHT_EN, 0);
            writePin(PT35_BACKLIGHT_DIM, 0);
            break;
        case PT35_DIM:
            writePin(PT35_BACKLIGHT_EN, 0);
            writePin(PT35_BACKLIGHT_DIM, 1);
            break;
        case PT35_SUPER_DIM:
            writePin(PT35_BACKLIGHT_EN, 1);
            break;
    }
}

// Runs before matrix scanning starts. The screen and keyboard LED
// must not depend on matrix scan reaching a particular state, so set
// them directly here - same known-good values found by manual GPIO
// probing (screen on + bright + LED on).
void keyboard_pre_init_kb(void) {
    setPinOutput(PT35_BACKLIGHT_EN);
    setPinOutput(PT35_BACKLIGHT_DIM);
    pt35_apply_brightness();
    setPinOutput(PT35_LED);
    writePin(PT35_LED, 1);
    keyboard_pre_init_user();
}

static void pt35_set_blanked(bool blank) {
    pt35_blank_timer = timer_read32();
    if (!blank) pt35_hold = false;
    if (pt35_blanked != blank) {
        pt35_blanked = blank;
        pt35_apply_brightness();
    }
}

// Raw HID from the Pi: 'P' '3' '5' <cmd> <arg>
//   'B' 1 = backlight off (repeat at least every 20 s), 'B' 0 = back on,
//   'B' 2 = off for sleep: dark while USB is down, lit 20 s after it returns
//   'V'   = version query, 'R' 0xA5 = reboot into the UF2 bootloader
void raw_hid_receive(uint8_t *data, uint8_t length) {
    if (length < 5 || data[0] != 'P' || data[1] != '3' || data[2] != '5') return;
    switch (data[3]) {
        case 'B':
            pt35_set_blanked(data[4] != 0);
            pt35_hold = (data[4] == 2);
            break;
        case 'V':
            data[4] = 2;
            data[5] = pt35_blanked;
            data[6] = pt35_brightness;
            raw_hid_send(data, length);
            break;
        case 'R':
            if (data[4] == 0xA5) reset_keyboard();
            break;
    }
}

static bool     pt35_boot_held = false;
static uint32_t pt35_boot_timer = 0;

// Fail-safe: if the Pi stops asking for darkness, light the screen again.
void housekeeping_task_kb(void) {
    if (pt35_hold && usb_device_state != USB_DEVICE_STATE_CONFIGURED) {
        pt35_blank_timer = timer_read32();
    }
    // Fn+Select must be held for 5 s, so it cannot be hit by accident.
    if (pt35_boot_held && timer_elapsed32(pt35_boot_timer) > 5000) reset_keyboard();
    if (pt35_blanked && timer_elapsed32(pt35_blank_timer) > PT35_BLANK_TIMEOUT_MS) {
        pt35_set_blanked(false);
    }
    housekeeping_task_user();
}

bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
    // Any key lights the screen, even if the Pi is not responding.
    // Not while the Pi sleeps: a key cannot wake it, so light would only cost battery.
    bool asleep = pt35_hold && usb_device_state != USB_DEVICE_STATE_CONFIGURED;
    if (record->event.pressed && pt35_blanked && !asleep) pt35_set_blanked(false);
    if (keycode == PT35_BOOT) {
        pt35_boot_held  = record->event.pressed;
        pt35_boot_timer = timer_read32();
        return false;
    }
    if (keycode == PT35_SCREEN) {
        if (record->event.pressed) {
            pt35_user_off = !pt35_user_off;
            pt35_apply_brightness();
        }
        return false;
    }
    if (record->event.pressed && pt35_user_off && !IS_QK_MOMENTARY(keycode)) {
        pt35_user_off = false;
        pt35_apply_brightness();
    }
    if (record->event.pressed) {
        if (keycode == PT35_BR_UP) {
            pt35_brightness = (pt35_brightness == PT35_BRIGHT) ? PT35_BRIGHT : pt35_brightness - 1;
            pt35_apply_brightness();
            return false;
        }
        if (keycode == PT35_BR_DOWN) {
            pt35_brightness = (pt35_brightness == PT35_SUPER_DIM) ? PT35_SUPER_DIM : pt35_brightness + 1;
            pt35_apply_brightness();
            return false;
        }
    }
    return process_record_user(keycode, record);
}
