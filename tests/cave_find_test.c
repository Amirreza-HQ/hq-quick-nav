#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cave_find.h"

int main(void) {
    unsigned char area[QNAV_CA_SPAN];
    memset(area, 0, sizeof area);

    /* Empty area returns preferred RVA */
    assert(qnav_find_free_cave(area, 128, QNAV_PAD_PREF_RVA, 16) == QNAV_PAD_PREF_RVA);

    /* Busy preferred slot picks another aligned zero gap */
    memset(area + (QNAV_PAD_PREF_RVA - QNAV_CA_LO), 0xCC, 64);
    uint64_t alt = qnav_find_free_cave(area, 128, QNAV_PAD_PREF_RVA, 16);
    assert(alt >= QNAV_CA_LO && alt + 128 <= QNAV_CA_HI);
    assert((alt & 0xFULL) == 0);
    assert(alt != QNAV_PAD_PREF_RVA);

    /* Verified vanilla call bytes at 0x090DB83D -> 0x09068D30 */
    const unsigned char vanilla[5] = { 0xE8u, 0xEEu, 0xD4u, 0xF8u, 0xFFu };
    uint64_t target = 0;
    assert(qnav_decode_call_rel32(vanilla, 0x090DB83DULL, &target));
    assert(target == 0x09068D30ULL);

    unsigned char enc[5];
    assert(qnav_encode_call_rel32(enc, 0x090DB83DULL, 0x09068D30ULL));
    assert(memcmp(enc, vanilla, 5) == 0);

    /* Multi-reloc patch and match */
    unsigned char tmpl[16] = { 0 };
    unsigned char out[16];
    uint32_t offs[2] = { 2u, 10u };
    int64_t adds[2] = { -4LL, -4LL };
    assert(qnav_patch_cave_multi(out, tmpl, sizeof tmpl, 2, offs, adds, 0x936AA00ULL, 0xEBC7800ULL));
    assert(qnav_cave_matches_multi(out, tmpl, sizeof tmpl, 2, offs, adds, 0x936AA00ULL, 0xEBC7800ULL));
    out[10] ^= 1u;
    assert(!qnav_cave_matches_multi(out, tmpl, sizeof tmpl, 2, offs, adds, 0x936AA00ULL, 0xEBC7800ULL));

    printf("cave_find_test: PASS\n");
    return 0;
}
