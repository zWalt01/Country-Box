// Country-Box: checks runtime/step_pair.h on made-up rodata.
//   cc -Icore/runtime core/tests/step_pair_check.c -o /tmp/step_pair_check && /tmp/step_pair_check
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "step_pair.h"

int main(void) {
    const float pair[2] = {1.0f / 60, -1.0f / 60};
    const uint32_t ro_off = 0x1400000;
    const size_t size = 0x200000;
    uint8_t *ro = calloc(1, size);
    int found;
    assert(!step_pair_find(ro, ro_off, size, &found) && found == 0);
    memcpy(ro + 0x1234, pair, 8);   // another version: searched
    assert(step_pair_find(ro, ro_off, size, &found) == ro_off + 0x1234 && found == 1);
    memcpy(ro + 0x4000, pair, 8);   // ambiguous: refused
    assert(!step_pair_find(ro, ro_off, size, &found) && found == 2);
    memcpy(ro + (STEP_PAIR_V0 - ro_off), pair, 8);   // the 1.0.0 offset wins
    assert(step_pair_find(ro, ro_off, size, &found) == STEP_PAIR_V0);
    free(ro);
    puts("step_pair_check: passed");
    return 0;
}
