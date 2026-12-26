#!/usr/bin/env python3
"""PocketTerm35 touch bridge.

Polls the GT911 touch controller over I2C and injects multitouch events
via uinput. Needed because on this unit the GT911 INT line is not routed
to any Pi GPIO (verified by edge-monitoring all free header pins), so the
interrupt-driven kernel goodix driver can never deliver events.

I2C access uses combined write+read transactions (I2C_RDWR with repeated
start, like i2ctransfer). A plain write();read() with a STOP in between
locks up the GT911 and wedges the whole bus - do not "simplify" this.
"""
import ctypes
import fcntl
import os
import time

from evdev import UInput, AbsInfo, ecodes as e

I2C_DEV = "/dev/i2c-1"
ADDR = 0x5D
I2C_RDWR = 0x0707
I2C_M_RD = 0x0001
REG_STATUS = b"\x81\x4e"
REG_POINTS = b"\x81\x4f"  # point records: [track_id, xL, xH, yL, yH, szL, szH, rsv] x5
REG_ID = b"\x81\x40"
W, H = 640, 480
# Orientation correction if touches land mirrored/rotated:
SWAP_XY = False
FLIP_X = False
FLIP_Y = False
POLL_S = 0.02
SLOTS = 5


class i2c_msg(ctypes.Structure):
    _fields_ = [("addr", ctypes.c_uint16), ("flags", ctypes.c_uint16),
                ("len", ctypes.c_uint16),
                ("buf", ctypes.POINTER(ctypes.c_uint8))]


class i2c_rdwr_ioctl_data(ctypes.Structure):
    _fields_ = [("msgs", ctypes.POINTER(i2c_msg)),
                ("nmsgs", ctypes.c_uint32)]


fd = os.open(I2C_DEV, os.O_RDWR)


def xfer(wdata, rlen=0):
    """Combined-transaction write(+read) with repeated start."""
    nmsgs = 2 if rlen else 1
    msgs = (i2c_msg * nmsgs)()
    wbuf = (ctypes.c_uint8 * len(wdata)).from_buffer_copy(wdata)
    msgs[0] = i2c_msg(ADDR, 0, len(wdata),
                      ctypes.cast(wbuf, ctypes.POINTER(ctypes.c_uint8)))
    rbuf = None
    if rlen:
        rbuf = (ctypes.c_uint8 * rlen)()
        msgs[1] = i2c_msg(ADDR, I2C_M_RD, rlen,
                          ctypes.cast(rbuf, ctypes.POINTER(ctypes.c_uint8)))
    data = i2c_rdwr_ioctl_data(
        ctypes.cast(msgs, ctypes.POINTER(i2c_msg)), nmsgs)
    fcntl.ioctl(fd, I2C_RDWR, data)
    return bytes(rbuf) if rlen else None


pid = xfer(REG_ID, 3)
print(f"GT911 online, product id: {pid!r}", flush=True)

cap = {
    e.EV_KEY: [e.BTN_TOUCH],
    e.EV_ABS: [
        (e.ABS_X, AbsInfo(0, 0, W - 1, 0, 0, 0)),
        (e.ABS_Y, AbsInfo(0, 0, H - 1, 0, 0, 0)),
        (e.ABS_MT_SLOT, AbsInfo(0, 0, SLOTS - 1, 0, 0, 0)),
        (e.ABS_MT_TRACKING_ID, AbsInfo(0, 0, 65535, 0, 0, 0)),
        (e.ABS_MT_POSITION_X, AbsInfo(0, 0, W - 1, 0, 0, 0)),
        (e.ABS_MT_POSITION_Y, AbsInfo(0, 0, H - 1, 0, 0, 0)),
    ],
}
ui = UInput(cap, name="PocketTerm35 Touchscreen",
            input_props=[e.INPUT_PROP_DIRECT])
print("uinput touchscreen created", flush=True)

slots = {}      # slot index -> GT911 track id
next_tid = 0
errors = 0


def transform(x, y):
    if SWAP_XY:
        x, y = y, x
    if FLIP_X:
        x = W - 1 - x
    if FLIP_Y:
        y = H - 1 - y
    return x, y


while True:
    time.sleep(POLL_S)
    try:
        st = xfer(REG_STATUS, 1)[0]
        if not st & 0x80:
            errors = 0
            continue
        n = st & 0x0F
        pts = {}
        if n:
            raw = xfer(REG_POINTS, 8 * min(n, SLOTS))
            for i in range(min(n, SLOTS)):
                b = raw[8 * i:8 * i + 8]
                pts[b[0]] = transform(b[1] | (b[2] << 8),
                                      b[3] | (b[4] << 8))
        xfer(REG_STATUS + b"\x00")
        errors = 0
    except OSError as ex:
        errors += 1
        if errors in (5, 50, 500):
            print(f"I2C errors x{errors}: {ex}", flush=True)
        time.sleep(min(5, 0.1 * errors))
        continue

    for s, tid in list(slots.items()):
        if tid not in pts:
            ui.write(e.EV_ABS, e.ABS_MT_SLOT, s)
            ui.write(e.EV_ABS, e.ABS_MT_TRACKING_ID, -1)
            del slots[s]
    for tid, (x, y) in pts.items():
        s = next((k for k, v in slots.items() if v == tid), None)
        if s is None:
            s = next(i for i in range(SLOTS) if i not in slots)
            slots[s] = tid
            next_tid = (next_tid + 1) % 65536
            ui.write(e.EV_ABS, e.ABS_MT_SLOT, s)
            ui.write(e.EV_ABS, e.ABS_MT_TRACKING_ID, next_tid)
        else:
            ui.write(e.EV_ABS, e.ABS_MT_SLOT, s)
        ui.write(e.EV_ABS, e.ABS_MT_POSITION_X, x)
        ui.write(e.EV_ABS, e.ABS_MT_POSITION_Y, y)
    if pts:
        fx, fy = next(iter(pts.values()))
        ui.write(e.EV_KEY, e.BTN_TOUCH, 1)
        ui.write(e.EV_ABS, e.ABS_X, fx)
        ui.write(e.EV_ABS, e.ABS_Y, fy)
    elif not slots:
        ui.write(e.EV_KEY, e.BTN_TOUCH, 0)
    ui.syn()
