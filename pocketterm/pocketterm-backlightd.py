#!/usr/bin/env python3
"""Switch the PocketTerm35 backlight off while the desktop has the screen blanked.

The panel keeps glowing when HDMI goes idle, because the backlight is wired to
the RP2040. This watches the DRM power state and tells the keyboard firmware
over raw HID. The firmware relights by itself on any key press, or 20 s after
the last "off" message, so a crash here cannot leave the screen dark.
"""
import glob
import os
import signal
import sys
import time

DPMS = "/sys/class/drm/card*-HDMI-A-1/dpms"
POLL_S = 0.3
REFRESH_S = 5


def find_dev():
    for h in glob.glob("/sys/class/hidraw/hidraw*"):
        try:
            ue = open(h + "/device/uevent").read().upper()
            rd = open(h + "/device/report_descriptor", "rb").read()
        except OSError:
            continue
        if "0000FEED:00007435" in ue and rd.startswith(b"\x06\x60\xff"):
            return "/dev/" + os.path.basename(h)
    return None


def send(cmd, arg):
    dev = find_dev()
    if not dev:
        return False
    try:
        fd = os.open(dev, os.O_RDWR)
        try:
            os.write(fd, b"\0" + (b"P35" + cmd + bytes([arg])).ljust(32, b"\0"))
        finally:
            os.close(fd)
        return True
    except OSError:
        return False


def screen_off():
    for p in glob.glob(DPMS):
        try:
            return open(p).read().strip() == "Off"
        except OSError:
            pass
    return False


def quit_(*_):
    send(b"B", 0)
    sys.exit(0)


signal.signal(signal.SIGTERM, quit_)
signal.signal(signal.SIGINT, quit_)
blank, last = None, 0.0
while True:
    off = screen_off()
    now = time.monotonic()
    if off != blank or (off and now - last >= REFRESH_S):
        ok = send(b"B", int(off))
        if off != blank:
            print(f"screen {'off' if off else 'on'}: backlight message {'sent' if ok else 'not sent'}", flush=True)
        blank, last = off, now
    time.sleep(POLL_S)
