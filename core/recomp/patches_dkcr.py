# Country-Box: experimental 120 fps for Donkey Kong Country Returns HD 1.0.0 and 1.1.0.
# The sites, what each one is for and the replacement logic are ported from Unbarreled tools/patches_dkcr.py and
# runtime/game_addresses/patches_dkcr{,_v1_0_0}.h (https://github.com/williamlavant7-dev/Unbarreled),
# MIT, Copyright (c) 2026 Peiikai (LAS Recomp), Copyright (c) 2026 the Unbarreled authors.
# The player physics sites (barrel shots and jump arcs at 120) are from Unbarreled pull request #70 (issue #69).
"""The game moves its world a fixed step a frame, loaded from constants, so a faster display clock alone speeds it up.
At 120 fps every one of those steps is halved, and the few mechanics that count frames are kept at their 60 Hz pace.
The result is a patches.Table (set dkcr120, switched by Video > Frame rate or CB_DKCR_120). Every site is checked
against the word the game has there, and a mismatch stops the generator."""
import patches

SET = ('dkcr120', 'CB_DKCR_120', 0)
GUEST_BASE = 0x7000000000   # Unbarreled's addresses are absolute, with main at this base

# main's build ID (NSO header 0x40..0x50) -> the addresses
BUILDS = {
    '991ECCF3339153E469F15936FAC59C52': {   # 1.1.0
        'steps': [0x700234b424, 0x70027a92ac, 0x70027a9430, 0x70027fa200, 0x70029663e8, 0x7002a669b0, 0x7002b67f98,
                  0x7002c86c70, 0x7002c86cc4, 0x7002c86fb0, 0x7002c87b28, 0x7002d6fca0, 0x7002d6fd0c, 0x70027a9230,
                  0x70027a9360, 0x7002966518, 0x700242b1e0, 0x700245f380, 0x7002487238, 0x7002594be0, 0x70026724d4,
                  0x7002ad1994, 0x7002beef48, 0x7002cb6e44, 0x7002cb7508, 0x7002d3d18c],
        'hz': 0x70027fa988,
        'fast_min': 0x7002b56fb4, 'fast_max': 0x7002b56fcc,
        'force_dt': 0x7002cae3d0, 'force_div': 0x7002cae8b4,
        'sequence_wrap': 0x7002c87020, 'anim_start': 0x7002aa6d80,
        'move_xy': 0x70029c8708, 'move_z': 0x70029c8700,
    },
    '8AC516E8A5D2564B8A2DFC11D3907B9F': {   # 1.0.0
        'steps': [0x7001ee3d84, 0x70023383ec, 0x7002338570, 0x7002386bd0, 0x700238733c, 0x70024eaf3c, 0x70025de7e0,
                  0x70026e3698, 0x70027f6b90, 0x70027f6be4, 0x70027f6ed0, 0x70027f7b18, 0x70028d5af0, 0x70028d5b4c,
                  0x7002338370, 0x70023384a0],
        'hz': None,   # 1.1.0 only
        'fast_min': 0x70026d294c, 'fast_max': 0x70026d295c,
        'force_dt': 0x700281cfa0, 'force_div': 0x700281d484,
        'sequence_wrap': 0x70027f6f40, 'anim_start': 0x70025f9250,
        'move_xy': 0x700254a88c, 'move_z': 0x700254a894,
    },
}
# 1/60 s, 1/30 s (the game's 30 Hz mode), 1.7/60 s (Turbo), 0.0167 s (a cable's impulse time)
STEPS = (0x3c888889, 0x3d088889, 0x3ce81b50, 0x3c88ce70)

# A looping SequenceTimer with snap_to_60 (str s8 new time, [x19+0x28] time reached) wraps on a 60 Hz frame and starts
# at that frame's parity, as at 60; in between it runs on, held just short of its end (9-7's pistons).
SEQUENCE_WRAP_C = (
    'c->x[9] = 1; if (LD8(c->x[19] + 0x40)) { uint32_t u = LD32(c->x[19] + 0x28), m = LD32(c->x[19] + 0x20); '
    'float t, s; memcpy(&t, &u, 4); long n = (long)(t * 120.0f + 0.5f); '
    'if (n % 2) { c->v[8] = m && !(m >> 31) ? m - 1 : u; c->x[9] = 0; } '
    'else { s = (float)((n / 2) & 1) / 60.0f; memcpy(&u, &s, 4); c->v[8] = u; } }')
# fmul s1, s1, s2 (frames into the part an AnimNodeSequence starts it at): a rounding error past 0 is 0, or the event
# on the first frame never fires (9-7's fire had no hitbox)
ANIM_START_C = (
    '{ uint32_t u = (uint32_t)c->v[1], k = (uint32_t)c->v[2]; float f, s; memcpy(&f, &u, 4); memcpy(&s, &k, 4); '
    'f *= s; if (f > 0.0f && f < 1e-3f) f = 0.0f; memcpy(&u, &f, 4); c->v[1] = u; }')


# dk3ds.PhysicsHelper.Update moves a player by speed * step, then adds gravity and forces to the speed, so an arc's
# height depends on the step: at 120 it ran a * t / 240 lower than the 60 Hz one the game is tuned for (3-1's barrel
# shot missed). Each move takes the frame's pull times half the difference of the two steps (1/60 - 1/120) off the
# speed. s1 holds the step, s8 the gravity. The z move's word tells the helper's layout:
# word -> (register of `this`, offset of m_force, destination of the z move)
PHYS_LAYOUTS = {0x1e210842: (19, 0x38, 2),    # 1.1.0: fmul s2, s2, s1
                0x1e210841: (20, 0x20, 1)}    # 1.0.0: fmul s1, s2, s1


def move_xy_c(this, force):   # fmul v0.2s, v0.2s, v1.s[0]
    return ('{ uint32_t u = (uint32_t)c->v[1], ux = (uint32_t)c->v[0], uy = (uint32_t)(c->v[0] >> 32), '
            f'ug = (uint32_t)c->v[8], fx = LD32(c->x[{this}] + {force:#x}), fy = LD32(c->x[{this}] + {force + 4:#x}); '
            'float dt, x, y, g, ax, ay; memcpy(&dt, &u, 4); memcpy(&x, &ux, 4); memcpy(&y, &uy, 4); '
            'memcpy(&g, &ug, 4); memcpy(&ax, &fx, 4); memcpy(&ay, &fy, 4); float k = dt * 0.5f; '
            'x -= ax * k; y -= (g + ay) * k; x *= dt; y *= dt; memcpy(&ux, &x, 4); memcpy(&uy, &y, 4); '
            'c->v[0] = (__uint128_t)(((uint64_t)uy << 32) | ux); }')


def move_z_c(this, force, dst):
    return ('{ uint32_t u = (uint32_t)c->v[1], uz = (uint32_t)c->v[2], '
            f'fz = LD32(c->x[{this}] + {force + 8:#x}); float dt, z, az; '
            'memcpy(&dt, &u, 4); memcpy(&z, &uz, 4); memcpy(&az, &fz, 4); float k = dt * 0.5f; '
            f'z -= az * k; z *= dt; memcpy(&uz, &z, 4); c->v[{dst}] = uz; }}')


def sites(build, word):
    """{module offset: (replacement, original word)} for the build; word(offset) reads main."""
    out = {}

    def site(addr, ok, repl):
        off = addr - GUEST_BASE
        w = word(off)
        if not ok(w):
            raise patches.PatchError(f'dkcr120: main+{off:#x} has {w:08x}, not the instruction the patch expects')
        out[off] = (repl(w), w)

    a = BUILDS[build]
    for addr in a['steps']:
        lo, hi = word(addr - GUEST_BASE), word(addr - GUEST_BASE + 4)
        value = ((hi >> 5) & 0xffff) << 16 | ((lo >> 5) & 0xffff)
        # mov wR, #lo ; movk wR, #hi, lsl #16. Halving a float lowers its exponent by one: only the movk changes
        site(addr + 4, lambda w: (lo & 0xffe00000) == 0x52800000 and (w & 0xffe00000) == 0x72a00000
             and (w & 31) == (lo & 31) and value in STEPS, lambda w: [w - (0x80 << 5)])
    if a['hz']:   # mov wR, #60.0 -> #120.0 (frames a second)
        site(a['hz'], lambda w: (w & 0xffffffe0) == 0x52a84e00, lambda w: [0x52a85e00 | w & 31])
    # a platform moving more than this a frame pushes instead of carrying: half the move a frame
    site(a['fast_min'], lambda w: w == 0x1e2a1000, lambda w: [0x1e281000])   # fmov s0, #0.25 -> #0.125
    site(a['fast_max'], lambda w: w == 0x1e229000, lambda w: [0x1e209000])   # fmov s0, #5.0 -> #2.5
    # a force-field push has no frame step: it works with a 60 Hz frame's step and twice the divisor
    site(a['force_dt'], lambda w: w == 0xbd43f50f, lambda w: [w, 0x1e2f29ef])   # ldr s15 ; fadd s15, s15, s15
    site(a['force_div'], lambda w: w == 0x52a862c8, lambda w: [0x52a872c8])    # mov w8, #150.0 -> #300.0
    site(a['sequence_wrap'], lambda w: w == 0x52800029, lambda w: [('c', SEQUENCE_WRAP_C)])
    site(a['anim_start'], lambda w: w == 0x1e220821, lambda w: [('c', ANIM_START_C)])
    z = word(a['move_z'] - GUEST_BASE)
    if z not in PHYS_LAYOUTS:
        raise patches.PatchError(f'dkcr120: main has {z:08x} at the z move, not the instruction the patch expects')
    this, force, dst = PHYS_LAYOUTS[z]
    site(a['move_xy'], lambda w: w == 0x0f819000, lambda w: [('c', move_xy_c(this, force))])
    site(a['move_z'], lambda w: w == z, lambda w: [('c', move_z_c(this, force, dst))])
    return out


def build_of(main_path):
    """The build ID of an NSO, when it is one of BUILDS; else None."""
    with open(main_path, 'rb') as f:
        head = f.read(0x50)
    build = head[0x40:0x50].hex().upper()
    return build if build in BUILDS else None


def table(main_path, mods, word):
    """The patches.Table for this main, or None when it is not a Returns HD build the sites are known for.
    mods: layout() output; word(offset): the instruction at a module offset of main."""
    build = build_of(main_path)
    if not build:
        return None
    found = {off: (0, repl, orig) for off, (repl, orig) in sites(build, word).items()}
    return patches.Table([SET], {'main': found}, patches.patch_page(mods))
