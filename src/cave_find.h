#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define QNAV_CA_LO         0x8F69300ULL
#define QNAV_CA_HI         0x8F6C000ULL
#define QNAV_CA_SPAN       ((size_t)(QNAV_CA_HI - QNAV_CA_LO))  /* 0x2D00 = 11520 bytes */
#define QNAV_PAD_PREF_RVA  0x8F6A800ULL
#define QNAV_QN_PREF_RVA   0x8F6AA00ULL

#define MVFG_FMB_RVA       0xE7C5800ULL
#define MVFG_FMB_MAGIC     0x4742444D46365347ULL   /* "GS6FMDBG" */
#define MVFG_AS_RVA        0xE7C7000ULL
#define MVFG_AS_MAGIC      0x6132334D46355350ULL   /* "PS5FM32a" */
#define MVFG_AS_RUN_OFF    0x38u
#define MVFG_AS_CALLED_OFF 0x120u

/* Finds a 16-byte-aligned run of `len` zero bytes inside `area[0..QNAV_CA_SPAN)` with at least
   `margin` zero bytes around any non-zero bytes. Tries `pref_rva` first, then chooses the tightest
   fitting gap. Returns 0 if no free slot exists. */
static inline uint64_t qnav_find_free_cave(const unsigned char area[QNAV_CA_SPAN], size_t len,
                                           uint64_t pref_rva, size_t margin) {
    unsigned char blocked[QNAV_CA_SPAN];
    if (!area || !len || len > QNAV_CA_SPAN) return 0;
    memset(blocked, 0, sizeof blocked);

    for (size_t i = 0; i < QNAV_CA_SPAN; i++) {
        if (!area[i]) continue;
        size_t lo = i > margin ? i - margin : 0;
        size_t hi = i + margin + 1 < QNAV_CA_SPAN ? i + margin + 1 : QNAV_CA_SPAN;
        for (size_t j = lo; j < hi; j++) blocked[j] = 1;
    }

    if (pref_rva >= QNAV_CA_LO && pref_rva + len <= QNAV_CA_HI && (pref_rva & 0xFULL) == 0) {
        size_t p = (size_t)(pref_rva - QNAV_CA_LO);
        int ok = 1;
        for (size_t k = 0; k < len; k++) {
            if (blocked[p + k]) { ok = 0; break; }
        }
        if (ok) return pref_rva;
    }

    size_t best_a = QNAV_CA_SPAN;
    size_t best_fit = QNAV_CA_SPAN + 1;
    for (size_t i = 0; i < QNAV_CA_SPAN;) {
        if (blocked[i]) { i++; continue; }
        size_t s = i;
        while (i < QNAV_CA_SPAN && !blocked[i]) i++;
        size_t a = (s + 15u) & ~(size_t)15u;
        if (i >= a && i - a >= len) {
            size_t gap = i - a;
            if (gap < best_fit) {
                best_fit = gap;
                best_a = a;
            }
        }
    }
    return best_a < QNAV_CA_SPAN ? QNAV_CA_LO + (uint64_t)best_a : 0;
}

static inline int qnav_patch_cave_multi(unsigned char *dst, const unsigned char *tmpl, size_t len,
                                        size_t rel_count, const uint32_t *rel_offs,
                                        const int64_t *rel_addends,
                                        uint64_t cave_addr, uint64_t ctrl_addr) {
    if (!dst || !tmpl || !len) return 0;
    if (rel_count && (!rel_offs || !rel_addends)) return 0;
    memcpy(dst, tmpl, len);
    for (size_t i = 0; i < rel_count; i++) {
        size_t off = (size_t)rel_offs[i];
        if (off + 4u > len) return 0;
        int64_t disp = (int64_t)ctrl_addr - (int64_t)(cave_addr + off) + rel_addends[i];
        if (disp < -2147483648LL || disp > 2147483647LL) return 0;
        int32_t d32 = (int32_t)disp;
        memcpy(dst + off, &d32, sizeof d32);
    }
    return 1;
}

static inline int qnav_cave_matches_multi(const unsigned char *cur, const unsigned char *tmpl, size_t len,
                                          size_t rel_count, const uint32_t *rel_offs,
                                          const int64_t *rel_addends,
                                          uint64_t cave_addr, uint64_t ctrl_addr) {
    unsigned char expected[2048];
    if (!cur || len > sizeof expected) return 0;
    if (!qnav_patch_cave_multi(expected, tmpl, len, rel_count, rel_offs, rel_addends, cave_addr, ctrl_addr))
        return 0;
    return memcmp(cur, expected, len) == 0;
}

/* Encodes a 5-byte x86-64 `call rel32` instruction from `call_addr` to `target_addr`. */
static inline int qnav_encode_call_rel32(unsigned char out[5], uint64_t call_addr, uint64_t target_addr) {
    if (!out) return 0;
    int64_t rel = (int64_t)target_addr - (int64_t)(call_addr + 5ULL);
    if (rel < -2147483648LL || rel > 2147483647LL) return 0;
    int32_t r32 = (int32_t)rel;
    out[0] = 0xE8u;
    memcpy(out + 1, &r32, sizeof r32);
    return 1;
}

static inline int qnav_decode_call_rel32(const unsigned char in[5], uint64_t call_addr, uint64_t *target_out) {
    if (!in || in[0] != 0xE8u) return 0;
    int32_t r32 = 0;
    memcpy(&r32, in + 1, sizeof r32);
    if (target_out)
        *target_out = (uint64_t)((int64_t)(call_addr + 5ULL) + (int64_t)r32);
    return 1;
}
