#!/usr/bin/env python3
"""Makes one Thumby Color firmware .uf2 holding Mote OS and Mote games, ready to use.

    make_firmware.py <firmware_mote_os.uf2> <out.uf2> <game.mote> [game.mote ...]

The standalone Mote OS (firmware_mote_os.uf2 of github.com/austinio7116/mote) has no games built in:
its launcher lists the games in a store in flash, which `mote push` fills over USB. This writes
that store straight into the .uf2 instead, so flashing it (or opening it in a Thumby Color
emulator) gives Mote with the games already installed, the same as pushing each of them.

The store, as os/device/mote_store.c keeps it:
  flash 0x80000   a 4 KB catalog: magic 'MST1', count, next_free, pad, then up to 56 entries of
                  name[20] (the .mote file name without .mote, as `mote push` names it),
                  offset (absolute flash offset of the image) and size; the rest of the block 0xFF
  flash 0x81000.. the .mote images, each starting on a 4 KB boundary

The OS's own blocks are copied as they are. The new blocks carry the same family (RP2350 Arm
secure), and every block of that family is numbered again so the file counts as one download.
"""
import os
import struct
import sys

UF2_MAGIC0, UF2_MAGIC1, UF2_MAGIC_END = 0x0A324655, 0x9E5D5157, 0x0AB16F30
UF2_FLAG_FAMILY = 0x00002000
FAMILY_RP2350_ARM_S = 0xE48BFF59
XIP_BASE = 0x10000000

STORE_OFF = 0x80000
STORE_MAGIC = 0x3153544D  # 'MST1'
STORE_MAX = 56
NAME_MAX = 20
BLOCK = 4096
GAME_MAX = 0x100000
FLASH_TOTAL = 16 * 1024 * 1024
# Mote's own save slots take the top of the flash (see mote_plat_device.c), the store stays below
SAVE_AREA = 64 * 1024


def read_uf2(path):
    data = open(path, "rb").read()
    if len(data) % 512:
        sys.exit("%s: not a UF2 file (size is not a multiple of 512)" % path)
    blocks = []
    for i in range(0, len(data), 512):
        b = data[i:i + 512]
        m0, m1, flags, addr, size, no, num, fam = struct.unpack_from("<8I", b)
        if m0 != UF2_MAGIC0 or m1 != UF2_MAGIC1 or struct.unpack_from("<I", b, 508)[0] != UF2_MAGIC_END:
            sys.exit("%s: block %d is not a UF2 block" % (path, i // 512))
        blocks.append({"flags": flags, "addr": addr, "size": size, "family": fam,
                       "no": no, "num": num, "payload": b[32:32 + size]})
    return blocks


def uf2_block(flags, addr, payload, no, num, family):
    b = struct.pack("<8I", UF2_MAGIC0, UF2_MAGIC1, flags, addr, len(payload), no, num, family)
    b += payload + b"\x00" * (476 - len(payload))
    b += struct.pack("<I", UF2_MAGIC_END)
    return b


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    base, out, games = sys.argv[1], sys.argv[2], sys.argv[3:]
    if len(games) > STORE_MAX:
        sys.exit("the store holds at most %d games" % STORE_MAX)

    blocks = read_uf2(base)
    os_blocks = [b for b in blocks if b["family"] == FAMILY_RP2350_ARM_S]
    if not os_blocks:
        sys.exit("%s: no RP2350 Arm blocks, is this the Mote OS firmware?" % base)
    os_end = max(b["addr"] + b["size"] for b in os_blocks) - XIP_BASE
    if os_end > STORE_OFF:
        sys.exit("%s: the OS reaches 0x%X, into the game store at 0x%X" % (base, os_end, STORE_OFF))

    # the store: catalog, then the images
    image = bytearray()
    entries = []
    next_free = STORE_OFF + BLOCK
    names = set()
    for path in games:
        name = os.path.splitext(os.path.basename(path))[0]
        if len(name.encode("ascii")) > NAME_MAX - 1:
            sys.exit("%s: the name is longer than %d characters" % (path, NAME_MAX - 1))
        if name in names:
            sys.exit("%s: a game named %s is already in" % (path, name))
        names.add(name)
        data = open(path, "rb").read()
        if not data or len(data) > GAME_MAX:
            sys.exit("%s: %d bytes, a game has to be 1 to %d" % (path, len(data), GAME_MAX))
        aligned = (len(data) + BLOCK - 1) & ~(BLOCK - 1)
        if next_free + aligned > FLASH_TOTAL - SAVE_AREA:
            sys.exit("the games do not fit the flash")
        entries.append((name, next_free, len(data)))
        pad = next_free - (STORE_OFF + BLOCK) - len(image)
        image += b"\xFF" * pad + data
        next_free += aligned
        print("  %-20s 0x%06X  %7d bytes" % (name, entries[-1][1], len(data)))

    cat = struct.pack("<4I", STORE_MAGIC, len(entries), next_free, 0)
    for name, off, size in entries:
        cat += name.encode("ascii").ljust(NAME_MAX, b"\x00") + struct.pack("<2I", off, size)
    cat = cat.ljust(BLOCK, b"\xFF")
    store = cat + bytes(image)
    store += b"\xFF" * ((-len(store)) % 256)

    # every Arm block numbered again: the OS's first, then the store's, in address order
    store_blocks = [{"flags": UF2_FLAG_FAMILY, "addr": XIP_BASE + STORE_OFF + i, "size": 256,
                     "family": FAMILY_RP2350_ARM_S, "payload": store[i:i + 256]}
                    for i in range(0, len(store), 256)]
    arm = os_blocks + store_blocks
    n = 0
    with open(out, "wb") as f:
        # Blocks of other families (picotool's RP2350-E10 workaround block, which leads the file)
        # keep their place and their own numbering; the Arm ones follow, numbered again
        for b in blocks:
            if b["family"] != FAMILY_RP2350_ARM_S:
                f.write(uf2_block(b["flags"], b["addr"], b["payload"], b["no"], b["num"], b["family"]))
                n += 1
        for i, b in enumerate(arm):
            f.write(uf2_block(b["flags"], b["addr"], b["payload"], i, len(arm), b["family"]))
            n += 1
    print("%s: Mote OS (%d KB) and %d games, %d KB of store, %d blocks"
          % (out, os_end // 1024, len(entries), len(store) // 1024, n))


if __name__ == "__main__":
    main()
