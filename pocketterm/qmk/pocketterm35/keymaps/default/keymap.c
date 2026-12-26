// PocketTerm35 keymap - built from a manual GPIO matrix probe on
// 2026-07-02 (Waveshare never published this keyboard's firmware or
// matrix). 7 rows (GP10-GP16) x 10 cols (GP0-GP9).
#include QMK_KEYBOARD_H

// _MOUSE sits below _FN so holding Fn (e.g. Fn+M to toggle mouse mode
// back off) still takes priority while mouse mode is active.
enum layers {
    BASE,
    _MOUSE,
    _FN,
};

void keyboard_post_init_user(void) {
    debug_enable = true;
    debug_matrix = true;
    debug_keyboard = true;
    // Mouse mode on from power-up; Fn+M (TG below) still toggles it off.
    layer_on(_MOUSE);
}

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [BASE] = {
        //          col0        col1        col2        col3        col4        col5        col6        col7        col8        col9
        /*row0*/  { KC_1,      KC_2,       KC_3,       KC_4,       KC_5,       KC_6,       KC_7,       KC_8,       KC_9,       KC_0     },
        /*row1*/  { KC_Q,      KC_W,       KC_E,       KC_R,       KC_T,       KC_Y,       KC_U,       KC_I,       KC_O,       KC_P     },
        /*row2*/  { KC_A,      KC_S,       KC_D,       KC_F,       KC_G,       KC_H,       KC_J,       KC_K,       KC_L,       KC_BSPC  },
        /*row3*/  { KC_Z,      KC_X,       KC_C,       KC_V,       KC_B,       KC_N,       KC_M,       KC_SLSH,    KC_ENT,     KC_NO    },
        /*row4*/  { KC_TAB,    KC_CAPS,    KC_MINS,    KC_EQL,     KC_SCLN,    KC_QUOT,    KC_COMM,    KC_DOT,     KC_RSFT,    KC_NO    },
        /*row5*/  { MO(_FN),   KC_LCTL,    KC_LALT,    KC_ESC,     KC_SPC,     KC_ENT,     KC_RALT,    KC_LGUI,    MO(_FN),    KC_NO    },
        // X/Y/A/B send RetroArch's default keyboard-to-gamepad keys
        // (x/a/z/s) so emulators recognize them as a controller with
        // no config needed.
        /*row6*/  { KC_UP,     KC_LEFT,    KC_DOWN,    KC_RIGHT,   KC_PGUP,    KC_PGDN,    KC_S,       KC_A,       KC_Z,       KC_X     },
    },
    // Toggled on/off by Fn+M (TG(_MOUSE) below, replacing M's printed
    // ScrollLock legend). D-pad drives a real cursor, L/R scroll,
    // Select/Start click - everything else stays transparent so
    // typing still works normally while this is active.
    [_MOUSE] = {
        /*row0*/  { _______,   _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______  },
        /*row1*/  { _______,   _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______  },
        /*row2*/  { _______,   _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______  },
        /*row3*/  { _______,   _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______  },
        /*row4*/  { _______,   _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______  },
        /*row5*/  { _______,   _______,    _______,    KC_MS_BTN1, _______,    KC_MS_BTN2, _______,    _______,    _______,    _______  },
        /*row6*/  { KC_MS_UP,  KC_MS_LEFT, KC_MS_DOWN,  KC_MS_RIGHT, KC_MS_WH_UP, KC_MS_WH_DOWN, _______, _______,   _______,    _______  },
    },
    // Fn-layer bindings below match the blue legends printed on the
    // physical keycaps (read from product photos, since Waveshare
    // never documented them). Fn+Select is bound to QK_BOOT instead of
    // its printed PrtSc legend - deliberate, gives a software way into
    // the bootloader for future reflashes without hunting for the
    // physical BOOT button.
    [_FN] = {
        /*row0*/  { KC_F1,     KC_F2,      KC_F3,      KC_F4,      KC_F5,      KC_F6,      KC_F7,      KC_F8,      KC_F9,      KC_F10   },
        /*row1*/  { KC_ESC,    KC_MUTE,    KC_VOLD,    KC_VOLU,    KC_MPRV,    KC_MPLY,    KC_MNXT,    LGUI(KC_L), KC_F11,     KC_F12   },
        /*row2*/  { KC_GRV,    LSFT(KC_GRV), KC_BSLS,  LSFT(KC_BSLS), LSFT(KC_9), LSFT(KC_0), KC_LBRC,  KC_RBRC,    _______,    KC_DEL   },
        /*row3*/  { KC_INS,    KC_HOME,    KC_PWR,     KC_END,     KC_PGUP,    KC_PGDN,    TG(_MOUSE), _______,   _______,    KC_NO    },
        /*row4*/  { _______,   _______,    PT35_BR_DOWN, PT35_BR_UP, _______,  _______,    _______,    _______,    _______,    KC_NO    },
        /*row5*/  { _______,   _______,    _______,    QK_BOOT,    _______,    KC_PAUS,    _______,    _______,    _______,    KC_NO    },
        /*row6*/  { _______,   _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______  },
    },
};
