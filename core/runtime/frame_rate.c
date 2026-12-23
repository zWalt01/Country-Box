// Adapted from totk-pc-recomp runtime/frame_rate.c @ c944f9f94520874f2a669add30dd08d29ee9f7b5 (MIT, Copyright (c) 2026
// Valiantsin Dzerakh), which adapted MacNativeGames games/totk/runtime/game_patches.c @ ebe621d (MIT, Copyright (c)
// 2026 MacNativeGames contributors) runtime_frame_step_update: the step average, its cap and reset, and the frame
// limit; TotK's 60 fps controller, cloth clock, world clock from the player actor and speed probe are left out.
//
// Frame rate: the host half of the patch set realtime (recomp/patches-v131072.txt). The game steps its frame update by
// a fixed 1/60 s, its frame length on the Switch, and much of it (player movement and turning among it) reads that
// length from a {1/60, 1/30} pair in rodata; the patched sites read the step from the patch page (+0, and the pair at
// +8) instead, and every present writes the moving average of the last 5 display intervals there, at most 1/15 s (slower
// frames slow the game down, as on the console), restarted after a gap of a quarter second (loading). Without the step
// game time ran at the frame rate's share of 60 (about 0.7 at 41 fps), and subtitles fell seconds behind their voices.
// With the step on, the pacer ignores the game's present interval and holds a frame only to the frame limit
// (nvn_api_obj.c present_period, MP4_FPS_LIMIT). Four 32-bit stores per present: the guest reads them on its own threads.
//
// The world clock and the 60 Hz tick count (input scripts, profiler, A/B blocks) run on display time from the first
// present, as before the step: with the step game time follows it.
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "gfx.h"
#include "host.h"
#include "settings.h"

#define STEP_SAMPLES 5
#define STEP_MAX_S (1.0 / 15.0)   // longest step; a longer frame slows the game down
#define STEP_RESET_S 0.25         // a gap this long (loading, a debugger) restarts the average
#define STEP_FIRST_S (1.0 / 60.0)
#define LIMIT_MIN_HZ 30
#define LIMIT_MAX_HZ 360

static _Atomic uint32_t *step_word;   // patch page +0: the step in seconds (float bits); NULL with the step off
static uint64_t last_ns;
static double samples[STEP_SAMPLES];
static unsigned sample_count, sample_next;
static _Atomic uint64_t first_present_ns, last_present_ns;
static int dkctf120, dkcr120;

// +0 the step the frame update reads; +8 and +12 the frame-time pair (recomp/patches-v131072.txt: the game's
// {1/60, 1/30} at main+0x13bf400, picked by its frame-rate mode), both the step; +16 half the step, the tolerance of
// the same-frame test at main+0x2a2538 (the game's 1/60, one Switch frame).
static void step_store(float seconds) {
    uint32_t w, half;
    float h = seconds * 0.5f;
    memcpy(&w, &seconds, 4);
    memcpy(&half, &h, 4);
    atomic_store_explicit(&step_word[4], half, memory_order_relaxed);
    atomic_store_explicit(&step_word[2], w, memory_order_relaxed);
    atomic_store_explicit(&step_word[3], w, memory_order_relaxed);
    atomic_store_explicit(step_word, w, memory_order_release);
}

// 120 fps on a screen that cannot show it: the game would wait for the screen (VSync, or a driver without mailbox) and
// run in slow motion, or draw frames nobody sees. So Video > Frame rate = 120 means 60 there. The screen is asked
// once, before the game loads: below 118 Hz (a 120 Hz mode can be 119.88) it stays at 60. Unknown (no display
// found) allows it. The popup's "Use 120 anyway" (mp4.ini allow_120 = 1; the launcher and the menu clear it when the
// frame rate leaves 120) and CB_ALLOW_120=1 skip the check: 120 on a 60 Hz screen runs right with Presentation = mailbox.
#define MIN_HZ_FOR_120 118.0

int frame_120_allowed(void) {
    static int answer = -1;
    if (answer >= 0) return answer;
    const char *force = getenv("CB_ALLOW_120");
    double hz = (force && *force && strcmp(force, "0")) || cfg_bool("MP4_ALLOW_120") ? 0 : gfx_window_display_hz();
    answer = !(hz > 0 && hz < MIN_HZ_FOR_120);
    if (!answer) rt_log("frame rate: the display is %.2f Hz, below 120: staying at 60 fps (CB_ALLOW_120=1 overrides)", hz);
    return answer;
}

void frame_step_init(void) {
    dkctf120 = rt_patch_enabled(rt_patch_set("dkctf120"));
    // Returns HD: its frame steps are halved by the code patches (recomp/patches_dkcr.py), so the display clock is raised
    dkcr120 = rt_patch_enabled(rt_patch_set("dkcr120"));
    if (dkcr120) {
        gfx_vsync_set_hz(120);
        rt_log("frame rate: Returns HD experimental fixed 1/120 s steps");
        return;
    }
    if (dkctf120) {
        gfx_vsync_set_hz(120);
        rt_log("frame rate: Tropical Freeze experimental fixed 1/120 s steps");
        return;
    }
    int realtime = rt_patch_set("realtime");
    if (realtime < 0) {
        rt_log("frame rate: the game's fixed 1/60 s steps");
        return;
    }
    if (rt_patch_enabled(realtime)) {
        step_word = (_Atomic uint32_t *)rt_patch_page();
        step_store((float)STEP_FIRST_S);
    }
    rt_log("frame rate: %s", step_word ? "real-time step (5-frame average of display intervals, at most 1/15 s)"
                                       : "the game's fixed 1/60 s steps (MP4_REALTIME=0)");
}

int frame_step_realtime(void) { return step_word != NULL; }

// The frame limit (MP4_FPS_LIMIT, live): any whole rate from 30 to 360, or display (the window's monitor). Without the
// real-time step the pacer follows the game's interval and the limit does not apply.
static int limit_hz = -1;   // 0: display; -1 before the first read
static unsigned limit_seen;

static void limit_live(void) {
    if (dkctf120) {
        limit_hz = 120;
        return;
    }
    unsigned v = cfg_version();
    if (limit_hz >= 0 && v == limit_seen) return;
    limit_seen = v;
    const char *e = cfg_get("MP4_FPS_LIMIT");
    int hz = 60;
    if (e && !strcmp(e, "display")) hz = 0;
    else if (e && *e) {
        char *end;
        long n = strtol(e, &end, 10);
        if (!*end && n >= LIMIT_MIN_HZ && n <= LIMIT_MAX_HZ) hz = (int)n;
        else rt_log("frame rate: MP4_FPS_LIMIT=%s is not 30..360 or display; 60", e);
    }
    if (hz != limit_hz) {
        limit_hz = hz;
        if (hz) rt_log("frame rate: limit %d fps", hz);
        else rt_log("frame rate: limit at the monitor's refresh rate");
    }
}

uint64_t frame_step_cap_ns(void) {
    limit_live();
    double hz = limit_hz ? limit_hz : gfx_window_refresh_hz();
    if (hz < LIMIT_MIN_HZ) hz = 60;   // display rate unknown (no window yet)
    if (hz > LIMIT_MAX_HZ) hz = LIMIT_MAX_HZ;
    return (uint64_t)(1e9 / hz + 0.5);
}

// The frame rate the limit gives, for the performance overlay; 60 without the real-time step, 0 before a frame read it.
double frame_step_limit_hz(void) {
    if (limit_hz < 0) return 0;
    if (!step_word) return dkctf120 || dkcr120 ? 120 : 60;
    double r = limit_hz ? limit_hz : gfx_window_refresh_hz();
    return r < LIMIT_MIN_HZ ? 60 : r > LIMIT_MAX_HZ ? LIMIT_MAX_HZ : r;
}

void frame_step_present(uint64_t display_ns, int interval) {
    (void)interval;
    limit_live();
    if (step_word && last_ns) {
        double dt = (double)(display_ns - last_ns) * 1e-9;
        if (dt > STEP_RESET_S || dt < 0.001) {
            sample_count = sample_next = 0;
        } else {
            if (dt > STEP_MAX_S) dt = STEP_MAX_S;
            samples[sample_next++ % STEP_SAMPLES] = dt;
            if (sample_count < STEP_SAMPLES) sample_count++;
            double sum = 0;
            for (unsigned i = 0; i < sample_count; i++) sum += samples[i];
            step_store((float)(sum / sample_count));
        }
    }
    last_ns = display_ns;
    uint64_t zero = 0;
    atomic_compare_exchange_strong(&first_present_ns, &zero, display_ns ? display_ns : 1);
    atomic_store(&last_present_ns, display_ns);
}

int64_t frame_step_world_us(void) {
    uint64_t first = atomic_load(&first_present_ns), last = atomic_load(&last_present_ns);
    return first && last >= first ? (int64_t)((last - first) / 1000) : -1;
}

uint64_t frame_step_ticks(void) {
    int64_t us = frame_step_world_us();
    return us < 0 ? 0 : (uint64_t)us * 60 / 1000000;
}
