// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// Double tap reset to go into bootloader:
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 200

// Flash boot2 stage matching the chip on this board - proven reliable
// across many flash/reboot cycles with the hand-written GPIO probe
// firmware used to map this keyboard's matrix.
#define RP2040_FLASH_W25X10CL

// Crucial to the function of the keyboard when the Pi is off. Ignores USB
#define NO_USB_STARTUP_CHECK

// No diodes in this matrix (measured: pull-up scan, single connection
// per key) - ghosting on 3+ simultaneous keys in same row/col is
// expected and acceptable.
#define MATRIX_HAS_GHOST
