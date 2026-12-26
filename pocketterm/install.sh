#!/bin/sh
# PocketTerm35 with the QMK keyboard: touch, light and sleep. Run as root.
set -e; cd "$(dirname "$0")"
install -m755 pocketterm-touchd.py pocketterm-backlightd.py pocketterm-light pocketterm-may-sleep /usr/local/bin/
install -m644 pocketterm-touch.service pocketterm-backlight.service /etc/systemd/system/
install -D -m755 system-sleep /usr/lib/systemd/system-sleep/pocketterm
install -D -m644 logind.conf /etc/systemd/logind.conf.d/60-pocketterm.conf
printf 'i2c-dev\nuinput\n' > /etc/modules-load.d/pocketterm.conf
systemctl daemon-reload; systemctl enable --now pocketterm-touch.service pocketterm-backlight.service
systemctl reload systemd-logind
