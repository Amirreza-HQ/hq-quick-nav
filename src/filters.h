#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "qnav_ctrl.h"

/* Verified GTA VI PPSA38500 01.002.001 blip category & style hashes */
#define QNAV_CAT_GAS_FOOD      0x3DDBBB72u
#define QNAV_CAT_SHOPS_AUTO    0x6C0F5967u
#define QNAV_CAT_ACTIVITIES    0x3E163046u
#define QNAV_CAT_ROBBERIES     0x1F5E72FDu
#define QNAV_CAT_HEISTS        0x59F93835u
#define QNAV_CAT_GARAGES       0xA7BCE98Fu
#define QNAV_CAT_MISC_ATM      0x52262ADBu

#define QNAV_STYLE_ATM         0xB3A91E6Du
#define QNAV_STYLE_GAS         0x6A226E4Eu

/* Native DualSense button tokens verified in the GXT2 bank */
#define QNAV_TOK_L2_R2         "~INPUT_SCRIPT_LT~~INPUT_SCRIPT_RT~"
#define QNAV_TOK_TRIANGLE      "~INPUT_FRONTEND_Y~"
#define QNAV_TOK_CROSS         "~INPUT_FRONTEND_ACCEPT~"

enum qnav_preset {
    QNAV_PRESET_VANILLA = 0,
    QNAV_PRESET_ALL_NEARBY,
    QNAV_PRESET_ATM_GAS,
    QNAV_PRESET_ROBBERIES,
    QNAV_PRESET_SHOPS_AUTO,
    QNAV_PRESET_FOOD_STORES,
    QNAV_PRESET_ACTIVITIES,
    QNAV_PRESET_COUNT
};

enum qnav_range_tier {
    QNAV_RANGE_CLOSE = 0,
    QNAV_RANGE_MID,
    QNAV_RANGE_ALL,
    QNAV_RANGE_COUNT
};

struct qnav_preset_def {
    const char          *name;
    enum qnav_range_tier def_range;
    uint8_t              def_edge;
};

static const struct qnav_preset_def QNAV_PRESETS[QNAV_PRESET_COUNT] = {
    { "Vanilla",              QNAV_RANGE_CLOSE, 0 },
    { "All Nearby",           QNAV_RANGE_CLOSE, 0 },
    { "ATM & Gas",            QNAV_RANGE_MID,   1 },
    { "Robberies & Heists",   QNAV_RANGE_ALL,   1 },
    { "Shops & Auto",         QNAV_RANGE_MID,   1 },
    { "Food & Stores",        QNAV_RANGE_CLOSE, 0 },
    { "Activities & Garages", QNAV_RANGE_ALL,   1 },
};

static inline int32_t qnav_preset_cap(int preset, const struct qnav_cfg *cfg) {
    if (!cfg) return 10;
    switch (preset) {
        case QNAV_PRESET_ALL_NEARBY: return cfg->max_all_nearby;
        case QNAV_PRESET_ATM_GAS:    return cfg->max_atm_gas;
        case QNAV_PRESET_ROBBERIES:  return cfg->max_robberies;
        case QNAV_PRESET_SHOPS_AUTO: return cfg->max_shops;
        case QNAV_PRESET_FOOD_STORES:return cfg->max_food;
        case QNAV_PRESET_ACTIVITIES: return cfg->max_activities;
        default:                     return 0;
    }
}

static inline float qnav_range_meters(int tier, const struct qnav_cfg *cfg) {
    if (tier == QNAV_RANGE_CLOSE) return cfg ? (float)cfg->range_close_m : 400.0f;
    if (tier == QNAV_RANGE_MID)   return cfg ? (float)cfg->range_mid_m   : 1200.0f;
    return -1.0f; /* Map-Wide */
}

static inline int qnav_range_label(int tier, const struct qnav_cfg *cfg, char *out, size_t cap) {
    if (!out || !cap) return 0;
    if (tier == QNAV_RANGE_CLOSE)
        return snprintf(out, cap, "%dm", cfg ? (int)cfg->range_close_m : 400);
    if (tier == QNAV_RANGE_MID)
        return snprintf(out, cap, "%dm", cfg ? (int)cfg->range_mid_m : 1200);
    return snprintf(out, cap, "All");
}

static inline int qnav_blip_matches(int preset, uint32_t cat, uint32_t style) {
    switch (preset) {
        case QNAV_PRESET_ALL_NEARBY:
            return style == QNAV_STYLE_ATM ||
                   cat == QNAV_CAT_GAS_FOOD ||
                   cat == QNAV_CAT_SHOPS_AUTO ||
                   cat == QNAV_CAT_ACTIVITIES ||
                   cat == QNAV_CAT_ROBBERIES ||
                   cat == QNAV_CAT_HEISTS ||
                   cat == QNAV_CAT_GARAGES;
        case QNAV_PRESET_ATM_GAS:
            return style == QNAV_STYLE_ATM || style == QNAV_STYLE_GAS;
        case QNAV_PRESET_ROBBERIES:
            return cat == QNAV_CAT_ROBBERIES || cat == QNAV_CAT_HEISTS;
        case QNAV_PRESET_SHOPS_AUTO:
            return cat == QNAV_CAT_SHOPS_AUTO;
        case QNAV_PRESET_FOOD_STORES:
            return cat == QNAV_CAT_GAS_FOOD && style != QNAV_STYLE_GAS;
        case QNAV_PRESET_ACTIVITIES:
            return cat == QNAV_CAT_ACTIVITIES || cat == QNAV_CAT_GARAGES;
        default:
            return 0;
    }
}

struct qnav_blip_info {
    uint32_t idx;
    uint32_t cat;
    uint32_t style;
    float    dist_sq;
    uint8_t  valid;
};

/* Builds the 416-byte bitset of the nearest `max_count` matching blips within `range_m` (< 0 = unlimited).
   Returns the number of selected blips. */
static inline int qnav_build_bitset(const struct qnav_blip_info *items, size_t n_items,
                                    int preset, float range_m, int32_t max_count,
                                    uint8_t out_bitset[QNAV_BITSET_BYTES]) {
    if (out_bitset) memset(out_bitset, 0, QNAV_BITSET_BYTES);
    if (!items || !n_items || !out_bitset || preset <= QNAV_PRESET_VANILLA || preset >= QNAV_PRESET_COUNT || max_count <= 0)
        return 0;

    if (max_count > 64) max_count = 64;
    uint32_t best_idx[64];
    float    best_d2[64];
    int      n_best = 0;

    float max_d2 = (range_m >= 0.0f) ? (range_m * range_m) : -1.0f;
    for (size_t i = 0; i < n_items; i++) {
        const struct qnav_blip_info *b = &items[i];
        if (!b->valid || b->idx >= QNAV_MAX_BLIPS) continue;
        if (!qnav_blip_matches(preset, b->cat, b->style)) continue;
        if (max_d2 >= 0.0f && b->dist_sq > max_d2) continue;

        /* Insert sorted ascending by dist_sq */
        if (n_best < max_count || b->dist_sq < best_d2[n_best - 1]) {
            int pos = n_best < max_count ? n_best++ : (max_count - 1);
            while (pos > 0 && b->dist_sq < best_d2[pos - 1]) {
                best_idx[pos] = best_idx[pos - 1];
                best_d2[pos]  = best_d2[pos - 1];
                pos--;
            }
            best_idx[pos] = b->idx;
            best_d2[pos]  = b->dist_sq;
        }
    }

    for (int i = 0; i < n_best; i++) {
        uint32_t idx = best_idx[i];
        out_bitset[idx >> 3] |= (uint8_t)(1u << (idx & 7u));
    }
    return n_best;
}

static inline int qnav_format_prompt(char *out, size_t cap, int preset, int count,
                                     int range_tier, int edge_arrows, const struct qnav_cfg *cfg) {
    if (!out || !cap) return 0;
    if (preset <= QNAV_PRESET_VANILLA || preset >= QNAV_PRESET_COUNT) {
        return snprintf(out, cap, "Cycle  |  " QNAV_TOK_L2_R2 " HQ Nav: Vanilla");
    }
    char rbuf[16];
    qnav_range_label(range_tier, cfg, rbuf, sizeof rbuf);
    return snprintf(out, cap,
        "Cycle  |  " QNAV_TOK_L2_R2 " %s (%d)  |  " QNAV_TOK_TRIANGLE " %s  |  " QNAV_TOK_CROSS " 360: %s",
        QNAV_PRESETS[preset].name, count, rbuf, edge_arrows ? "ON" : "OFF");
}
