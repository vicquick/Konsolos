#pragma once

#include "quantum.h"

// Repurposed pins on this board (measured 2026-07-02, not part of the
// key matrix - excluded from matrix_pins in keyboard.json):
#define PT35_BACKLIGHT_EN GP21   // low = screen on
#define PT35_BACKLIGHT_DIM GP20  // PWM: 0 = brightest, 255 = dimmest (measured)
#define PT35_LED GP22            // high = on

enum pt35_keycodes {
    PT35_BR_UP = QK_KB_0,
    PT35_BR_DOWN,
    PT35_SCREEN, // backlight off/on
    PT35_BOOT,   // hold 5 s: UF2 bootloader
};
