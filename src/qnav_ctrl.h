#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define QNAV_GAME_BASE          0x400000ULL
#define QNAV_PAD_GOT_RVA        0xA3EA780ULL

#define QNAV_CTRL_RVA           0xE7C7800ULL
#define QNAV_BITSET_RVA         0xE7C7900ULL
#define QNAV_BITSET_BYTES       416u
#define QNAV_PROMPT_CYCLE_RVA   0xE7C7AC0ULL
#define QNAV_PROMPT_CAP         256u

#define QNAV_CTRL_MAGIC         0x56414E51u /* "QNAV" */
#define QNAV_CTRL_ABI_VER       2u

#define QNAV_CAT_MARKED_DEST    0xE2C1401Bu
#define QNAV_CAT_WAYPOINT       0xD7CB96B5u

#define QNAV_LAYER_QUICKNAV     0xC06E0B70u
#define QNAV_MAX_BLIPS          3300u
#define QNAV_BLIP_STRIDE        0x150u

#define QNAV_GLOBAL_QN_CTRL     0x0B3AB5C0ULL
#define QNAV_POI_MGR_ADDR       0x0B3940A0ULL
#define QNAV_BLIP_MGR_PTR       0x0EB6F508ULL
#define QNAV_BLIP_POOL_PTR      0x0EB69488ULL

#define QNAV_FOREACH_CALL_ADDR  0x090DB83DULL
#define QNAV_FOREACH_CALL_RVA   (QNAV_FOREACH_CALL_ADDR - QNAV_GAME_BASE)
#define QNAV_ORIG_FOREACH_ADDR  0x09068D30ULL
#define QNAV_ORIG_CB_ADDR       0x090DB860ULL

#define QNAV_GXT_BANK_BASE      0x80616400000ULL
#define QNAV_GXT_BANK_VTABLE    0xA64E430ULL
#define QNAV_GXT_TXT_CLASS      0xA7B7D20ULL
#define QNAV_GXT_OBJ_CYCLE      0x8061676AAB0ULL

/* DualSense button masks in scePadReadState */
#define QNAV_BTN_L2             0x00000100u
#define QNAV_BTN_R2             0x00000200u
#define QNAV_BTN_TRIANGLE       0x00001000u
#define QNAV_BTN_CROSS          0x00004000u
#define QNAV_BTN_MASK_IDLE      (QNAV_BTN_L2 | QNAV_BTN_R2 | QNAV_BTN_TRIANGLE | QNAV_BTN_CROSS)
#define QNAV_TRIGGER_THRESH     40u

struct qnav_filter_set {
    uint32_t cap;
    uint32_t cnt;
    uint64_t ptr;
    uint8_t  is_blacklist;
    uint8_t  pad[7];
};

/* Shared control block mapped inside eboot.bin .bss tail (0xE7C7800..0xE7C7900). */
struct qnav_ctrl {
    uint32_t magic;            /* +0x00 */
    uint32_t version;          /* +0x04 */
    uint32_t filter_active;    /* +0x08 */
    uint32_t edge_arrows;      /* +0x0C */
    uint64_t orig_foreach;     /* +0x10 */
    uint64_t orig_cb;          /* +0x18 */
    uint64_t orig_pad;         /* +0x20 */
    uint64_t pad_cave_rva;     /* +0x28 */
    uint64_t qn_cave_rva;      /* +0x30 */
    uint32_t pad_active;       /* +0x38 */
    uint32_t mask_buttons;     /* +0x3C */
    uint64_t foreach_calls;    /* +0x40 */
    uint32_t shown_calls;      /* +0x48 */
    uint32_t hidden_calls;     /* +0x4C */
    uint32_t raw_buttons;      /* +0x50 */
    uint32_t raw_seq;          /* +0x54 */
    uint8_t  raw_l2;           /* +0x58 */
    uint8_t  raw_r2;           /* +0x59 */
    uint8_t  pad5a[2];         /* +0x5A */
    int32_t  primary_handle;   /* +0x5C */
    uint64_t pad_calls;        /* +0x60 */
    uint64_t qn_state_addr;    /* +0x68: pointer to *(0x0B3AB5C0) + 0x10 */
    uint8_t  reserved70[0x10]; /* +0x70..0x7F */
    struct qnav_filter_set allow_all_filter; /* +0x80..0x97 */
    uint8_t  reserved98[0x68]; /* +0x98..0xFF */
    uint8_t  allowed_bitset[QNAV_BITSET_BYTES]; /* +0x100..0x29F */
};

_Static_assert(offsetof(struct qnav_ctrl, magic)            == 0x00, "magic");
_Static_assert(offsetof(struct qnav_ctrl, version)          == 0x04, "version");
_Static_assert(offsetof(struct qnav_ctrl, filter_active)    == 0x08, "filter_active");
_Static_assert(offsetof(struct qnav_ctrl, edge_arrows)      == 0x0C, "edge_arrows");
_Static_assert(offsetof(struct qnav_ctrl, orig_foreach)     == 0x10, "orig_foreach");
_Static_assert(offsetof(struct qnav_ctrl, orig_cb)          == 0x18, "orig_cb");
_Static_assert(offsetof(struct qnav_ctrl, orig_pad)         == 0x20, "orig_pad");
_Static_assert(offsetof(struct qnav_ctrl, pad_cave_rva)     == 0x28, "pad_cave_rva");
_Static_assert(offsetof(struct qnav_ctrl, qn_cave_rva)      == 0x30, "qn_cave_rva");
_Static_assert(offsetof(struct qnav_ctrl, pad_active)       == 0x38, "pad_active");
_Static_assert(offsetof(struct qnav_ctrl, mask_buttons)     == 0x3C, "mask_buttons");
_Static_assert(offsetof(struct qnav_ctrl, foreach_calls)    == 0x40, "foreach_calls");
_Static_assert(offsetof(struct qnav_ctrl, shown_calls)      == 0x48, "shown_calls");
_Static_assert(offsetof(struct qnav_ctrl, hidden_calls)     == 0x4C, "hidden_calls");
_Static_assert(offsetof(struct qnav_ctrl, raw_buttons)      == 0x50, "raw_buttons");
_Static_assert(offsetof(struct qnav_ctrl, raw_seq)          == 0x54, "raw_seq");
_Static_assert(offsetof(struct qnav_ctrl, raw_l2)           == 0x58, "raw_l2");
_Static_assert(offsetof(struct qnav_ctrl, raw_r2)           == 0x59, "raw_r2");
_Static_assert(offsetof(struct qnav_ctrl, primary_handle)   == 0x5C, "primary_handle");
_Static_assert(offsetof(struct qnav_ctrl, pad_calls)        == 0x60, "pad_calls");
_Static_assert(offsetof(struct qnav_ctrl, qn_state_addr)    == 0x68, "qn_state_addr");
_Static_assert(offsetof(struct qnav_ctrl, allow_all_filter) == 0x80, "allow_all_filter");
_Static_assert(offsetof(struct qnav_ctrl, allowed_bitset)   == 0x100, "allowed_bitset");
_Static_assert(offsetof(struct qnav_filter_set, is_blacklist) == 0x10, "is_blacklist");

struct qnav_cfg {
    int32_t range_near_m;
    int32_t range_max_m;
    int32_t max_all_nearby;
    int32_t max_atm_gas;
    int32_t max_robberies;
    int32_t max_shops;
    int32_t max_food;
    int32_t max_activities;
    int32_t show_prompts;
    int32_t toast;
};

static inline void qnav_cfg_defaults(struct qnav_cfg *c) {
    if (!c) return;
    c->range_near_m   = 600;
    c->range_max_m    = 1500;
    c->max_all_nearby = 12;
    c->max_atm_gas    = 8;
    c->max_robberies  = 12;
    c->max_shops      = 10;
    c->max_food       = 10;
    c->max_activities = 10;
    c->show_prompts   = 1;
    c->toast          = 1;
}

static inline int32_t qnav_clamp_i32(int32_t v, int32_t lo, int32_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline void qnav_cfg_parse(struct qnav_cfg *c, const char *text) {
    if (!c) return;
    qnav_cfg_defaults(c);
    if (!text) return;

    const char *p = text;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        char line[128];
        if (len >= sizeof line) len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;

        char *eq = strchr(line, '=');
        if (eq) {
            *eq = 0;
            char *k = line;
            while (*k == ' ' || *k == '\t' || *k == '\r') k++;
            char *ke = k + strlen(k);
            while (ke > k && (ke[-1] == ' ' || ke[-1] == '\t' || ke[-1] == '\r')) *--ke = 0;

            if (k[0] && k[0] != '#') {
                int32_t v = (int32_t)strtol(eq + 1, NULL, 10);
                if (strcmp(k, "range_near_m") == 0 || strcmp(k, "range_close_m") == 0)
                    c->range_near_m = qnav_clamp_i32(v, 50, 5000);
                else if (strcmp(k, "range_max_m") == 0 || strcmp(k, "range_mid_m") == 0)
                    c->range_max_m = qnav_clamp_i32(v, 100, 10000);
                else if (strcmp(k, "max_all_nearby") == 0) c->max_all_nearby = qnav_clamp_i32(v, 1, 64);
                else if (strcmp(k, "max_atm_gas") == 0)    c->max_atm_gas    = qnav_clamp_i32(v, 1, 64);
                else if (strcmp(k, "max_robberies") == 0)  c->max_robberies  = qnav_clamp_i32(v, 1, 64);
                else if (strcmp(k, "max_shops") == 0)      c->max_shops      = qnav_clamp_i32(v, 1, 64);
                else if (strcmp(k, "max_food") == 0)       c->max_food       = qnav_clamp_i32(v, 1, 64);
                else if (strcmp(k, "max_activities") == 0) c->max_activities = qnav_clamp_i32(v, 1, 64);
                else if (strcmp(k, "show_prompts") == 0)   c->show_prompts   = v ? 1 : 0;
                else if (strcmp(k, "toast") == 0)          c->toast          = v ? 1 : 0;
            }
        }
        p = nl ? (nl + 1) : (p + len);
    }
    if (c->range_max_m < c->range_near_m)
        c->range_max_m = c->range_near_m;
}

static inline int qnav_cfg_format(char *out, size_t cap, const struct qnav_cfg *c) {
    if (!out || !cap || !c) return 0;
    return snprintf(out, cap,
        "# HQ Quick Nav configuration (auto-reloads on save)\n"
        "range_near_m=%d\n"
        "range_max_m=%d\n"
        "max_all_nearby=%d\n"
        "max_atm_gas=%d\n"
        "max_robberies=%d\n"
        "max_shops=%d\n"
        "max_food=%d\n"
        "max_activities=%d\n"
        "show_prompts=%d\n"
        "toast=%d\n",
        (int)c->range_near_m, (int)c->range_max_m,
        (int)c->max_all_nearby, (int)c->max_atm_gas, (int)c->max_robberies,
        (int)c->max_shops, (int)c->max_food, (int)c->max_activities,
        (int)c->show_prompts, (int)c->toast);
}
