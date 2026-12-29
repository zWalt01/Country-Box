#!/usr/bin/env python3
"""Country-Box: recomp/patches_dkcr.py on a made-up main holding one of each patched instruction. It is lifted by the
real generator, compiled and run with the set off (the game's own values) and on (120 fps). No game files needed.
  python3 core/tests/dkcr120_check.py [clang]      # needs capstone and numpy, as the generator does"""
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

CORE = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(CORE / 'recomp'))
import gen  # noqa: E402
import numpy as np  # noqa: E402
import patches  # noqa: E402
import patches_dkcr  # noqa: E402
from module import Module  # noqa: E402

BASE, TEXT, MOD0 = 0x7000000000, 0, 0x2000
code, at = [0xd503201f, MOD0], {}   # an NSO's text begins with a word and the offset of its MOD0


def emit(*words, name=None):
    if name:
        at.setdefault(name, []).append(BASE + TEXT + 4 * len(code))
    code.extend(words)


def store(reg, slot, fp=False):   # str w<reg> / s<reg>, [x1, #4 * slot]
    emit((0xbd000000 if fp else 0xb9000000) | slot << 10 | 1 << 5 | reg)




def load(reg, off):   # ldr d<reg>, [x3, #off]
    emit(0xfd400000 | (off // 8) << 10 | 3 << 5 | reg)


def assemble(zword):
    """The fake function for the version whose z move is zword."""
    del code[2:]
    at.clear()
    this, _, dst = patches_dkcr.PHYS_LAYOUTS[zword]
    for slot, v in enumerate(patches_dkcr.STEPS):
        emit(0x52800000 | (v & 0xffff) << 5, 0x72a00000 | (v >> 16) << 5, name='steps')
        store(0, slot)
    emit(0x52a84e00, name='hz'); store(0, 4)
    emit(0x1e2a1000, name='fast_min'); store(0, 5, True)
    emit(0x1e229000, name='fast_max'); store(0, 6, True)
    emit(0xbd43f50f, name='force_dt'); store(15, 7, True)
    emit(0x52a862c8, name='force_div'); store(8, 8)
    emit(0x52800029, name='sequence_wrap'); store(9, 9); store(8, 10, True)
    emit(0x1e220821, name='anim_start'); store(1, 11, True)

    # the player physics moves: `this` from x3, the speeds, the step and the gravity from its buffer
    emit(0xaa0303e0 | this)   # mov x19 / x20, x3
    for reg, off in ((0, 0x100), (1, 0x108), (2, 0x110), (8, 0x118)):
        load(reg, off)

    def move_z():
        emit(zword, name='move_z'); store(dst, 12, True)

    def move_xy():
        emit(0x0f819000, name='move_xy'); emit(0xfd000000 | 7 << 10 | 1 << 5)   # str d0, [x1, #56]

    for move in ((move_z, move_xy) if dst == 2 else (move_xy, move_z)):   # the game's order
        move()
    emit(0xd65f03c0)


HARNESS = r'''
#include <stdio.h>
#include "fn.c"
uint8_t rt_patch_on[1];
%s
static uint32_t bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
int main(void) {
    for (int on = 0; on < 2; on++) {
        static uint8_t trig[0x400], timer[0x44], phys[0x128];
        uint32_t out[16] = {0};
        float step = 1.0f / (on ? 120 : 60), t = 361 * (1.0f / 120);   // an odd 120 Hz frame: between two of 60
        memcpy(trig + 0x3f4, &step, 4);
        memcpy(timer + 0x28, &t, 4);
        uint32_t end = bits(3.0f);
        memcpy(timer + 0x20, &end, 4);
        timer[0x40] = 1;
        float speed[2] = {3, 4}, dt = step, z = 5, g = -10, pull[3] = {1, 2, 3};
        memcpy(phys + FORCE, pull, 12);
        memcpy(phys + 0x100, speed, 8);
        memcpy(phys + 0x108, &dt, 4);
        memcpy(phys + 0x110, &z, 4);
        memcpy(phys + 0x118, &g, 4);
        Cpu c = {0};
        c.x[3] = (uintptr_t)phys;
        c.x[1] = (uintptr_t)out, c.x[8] = (uintptr_t)trig, c.x[19] = (uintptr_t)timer;
        c.v[8] = bits(0.5f), c.v[1] = bits(1.0f), c.v[2] = bits(4.7e-8f);
        rt_patch_on[0] = (uint8_t)on;
        %s(&c);
        for (int i = 0; i < 16; i++) printf("%%08x ", out[i]);
        printf("\n");
    }
}
'''


def f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def moves(on):
    n = np.float32
    dt = n(1) / n(120 if on else 60)
    k = dt * n(.5) if on else n(0)
    x, y, z = (n(3) - n(1) * k) * dt, (n(4) - (n(-10) + n(2)) * k) * dt, (n(5) - n(3) * k) * dt
    return [f(z), 0, f(x), f(y)]


def check(cc, zword):
    assemble(zword)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        text = b''.join(struct.pack('<I', w) for w in code)
        head = bytearray(0x100)
        rodata = b'MOD0' + struct.pack('<6i', *[0x40] * 6) + bytes(0x80)   # an empty dynamic section
        head[:4] = b'NSO0'
        segments = [(TEXT, text), (MOD0, rodata), (0x3000, bytes(16))]
        off = len(head)
        for i, (mem, data) in enumerate(segments):
            struct.pack_into('<III', head, 0x10 + 16 * i, off, mem, len(data))
            struct.pack_into('<I', head, 0x60 + 4 * i, len(data))
            off += len(data)
        head[0x40:0x50] = bytes.fromhex('AB' * 16)
        (tmp / 'main').write_bytes(bytes(head) + b''.join(d for _, d in segments))
        patches_dkcr.BUILDS['AB' * 16] = {k: (v if k == 'steps' else v[0]) for k, v in at.items()}
        mod = Module('main', tmp / 'main', BASE, 'c')
        mods = [('main', BASE, 0x4000)]
        table = patches_dkcr.table(tmp / 'main', mods, lambda off: mod.word(BASE + off))
        entry = BASE + TEXT + 8
        e = gen.Emitter(mod, {entry}, table.for_module('main', BASE))
        (tmp / 'fn.c').write_text(gen.chunk_text('main', 0, e, [(entry, BASE + TEXT + 4 * len(code))]))
        stubs = 'volatile int g_fnprof; uint8_t g_fnhook[0x10000]; int rt_entry(uint64_t a, void *c) { (void)a; (void)c; return 0; }'
        force = patches_dkcr.PHYS_LAYOUTS[zword][1]
        source = (HARNESS % (stubs, gen.fname(entry))).replace('FORCE', str(force))
        (tmp / 'h.c').write_text(source)
        subprocess.run([cc, '-std=gnu2x', '-O2', '-mavx2', '-mfma', '-mf16c', '-D_GNU_SOURCE', '-I', str(CORE / 'runtime'),
                        '-I', str(tmp), str(tmp / 'h.c'), '-o', str(tmp / 'h'), '-lm'], check=True)
        out = subprocess.run([str(tmp / 'h')], capture_output=True, text=True, check=True).stdout.split('\n')
    off, on = ([int(x, 16) for x in line.split()] for line in out[:2])
    s = patches_dkcr.STEPS
    want_off = [*s, f(60), f(.25), f(5), f(1 / 60), f(150), 1, f(.5), f(1.0 * 4.7e-8), *moves(False)]
    want_on = [*(v - 0x00800000 for v in s), f(120), f(.125), f(2.5), f(1 / 60), f(300), 0, f(3.0) - 1, 0, *moves(True)]
    assert off == want_off, ('off', [hex(x) for x in off], [hex(x) for x in want_off])
    assert on == want_on, ('on', [hex(x) for x in on], [hex(x) for x in want_on])
    # a word that is not the expected instruction stops the generator
    try:
        patches_dkcr.sites('AB' * 16, lambda o: 0xd503201f)
    except patches.PatchError:
        pass
    else:
        raise AssertionError('a wrong instruction was accepted')


def main():
    cc = sys.argv[1] if len(sys.argv) > 1 else 'clang'
    for zword in patches_dkcr.PHYS_LAYOUTS:   # 1.1.0's layout and 1.0.0's
        check(cc, zword)
    print('dkcr120_check: passed')


if __name__ == '__main__':
    main()
