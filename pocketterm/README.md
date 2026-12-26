# Konsolos on the PocketTerm35 (Raspberry Pi 5)

This branch adds to [Konsolos](https://github.com/Zaryob/Konsolos):

- **Sleep** and **Awake** in the quick settings (Awake goes round: off, awake = no sleep but the screen saver, caffeine = neither), and sleep some time after the screen went off (Settings → Screen).
- A **mouse cursor**, for keyboards with a mouse mode.
- Touch and typing in **Firefox**: input times on the monotonic clock, and events for every keyboard and touch device of a program.
- **Kâtip with Claude or your own server** instead of the local model: it answers questions, sees the last command of the terminal, and does harmless things at once (open an app, volume, brightness, music, awake, sleep, lock). Commands, web pages, restart and shutdown are only suggested. Tap its name to change the model.
- **Brightness** in the quick settings and on Fn with + and -, with the QMK keyboard.
- Hidden windows do not draw: Firefox behind the home screen no longer costs power (3.6 W before, 2.3 W now; Pi 5 without the screen light).
- Outline icons for apps from the store (`icon` and `color` in `~/.config/konsolos/store.json`).

In this folder, installed with `sudo ./install.sh`:

| File | What it does |
|---|---|
| `pocketterm-touchd.py` | reads the GT911 touch chip by polling; its interrupt line does not work reliably |
| `pocketterm-backlightd.py`, `pocketterm-light` | keyboard firmware turns the screen light off with the screen and in sleep |
| `system-sleep`, `logind.conf` | light and touch around a sleep; a short press of the power button sleeps |
| `konsolos-ai`, `konsolos-ai.service` | the bridge between Kâtip and Claude or an OpenAI-compatible server |
| `pocketpi-power` | what the Pi uses, in watts, and which programs are at work |
| `70-pocketterm-keyboard.rules` | lets the user at the screen set the brightness |
| `pocketterm-may-sleep` | no automatic sleep during SSH sessions, installs or AI coding agents at work |
| `qmk/pocketterm35` | QMK keyboard firmware; keymap `konsolos` has the game buttons first, Fn+M is mouse mode |

Sleep needs kernel 6.18.66 or newer, a bootloader from December 2026 and `POWER_OFF_ON_HALT=1`.

## Kâtip

`~/.local/share/konsolos/assistant/backend` holds `claude` (needs Claude Code, signed in) or `server`; without the file Kâtip uses the local model.
The server goes into `~/.config/konsolos/ai.json`:

```json
{"claude_model": "sonnet", "server_url": "https://example.org/v1", "server_model": "name"}
```

What you ask, facts about the device and the last command with its output are sent to the chosen model.
