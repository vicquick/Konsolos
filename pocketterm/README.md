# Konsolos on the PocketTerm35 (Raspberry Pi 5)

This branch adds to [Konsolos](https://github.com/Zaryob/Konsolos):

- **Sleep** and **Awake** in the quick settings (Awake goes round: off, awake = no sleep but the screen saver, caffeine = neither), and sleep some time after the screen went off (Settings → Screen).
- A **mouse cursor**, for keyboards with a mouse mode.
- Touch and typing in **Firefox**: input times on the monotonic clock, and events for every keyboard and touch device of a program.
- Outline icons for apps from the store (`icon` and `color` in `~/.config/konsolos/store.json`).

In this folder, installed with `sudo ./install.sh`:

| File | What it does |
|---|---|
| `pocketterm-touchd.py` | reads the GT911 touch chip by polling; its interrupt line does not work reliably |
| `pocketterm-backlightd.py`, `pocketterm-light` | keyboard firmware turns the screen light off with the screen and in sleep |
| `system-sleep`, `logind.conf` | light and touch around a sleep; a short press of the power button sleeps |
| `pocketterm-may-sleep` | no automatic sleep during SSH sessions, installs or AI coding agents at work |
| `qmk/pocketterm35` | QMK keyboard firmware; keymap `konsolos` has the game buttons first, Fn+M is mouse mode |

Sleep needs kernel 6.18.66 or newer, a bootloader from December 2026 and `POWER_OFF_ON_HALT=1`.
