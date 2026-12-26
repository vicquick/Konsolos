#!/bin/sh
# PocketTerm35 with the QMK keyboard: touch, light and sleep. Run as root.
set -e; cd "$(dirname "$0")"
install -m755 pocketterm-touchd.py pocketterm-backlightd.py pocketterm-light pocketterm-may-sleep konsolos-ai pocketpi-power /usr/local/bin/
install -m644 pocketterm-touch.service pocketterm-backlight.service /etc/systemd/system/
install -D -m644 konsolos-ai.service /etc/systemd/user/konsolos-ai.service
install -D -m644 70-pocketterm-keyboard.rules /etc/udev/rules.d/70-pocketterm-keyboard.rules
udevadm control --reload
udevadm trigger --subsystem-match=hidraw
install -D -m755 system-sleep /usr/lib/systemd/system-sleep/pocketterm
install -D -m644 logind.conf /etc/systemd/logind.conf.d/60-pocketterm.conf
printf 'i2c-dev\nuinput\n' > /etc/modules-load.d/pocketterm.conf
systemctl daemon-reload; systemctl enable --now pocketterm-touch.service pocketterm-backlight.service
systemctl reload systemd-logind
