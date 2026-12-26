#include "quantum.h"
#include "pocketterm35.h"
#include "raw_hid.h"
#include "usb_device_state.h"
#include <string.h>

// Backlight brightness in percent. GP20 is dimmed with PWM at 5 kHz, like the keyboard
// as sold does it: high = dark. GP21 switches the light as a whole.
#define PT35_DARKEST 10   // never darker with the keys or from the Pi
static uint8_t pt35_brightness = 100;

// PWM slice 2, channel A (GP20), written directly: QMK's own backlight driver would want
// the pin for itself. 125 MHz / 25000 = 5 kHz.
#define PT35_REG(address) (*(volatile uint32_t *)(address))
#define PT35_RESETS 0x4000c000
#define PT35_PWM2 (0x40050000 + 2 * 0x14)
#define PT35_PWM_STEPS 25000

static void pt35_pwm_init(void) {
    PT35_REG(PT35_RESETS + 0x3000) = 1u << 14;  // atomic clear: PWM out of reset
    while (!(PT35_REG(PT35_RESETS + 0x8) & (1u << 14))) {
    }
    PT35_REG(PT35_PWM2 + 0x00) = 0;
    PT35_REG(PT35_PWM2 + 0x04) = 1u << 4;             // divider 1
    PT35_REG(PT35_PWM2 + 0x0c) = 0;                   // brightest
    PT35_REG(PT35_PWM2 + 0x10) = PT35_PWM_STEPS - 1;
    PT35_REG(PT35_PWM2 + 0x00) = 1;                   // run
    palSetLineMode(PT35_BACKLIGHT_DIM, PAL_MODE_ALTERNATE_PWM);
}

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
    PT35_REG(PT35_PWM2 + 0x0c) = PT35_PWM_STEPS / 100 * (100 - pt35_brightness);
    writePin(PT35_BACKLIGHT_EN, pt35_blanked || pt35_user_off);
}

static void pt35_set_brightness(int percent) {
    pt35_brightness = percent < PT35_DARKEST ? PT35_DARKEST : percent > 100 ? 100 : percent;
    pt35_apply_brightness();
}

// A key changed it: Konsolos shows and remembers it.
static void pt35_brightness_key(int change) {
    pt35_set_brightness(pt35_brightness + change);
    uint8_t report[32] = {'P', '3', '5', 'L', pt35_brightness};
    raw_hid_send(report, sizeof report);
}

// Runs before matrix scanning starts. The screen and keyboard LED
// must not depend on matrix scan reaching a particular state, so set
// them directly here - same known-good values found by manual GPIO
// probing (screen on + bright + LED on).
void keyboard_pre_init_kb(void) {
    setPinOutput(PT35_BACKLIGHT_EN);
    pt35_pwm_init();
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
//   'L' 10-100 = brightness in percent; also sent to the Pi when a key changed it
//   'V'   = version query (version, light off, brightness), 'R' 0xA5 = reboot into the UF2 bootloader
void raw_hid_receive(uint8_t *data, uint8_t length) {
    if (length < 5 || data[0] != 'P' || data[1] != '3' || data[2] != '5') return;
    switch (data[3]) {
        case 'B':
            pt35_set_blanked(data[4] != 0);
            pt35_hold = (data[4] == 2);
            break;
        case 'L':
            pt35_set_brightness(data[4]);
            break;
        case 'V':
            data[4] = 3;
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
            pt35_brightness_key(10);
            return false;
        }
        if (keycode == PT35_BR_DOWN) {
            pt35_brightness_key(-10);
            return false;
        }
    }
    return process_record_user(keycode, record);
}
