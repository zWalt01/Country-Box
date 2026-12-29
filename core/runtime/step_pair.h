// Country-Box: Tropical Freeze's signed frame-step pair {1/60, -1/60} in main's rodata (the 120 fps mode halves it).
// Its offset differs between game versions: the 1.0.0 one is tried first, otherwise rodata is searched and the pair
// is used only when it occurs exactly once.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define STEP_PAIR_V0 0x15602fcu   // module offset in 1.0.0

static inline int step_pair_at(const uint8_t *p) {
    const float want[2] = {1.0f / 60, -1.0f / 60};
    return !memcmp(p, want, sizeof want);
}

// ro: the rodata segment, at module offset ro_off. Returns the module offset of the pair, or 0 when it is missing or
// ambiguous; *found gets the number of matches seen (at most 2).
static inline uint32_t step_pair_find(const uint8_t *ro, uint32_t ro_off, size_t size, int *found) {
    *found = 1;
    if (STEP_PAIR_V0 >= ro_off && (size_t)(STEP_PAIR_V0 - ro_off) + 8 <= size && step_pair_at(ro + (STEP_PAIR_V0 - ro_off)))
        return STEP_PAIR_V0;
    uint32_t at = 0;
    *found = 0;
    for (size_t i = (4 - (ro_off & 3)) & 3; i + 8 <= size && *found < 2; i += 4)
        if (step_pair_at(ro + i)) at = ro_off + (uint32_t)i, ++*found;
    return *found == 1 ? at : 0;
}
