#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "qnav_ctrl.h"
#include "veh_db.h"

/* Verified GTA VI PPSA38500 01.002.001 blip category hashes */
#define QNAV_CAT_GAS_FOOD         0x3DDBBB72u
#define QNAV_CAT_SHOPS_AUTO       0x6C0F5967u
#define QNAV_CAT_ACTIVITIES       0x3E163046u
#define QNAV_CAT_ACT_EXTRA        0x0537AEB1u
#define QNAV_CAT_SMASH_GRAB       0x1F5E72FDu
#define QNAV_CAT_ILLEGAL_OPS      0x59F93835u
#define QNAV_CAT_FENCES           0xB73EA7D6u
#define QNAV_CAT_TRANSIT          0xBEFAFEB2u
#define QNAV_CAT_MISC             0x52262ADBu
#define QNAV_CAT_MISSIONS_EXPL    0xD747071Fu
#define QNAV_CAT_STORY_HUB        0xFC265F46u
#define QNAV_CAT_SAFEHOUSE        0x5FB97DEAu
#define QNAV_CAT_PERSONAL_VEH     0x4F71C8A6u
#define QNAV_CAT_USER_MARKER      0xF03D84C1u

/* Verified GTA VI blip style hashes */
#define QNAV_STYLE_GAS            0x6A226E4Eu
#define QNAV_STYLE_EV             0x9E25E68Du
#define QNAV_STYLE_EV_2           0x23A38653u
#define QNAV_STYLE_ATM            0xB3A91E6Du
#define QNAV_STYLE_GYM            0x7AE756E4u
#define QNAV_STYLE_PAY_N_SPRAY    0x40523E2Eu
#define QNAV_STYLE_CAR_WASH       0xC3FC38E7u
#define QNAV_STYLE_RENTAL_1       0x9FB3E473u
#define QNAV_STYLE_RENTAL_2       0x0605EE31u
#define QNAV_STYLE_STICKUP        0x48B01986u
#define QNAV_STYLE_PAWN           0x6A1DF6ABu
#define QNAV_STYLE_JEWELRY_1      0xB3BC59B5u
#define QNAV_STYLE_JEWELRY_2      0x9AF6BE37u
#define QNAV_STYLE_GUNS_1         0x66DB6F9Du
#define QNAV_STYLE_GUNS_2         0x1B10D40Cu
#define QNAV_STYLE_STREET_FOOD_1  0xDA590E4Cu
#define QNAV_STYLE_STREET_FOOD_2  0xFBE40359u
#define QNAV_STYLE_BUS_TRAIN      0x99514BBEu
#define QNAV_STYLE_FERRY          0xE221A045u
#define QNAV_STYLE_CROSSTOWN      0xC55BD936u
#define QNAV_STYLE_ROB_PURP_VEH_1 0x3F11EF08u
#define QNAV_STYLE_ROB_PURP_VEH_2 0x0D26C6C3u
#define QNAV_STYLE_ROB_PURP_3     0x4AF57DF0u
#define QNAV_STYLE_ROB_PURP_4     0x620D447Du
#define QNAV_STYLE_ROB_PURP_5     0x46D5D7ECu
#define QNAV_STYLE_FENCE_TYRONE   0xFBC68663u
#define QNAV_STYLE_FENCE_DUNK     0x2ACF9578u
#define QNAV_STYLE_FENCE_MOSES    0x1BB6695Du

/* Verified GTA VI blip tag hashes */
#define QNAV_TAG_GAS              0x8BAD379Eu
#define QNAV_TAG_ATM              0x3C957DC2u
#define QNAV_TAG_PAY_N_SPRAY      0x21EF9AE7u
#define QNAV_TAG_MOD_SHOP         0x87F0F086u
#define QNAV_TAG_SPECIALTY_MOD    0x392D5F64u /* Rockstar live blue specialty badge */
#define QNAV_TAG_STYLE            0xB10E6543u
#define QNAV_TAG_GUNS             0xA9A22479u
#define QNAV_TAG_EXPL_1           0x6BA058BFu
#define QNAV_TAG_EXPL_2           0xFC76F7A8u
#define QNAV_TAG_ROB_PURP_1       0x567F3AC3u
#define QNAV_TAG_ROB_PURP_2       0xA2814CC7u
#define QNAV_TAG_SMASH_GRAB       0xDE6E2C29u
#define QNAV_TAG_SAFEHOUSE        0xFA79D23Fu
#define QNAV_TAG_PERSONAL_VEH     0xD5287ECCu
#define QNAV_TAG_TEMP_VEH         0x41B6ED57u /* grey NPC last-driven vehicle tag */
#define QNAV_COL_VEH_GREEN        0xFFDBF726u
#define QNAV_COL_VEH_GREY         0xFFABABABu
#define QNAV_NO_BLIP_IDX          0xFFFFFFFFu
#define QNAV_TAG_USER_MARKER      0x25ED0947u
#define QNAV_TAG_GOODS_FENCE      0xEB340AEAu
#define QNAV_TAG_VEH_DROPOFF      0x464D6249u
#define QNAV_TAG_FENCE_ALL        0x9573EE81u
#define QNAV_TAG_FENCE_GOODS_2    0x72A03928u
#define QNAV_TAG_FENCE_GOODS_3    0x854B6D77u
#define QNAV_TAG_FENCE_GOODS_4    0x2FB7127Bu
#define QNAV_TAG_FENCE_GOODS_5    0x36E3B796u
#define QNAV_TAG_FENCE_GOODS_6    0x76C17AF4u
#define QNAV_TAG_FENCE_GOODS_7    0x79F5B78Au

/* Native DualSense button tokens verified in the GXT2 bank */
#define QNAV_TOK_L2_R2            "~INPUT_SCRIPT_LT~~INPUT_SCRIPT_RT~"
#define QNAV_TOK_CROSS            "~INPUT_FRONTEND_ACCEPT~"
#define QNAV_TOK_TOUCHPAD         "~INPUT_MAP~"

#define QNAV_MAX_BLIP_TAGS        8u
#define QNAV_TIER_COUNT           3
#define QNAV_AUTO_NEARBY_CAP      32
#define QNAV_ROB_POOL_CAP         128

enum qnav_preset {
    QNAV_PRESET_QUICK_VANILLA = 0,
    QNAV_PRESET_AUTO_TRANSIT,
    QNAV_PRESET_UTILITIES,
    QNAV_PRESET_EXPLORATION,
    QNAV_PRESET_ROBBERIES,
    QNAV_PRESET_COUNT
};

enum qnav_quick_tier {
    QNAV_QT_QUICK   = 0,
    QNAV_QT_VANILLA = 1,
    QNAV_QT_COUNT   = 2
};

enum qnav_auto_tier {
    QNAV_AT_CARS_ON  = 0,
    QNAV_AT_CARS_OFF = 1,
    QNAV_AT_COUNT    = 2
};

struct qnav_preset_def {
    const char *name;
    uint8_t     tier_count;
    uint8_t     def_edge;
};

static const struct qnav_preset_def QNAV_PRESETS[QNAV_PRESET_COUNT] = {
    { "Quick + Vanilla", QNAV_QT_COUNT,   1 },
    { "Auto & Transit",  QNAV_AT_COUNT,   1 },
    { "Utilities",       QNAV_TIER_COUNT, 0 },
    { "Exploration",     QNAV_TIER_COUNT, 1 },
    { "Robberies",       QNAV_TIER_COUNT, 1 },
};

static inline int qnav_is_pure_vanilla(int preset, int tier_idx) {
    return preset == QNAV_PRESET_QUICK_VANILLA && tier_idx == QNAV_QT_VANILLA;
}

struct qnav_blip_info {
    uint32_t idx;
    uint32_t cat;
    uint32_t style;
    uint32_t color;
    uint32_t tags[QNAV_MAX_BLIP_TAGS];
    uint8_t  tag_cnt;
    uint8_t  valid;
    uint16_t pad;
    float    dist_sq;
};

struct qnav_eval_ctx {
    uint8_t  veh_class;
    uint8_t  veh_is_ev;
    uint8_t  veh_dropoff_active;
    uint8_t  has_live_specialty_tag;
    uint32_t last_veh_blip_idx; /* QNAV_NO_BLIP_IDX when unresolved */
};

static inline int qnav_blip_has_tag(const struct qnav_blip_info *b, uint32_t tag) {
    uint8_t n = b->tag_cnt;
    if (n > QNAV_MAX_BLIP_TAGS) n = QNAV_MAX_BLIP_TAGS;
    for (uint8_t i = 0; i < n; i++) {
        if (b->tags[i] == tag) return 1;
    }
    return 0;
}

static inline int qnav_is_purple_veh_robbery_style(uint32_t style) {
    return style == QNAV_STYLE_ROB_PURP_VEH_1 || style == QNAV_STYLE_ROB_PURP_VEH_2;
}

static inline int qnav_is_veh_dropoff_blip(const struct qnav_blip_info *b) {
    return qnav_blip_has_tag(b, QNAV_TAG_VEH_DROPOFF) ||
           b->style == QNAV_STYLE_FENCE_MOSES;
}

static inline int qnav_is_goods_fence_blip(const struct qnav_blip_info *b) {
    if (qnav_is_veh_dropoff_blip(b)) return 0;
    return b->cat == QNAV_CAT_FENCES ||
           qnav_blip_has_tag(b, QNAV_TAG_GOODS_FENCE) ||
           qnav_blip_has_tag(b, QNAV_TAG_FENCE_GOODS_2) ||
           qnav_blip_has_tag(b, QNAV_TAG_FENCE_GOODS_3) ||
           qnav_blip_has_tag(b, QNAV_TAG_FENCE_GOODS_4) ||
           qnav_blip_has_tag(b, QNAV_TAG_FENCE_GOODS_5) ||
           qnav_blip_has_tag(b, QNAV_TAG_FENCE_GOODS_6) ||
           qnav_blip_has_tag(b, QNAV_TAG_FENCE_GOODS_7) ||
           qnav_blip_has_tag(b, QNAV_TAG_FENCE_ALL) ||
           b->style == QNAV_STYLE_FENCE_TYRONE ||
           b->style == QNAV_STYLE_FENCE_DUNK;
}

static inline int qnav_is_any_veh_blip(const struct qnav_blip_info *b) {
    return b && (b->cat == QNAV_CAT_PERSONAL_VEH ||
                 qnav_blip_has_tag(b, QNAV_TAG_PERSONAL_VEH) ||
                 qnav_blip_has_tag(b, QNAV_TAG_TEMP_VEH));
}

static inline int qnav_is_rob_purple_blip(const struct qnav_blip_info *b) {
    return qnav_blip_has_tag(b, QNAV_TAG_ROB_PURP_1) ||
           qnav_blip_has_tag(b, QNAV_TAG_ROB_PURP_2) ||
           b->style == QNAV_STYLE_ROB_PURP_VEH_1 ||
           b->style == QNAV_STYLE_ROB_PURP_VEH_2 ||
           b->style == QNAV_STYLE_ROB_PURP_3 ||
           b->style == QNAV_STYLE_ROB_PURP_4 ||
           b->style == QNAV_STYLE_ROB_PURP_5;
}

static inline int qnav_blip_matches_group(const struct qnav_blip_info *b, uint32_t gid,
                                          const struct qnav_eval_ctx *ctx) {
    if (!b || !b->valid) return 0;
    uint32_t c = b->cat;
    uint32_t s = b->style;
    switch (gid) {
        case QNAV_GRP_GAS:
            return s == QNAV_STYLE_GAS || qnav_blip_has_tag(b, QNAV_TAG_GAS);
        case QNAV_GRP_EV:
            return s == QNAV_STYLE_EV || s == QNAV_STYLE_EV_2;
        case QNAV_GRP_ATM:
            return s == QNAV_STYLE_ATM || qnav_blip_has_tag(b, QNAV_TAG_ATM);
        case QNAV_GRP_GYM:
            return s == QNAV_STYLE_GYM;
        case QNAV_GRP_PAY_N_SPRAY:
            return s == QNAV_STYLE_PAY_N_SPRAY || qnav_blip_has_tag(b, QNAV_TAG_PAY_N_SPRAY);
        case QNAV_GRP_MOD_SHOP:
            return qnav_blip_has_tag(b, QNAV_TAG_MOD_SHOP);
        case QNAV_GRP_SPECIALTY_MOD:
            if (!qnav_blip_has_tag(b, QNAV_TAG_MOD_SHOP)) return 0;
            if (ctx && ctx->has_live_specialty_tag)
                return qnav_blip_has_tag(b, QNAV_TAG_SPECIALTY_MOD);
            return ctx && ctx->veh_class != QNAV_VCLS_UNKNOWN &&
                   qnav_style_matches_veh_specialty(s, ctx->veh_class);
        case QNAV_GRP_CAR_WASH:
            return s == QNAV_STYLE_CAR_WASH;
        case QNAV_GRP_TRANSIT:
            return c == QNAV_CAT_TRANSIT ||
                   s == QNAV_STYLE_BUS_TRAIN ||
                   s == QNAV_STYLE_FERRY ||
                   s == QNAV_STYLE_CROSSTOWN;
        case QNAV_GRP_RENTAL:
            return s == QNAV_STYLE_RENTAL_1 || s == QNAV_STYLE_RENTAL_2;
        case QNAV_GRP_FOOD:
            return c == QNAV_CAT_GAS_FOOD &&
                   s != QNAV_STYLE_GAS &&
                   s != QNAV_STYLE_CAR_WASH &&
                   s != QNAV_STYLE_RENTAL_1 &&
                   s != QNAV_STYLE_RENTAL_2;
        case QNAV_GRP_STYLE:
            return c == QNAV_CAT_SHOPS_AUTO && qnav_blip_has_tag(b, QNAV_TAG_STYLE);
        case QNAV_GRP_GUNS:
            return c == QNAV_CAT_SHOPS_AUTO &&
                   (qnav_blip_has_tag(b, QNAV_TAG_GUNS) ||
                    s == QNAV_STYLE_GUNS_1 || s == QNAV_STYLE_GUNS_2);
        case QNAV_GRP_EXPLORATION:
            if (c == QNAV_CAT_MISC) {
                return s != QNAV_STYLE_ATM &&
                       s != QNAV_STYLE_EV &&
                       s != QNAV_STYLE_EV_2 &&
                       s != QNAV_STYLE_STREET_FOOD_1 &&
                       s != QNAV_STYLE_STREET_FOOD_2;
            }
            if (c == QNAV_CAT_MISSIONS_EXPL) {
                return qnav_blip_has_tag(b, QNAV_TAG_EXPL_1) ||
                       qnav_blip_has_tag(b, QNAV_TAG_EXPL_2);
            }
            return 0;
        case QNAV_GRP_ACTIVITIES:
            return c == QNAV_CAT_ACTIVITIES || c == QNAV_CAT_ACT_EXTRA;
        case QNAV_GRP_PAWN:
            return s == QNAV_STYLE_PAWN;
        case QNAV_GRP_JEWELRY:
            return s == QNAV_STYLE_JEWELRY_1 || s == QNAV_STYLE_JEWELRY_2;
        case QNAV_GRP_SMASH_GRAB:
            return c == QNAV_CAT_SMASH_GRAB || qnav_blip_has_tag(b, QNAV_TAG_SMASH_GRAB);
        case QNAV_GRP_ILLEGAL_OPS:
            return c == QNAV_CAT_ILLEGAL_OPS;
        case QNAV_GRP_ROB_PURPLE:
            return qnav_is_rob_purple_blip(b);
        case QNAV_GRP_ROB_PURPLE_VEH:
            return qnav_is_purple_veh_robbery_style(s);
        case QNAV_GRP_STICKUPS:
            return c == QNAV_CAT_GAS_FOOD && s == QNAV_STYLE_STICKUP;
        case QNAV_GRP_GOODS_FENCE:
            return qnav_is_goods_fence_blip(b);
        case QNAV_GRP_VEH_DROPOFF:
            return qnav_is_veh_dropoff_blip(b);
        case QNAV_GRP_MAP_MARKERS:
            return c == QNAV_CAT_USER_MARKER || qnav_blip_has_tag(b, QNAV_TAG_USER_MARKER);
        case QNAV_GRP_LAST_VEH:
            return ctx && ctx->last_veh_blip_idx != QNAV_NO_BLIP_IDX &&
                   b->idx == ctx->last_veh_blip_idx;
        case QNAV_GRP_PERSONAL_CARS:
            /* Active out-of-garage registered personal vehicles (green; never grey NPC cars). */
            return (c == QNAV_CAT_PERSONAL_VEH || qnav_blip_has_tag(b, QNAV_TAG_PERSONAL_VEH)) &&
                   qnav_blip_has_tag(b, QNAV_TAG_PERSONAL_VEH) &&
                   !qnav_blip_has_tag(b, QNAV_TAG_TEMP_VEH);
        case QNAV_GRP_MAIN_ICONS:
            if (c == QNAV_CAT_SAFEHOUSE || qnav_blip_has_tag(b, QNAV_TAG_SAFEHOUSE))
                return 1;
            if (c == QNAV_CAT_STORY_HUB)
                return !qnav_is_goods_fence_blip(b) && !qnav_is_veh_dropoff_blip(b);
            if (c == QNAV_CAT_MISSIONS_EXPL) {
                return !qnav_blip_has_tag(b, QNAV_TAG_EXPL_1) &&
                       !qnav_blip_has_tag(b, QNAV_TAG_EXPL_2) &&
                       !qnav_is_rob_purple_blip(b);
            }
            return 0;
        default:
            return 0;
    }
}

static inline int qnav_blip_matches_rule(const struct qnav_blip_info *b, const struct qnav_rule *r,
                                         const struct qnav_eval_ctx *ctx) {
    if (!b || !b->valid || !r) return 0;
    switch (r->kind) {
        case QNAV_RULE_GROUP: return qnav_blip_matches_group(b, r->val, ctx);
        case QNAV_RULE_CAT:   return b->cat == r->val;
        case QNAV_RULE_STYLE: return b->style == r->val;
        case QNAV_RULE_TAG:   return qnav_blip_has_tag(b, r->val);
        default:              return 0;
    }
}

static inline int qnav_blip_matches_list(const struct qnav_blip_info *b, const struct qnav_rule_list *rl,
                                         const struct qnav_eval_ctx *ctx) {
    if (!rl || rl->cnt <= 0) return 0;
    for (int i = 0; i < rl->cnt; i++) {
        if (qnav_blip_matches_rule(b, &rl->items[i], ctx)) return 1;
    }
    return 0;
}

static inline int qnav_rule_list_has_group(const struct qnav_rule_list *rl, uint32_t gid) {
    if (!rl) return 0;
    for (int i = 0; i < rl->cnt; i++) {
        if (rl->items[i].kind == QNAV_RULE_GROUP && rl->items[i].val == gid) return 1;
    }
    return 0;
}

static inline int qnav_bs_get(const uint8_t bs[QNAV_BITSET_BYTES], uint32_t idx) {
    return (idx < QNAV_MAX_BLIPS) ? ((bs[idx >> 3] >> (idx & 7u)) & 1u) : 0;
}

static inline int qnav_bs_set_unique(uint8_t bs[QNAV_BITSET_BYTES], uint32_t idx) {
    if (idx >= QNAV_MAX_BLIPS) return 0;
    uint8_t mask = (uint8_t)(1u << (idx & 7u));
    if (bs[idx >> 3] & mask) return 0;
    bs[idx >> 3] |= mask;
    return 1;
}

static inline int qnav_find_closest_for_rule(const struct qnav_blip_info *items, size_t n_items,
                                             const struct qnav_rule *rule,
                                             const struct qnav_rule_list *exc,
                                             const struct qnav_eval_ctx *ctx,
                                             uint32_t *out_idx) {
    int found = 0;
    float best_d2 = 0.0f;
    uint32_t best_idx = 0;
    for (size_t i = 0; i < n_items; i++) {
        const struct qnav_blip_info *b = &items[i];
        if (!b->valid || b->idx >= QNAV_MAX_BLIPS) continue;
        if (exc && qnav_blip_matches_list(b, exc, ctx)) continue;
        if (!qnav_blip_matches_rule(b, rule, ctx)) continue;
        if (!found || b->dist_sq < best_d2) {
            found = 1;
            best_d2 = b->dist_sq;
            best_idx = b->idx;
        }
    }
    if (found && out_idx) *out_idx = best_idx;
    return found;
}

static inline int qnav_collect_sorted(const struct qnav_blip_info *items, size_t n_items,
                                      const struct qnav_rule_list *inc,
                                      const struct qnav_rule_list *exc,
                                      const struct qnav_eval_ctx *ctx,
                                      float max_d2, int use_max_d2,
                                      uint32_t *out_idx, float *out_d2, int cap) {
    int n = 0;
    if (cap <= 0) return 0;
    for (size_t i = 0; i < n_items; i++) {
        const struct qnav_blip_info *b = &items[i];
        if (!b->valid || b->idx >= QNAV_MAX_BLIPS) continue;
        if (use_max_d2 && b->dist_sq > max_d2) continue;
        if (exc && qnav_blip_matches_list(b, exc, ctx)) continue;
        if (!qnav_blip_matches_list(b, inc, ctx)) continue;

        int dup = 0;
        for (int k = 0; k < n; k++) {
            if (out_idx[k] == b->idx) { dup = 1; break; }
        }
        if (dup) continue;

        if (n < cap || b->dist_sq < out_d2[n - 1]) {
            int pos = (n < cap) ? n++ : (cap - 1);
            while (pos > 0 && b->dist_sq < out_d2[pos - 1]) {
                out_idx[pos] = out_idx[pos - 1];
                out_d2[pos]  = out_d2[pos - 1];
                pos--;
            }
            out_idx[pos] = b->idx;
            out_d2[pos]  = b->dist_sq;
        }
    }
    return n;
}

static inline int qnav_tier_count(const struct qnav_cfg *cfg, int tier_idx) {
    if (!cfg) {
        static const int def[3] = { 6, 10, 15 };
        return def[tier_idx % QNAV_TIER_COUNT];
    }
    int idx = tier_idx % QNAV_TIER_COUNT;
    if (idx < 0) idx = 0;
    return qnav_clamp_i32(cfg->tier_counts[idx], 1, 64);
}

static inline int qnav_build_bitset(const struct qnav_blip_info *items, size_t n_items,
                                    int preset, int tier_idx,
                                    const struct qnav_cfg *cfg,
                                    const struct qnav_eval_ctx *ctx,
                                    uint8_t out_bitset[QNAV_BITSET_BYTES]) {
    if (out_bitset) memset(out_bitset, 0, QNAV_BITSET_BYTES);
    if (!items || !n_items || !cfg || !out_bitset ||
        preset < 0 || preset >= QNAV_PRESET_COUNT) {
        return 0;
    }

    struct qnav_eval_ctx ctx_eff = ctx ? *ctx : (struct qnav_eval_ctx){ 0, 0, 0, 0, QNAV_NO_BLIP_IDX };
    ctx_eff.has_live_specialty_tag = 0;

    int selected = 0;

    if (preset == QNAV_PRESET_QUICK_VANILLA) {
        if (tier_idx == QNAV_QT_VANILLA)
            return 0; /* Pure vanilla — caller sets filter_active = 0 */

        /* 1) Keep all main icons (missions, safehouses, personal cars, custom markers). */
        for (size_t i = 0; i < n_items; i++) {
            const struct qnav_blip_info *b = &items[i];
            if (!b->valid || b->idx >= QNAV_MAX_BLIPS) continue;
            if (qnav_blip_matches_list(b, &cfg->quick_exc, &ctx_eff)) continue;
            if (qnav_blip_matches_list(b, &cfg->quick_main_inc, &ctx_eff))
                selected += qnav_bs_set_unique(out_bitset, b->idx);
        }

        /* 2) Add 1 closest of each quick item (Gas/EV smart switch, ATM, Gym, etc.). */
        int has_gas = qnav_rule_list_has_group(&cfg->quick_inc, QNAV_GRP_GAS);
        int has_ev  = qnav_rule_list_has_group(&cfg->quick_inc, QNAV_GRP_EV);
        int fuel_pair = has_gas && has_ev;

        for (int i = 0; i < cfg->quick_inc.cnt; i++) {
            const struct qnav_rule *r = &cfg->quick_inc.items[i];
            if (fuel_pair && r->kind == QNAV_RULE_GROUP && r->val == QNAV_GRP_GAS) {
                if (ctx_eff.veh_is_ev) continue;
            }
            if (fuel_pair && r->kind == QNAV_RULE_GROUP && r->val == QNAV_GRP_EV) {
                if (!ctx_eff.veh_is_ev) continue;
                uint32_t idx = 0;
                if (qnav_find_closest_for_rule(items, n_items, r, &cfg->quick_exc, &ctx_eff, &idx)) {
                    selected += qnav_bs_set_unique(out_bitset, idx);
                } else {
                    struct qnav_rule gas_r = { QNAV_RULE_GROUP, QNAV_GRP_GAS };
                    if (qnav_find_closest_for_rule(items, n_items, &gas_r, &cfg->quick_exc, &ctx_eff, &idx))
                        selected += qnav_bs_set_unique(out_bitset, idx);
                }
                continue;
            }
            uint32_t idx = 0;
            if (qnav_find_closest_for_rule(items, n_items, r, &cfg->quick_exc, &ctx_eff, &idx))
                selected += qnav_bs_set_unique(out_bitset, idx);
        }
        return selected;
    }

    if (preset == QNAV_PRESET_AUTO_TRANSIT) {
        /* Detect whether Rockstar's live blue specialty mod shop tag (0x392D5F64) is present. */
        for (size_t i = 0; i < n_items; i++) {
            const struct qnav_blip_info *b = &items[i];
            if (b->valid && qnav_blip_has_tag(b, QNAV_TAG_MOD_SHOP) &&
                qnav_blip_has_tag(b, QNAV_TAG_SPECIALTY_MOD)) {
                ctx_eff.has_live_specialty_tag = 1;
                break;
            }
        }

        for (int i = 0; i < cfg->auto_closest_inc.cnt; i++) {
            uint32_t idx = 0;
            if (qnav_find_closest_for_rule(items, n_items, &cfg->auto_closest_inc.items[i],
                                           &cfg->auto_exc, &ctx_eff, &idx)) {
                selected += qnav_bs_set_unique(out_bitset, idx);
            }
        }
        float r = (float)cfg->auto_nearby_radius_m;
        float max_d2 = r * r;
        uint32_t nidx[QNAV_AUTO_NEARBY_CAP];
        float    nd2[QNAV_AUTO_NEARBY_CAP];
        int nn = qnav_collect_sorted(items, n_items, &cfg->auto_nearby_inc, &cfg->auto_exc,
                                     &ctx_eff, max_d2, 1, nidx, nd2, QNAV_AUTO_NEARBY_CAP);
        for (int i = 0; i < nn; i++)
            selected += qnav_bs_set_unique(out_bitset, nidx[i]);
        /* Optional main two out-of-garage personal cars (toggled via Cross on Auto tab). */
        if (tier_idx == QNAV_AT_CARS_ON) {
            for (size_t i = 0; i < n_items; i++) {
                const struct qnav_blip_info *b = &items[i];
                if (!b->valid || b->idx >= QNAV_MAX_BLIPS) continue;
                if (qnav_blip_matches_list(b, &cfg->auto_exc, &ctx_eff)) continue;
                if (qnav_blip_matches_list(b, &cfg->auto_cars_inc, &ctx_eff))
                    selected += qnav_bs_set_unique(out_bitset, b->idx);
            }
        }
        return selected;
    }

    if (preset == QNAV_PRESET_UTILITIES || preset == QNAV_PRESET_EXPLORATION) {
        int n_want = qnav_tier_count(cfg, tier_idx);
        const struct qnav_rule_list *inc = (preset == QNAV_PRESET_UTILITIES) ? &cfg->util_inc : &cfg->expl_inc;
        const struct qnav_rule_list *exc = (preset == QNAV_PRESET_UTILITIES) ? &cfg->util_exc : &cfg->expl_exc;
        uint32_t bidx[64];
        float    bd2[64];
        int nb = qnav_collect_sorted(items, n_items, inc, exc, &ctx_eff, 0.0f, 0, bidx, bd2, n_want);
        for (int i = 0; i < nb; i++)
            selected += qnav_bs_set_unique(out_bitset, bidx[i]);
        return selected;
    }

    if (preset == QNAV_PRESET_ROBBERIES) {
        int n_want = qnav_tier_count(cfg, tier_idx);
        uint32_t ta_i[QNAV_ROB_POOL_CAP], tb_i[QNAV_ROB_POOL_CAP], tc_i[QNAV_ROB_POOL_CAP], td_i[QNAV_ROB_POOL_CAP];
        float    ta_d[QNAV_ROB_POOL_CAP], tb_d[QNAV_ROB_POOL_CAP], tc_d[QNAV_ROB_POOL_CAP], td_d[QNAV_ROB_POOL_CAP];

        int na = qnav_collect_sorted(items, n_items, &cfg->rob_tier_a, &cfg->rob_exc, &ctx_eff, 0.0f, 0, ta_i, ta_d, QNAV_ROB_POOL_CAP);
        int nb = qnav_collect_sorted(items, n_items, &cfg->rob_tier_b, &cfg->rob_exc, &ctx_eff, 0.0f, 0, tb_i, tb_d, QNAV_ROB_POOL_CAP);
        int nc = qnav_collect_sorted(items, n_items, &cfg->rob_tier_c, &cfg->rob_exc, &ctx_eff, 0.0f, 0, tc_i, tc_d, QNAV_ROB_POOL_CAP);
        int nd = qnav_collect_sorted(items, n_items, &cfg->rob_tier_d, &cfg->rob_exc, &ctx_eff, 0.0f, 0, td_i, td_d, QNAV_ROB_POOL_CAP);

        uint8_t rob_picked[QNAV_BITSET_BYTES];
        memset(rob_picked, 0, sizeof rob_picked);
        int rsel = 0;

        /* 1) Guarantee up to 1 closest from each available Tier A, B, and C. */
        if (na > 0 && rsel < n_want && qnav_bs_set_unique(rob_picked, ta_i[0])) rsel++;
        for (int i = 0; i < nb && rsel < n_want; i++) {
            if (!qnav_bs_get(rob_picked, tb_i[i])) {
                qnav_bs_set_unique(rob_picked, tb_i[i]);
                rsel++;
                break;
            }
        }
        for (int i = 0; i < nc && rsel < n_want; i++) {
            if (!qnav_bs_get(rob_picked, tc_i[i])) {
                qnav_bs_set_unique(rob_picked, tc_i[i]);
                rsel++;
                break;
            }
        }

        /* 2) Fill remaining slots up to n_want with closest remaining from A + B + C merged. */
        int pa = 0, pb = 0, pc = 0;
        while (rsel < n_want) {
            while (pa < na && qnav_bs_get(rob_picked, ta_i[pa])) pa++;
            while (pb < nb && qnav_bs_get(rob_picked, tb_i[pb])) pb++;
            while (pc < nc && qnav_bs_get(rob_picked, tc_i[pc])) pc++;
            if (pa >= na && pb >= nb && pc >= nc) break;

            int best_t = -1;
            float best_d = 0.0f;
            if (pa < na) { best_t = 0; best_d = ta_d[pa]; }
            if (pb < nb && (best_t < 0 || tb_d[pb] < best_d)) { best_t = 1; best_d = tb_d[pb]; }
            if (pc < nc && (best_t < 0 || tc_d[pc] < best_d)) { best_t = 2; best_d = tc_d[pc]; }

            uint32_t pick = (best_t == 0) ? ta_i[pa++] : (best_t == 1) ? tb_i[pb++] : tc_i[pc++];
            if (qnav_bs_set_unique(rob_picked, pick)) rsel++;
        }

        /* 3) Fall back to Tier D (Stick-Ups) ONLY if A + B + C could not fill n_want. */
        for (int i = 0; i < nd && rsel < n_want; i++) {
            if (qnav_bs_set_unique(rob_picked, td_i[i])) rsel++;
        }

        for (size_t i = 0; i < QNAV_BITSET_BYTES; i++)
            out_bitset[i] |= rob_picked[i];
        selected = rsel;

        /* 4) Always include 1 closest per rule in rob_always (all unlocked Goods Fences). */
        for (int i = 0; i < cfg->rob_always.cnt; i++) {
            uint32_t idx = 0;
            if (qnav_find_closest_for_rule(items, n_items, &cfg->rob_always.items[i],
                                           &cfg->rob_exc, &ctx_eff, &idx)) {
                selected += qnav_bs_set_unique(out_bitset, idx);
            }
        }

        /* 5) Include 1 closest Vehicle Drop-Off ONLY if active within session window. */
        if (ctx_eff.veh_dropoff_active) {
            for (int i = 0; i < cfg->rob_veh_dropoff.cnt; i++) {
                uint32_t idx = 0;
                if (qnav_find_closest_for_rule(items, n_items, &cfg->rob_veh_dropoff.items[i],
                                               &cfg->rob_exc, &ctx_eff, &idx)) {
                    selected += qnav_bs_set_unique(out_bitset, idx);
                }
            }
        }
        return selected;
    }

    return 0;
}

static inline int qnav_format_prompt(char *out, size_t cap, int preset, int count,
                                     int tier_idx, int edge_arrows,
                                     const struct qnav_cfg *cfg,
                                     const struct qnav_eval_ctx *ctx) {
    if (!out || !cap) return 0;
    if (preset < 0 || preset >= QNAV_PRESET_COUNT) preset = QNAV_PRESET_QUICK_VANILLA;

    if (preset == QNAV_PRESET_QUICK_VANILLA) {
        if (tier_idx == QNAV_QT_VANILLA) {
            return snprintf(out, cap,
                "Cycle  |  " QNAV_TOK_L2_R2 " Quick + Vanilla  |  " QNAV_TOK_CROSS " Vanilla");
        }
        const char *ev_tag = (ctx && ctx->veh_is_ev) ? " [EV]" : "";
        return snprintf(out, cap,
            "Cycle  |  " QNAV_TOK_L2_R2 " Quick + Vanilla%s (%d)  |  " QNAV_TOK_CROSS " Quick  |  " QNAV_TOK_TOUCHPAD " 360: %s",
            ev_tag, count, edge_arrows ? "ON" : "OFF");
    }

    if (preset == QNAV_PRESET_AUTO_TRANSIT) {
        return snprintf(out, cap,
            "Cycle  |  " QNAV_TOK_L2_R2 " %s (%d)  |  " QNAV_TOK_CROSS " Cars: %s  |  " QNAV_TOK_TOUCHPAD " 360: %s",
            QNAV_PRESETS[preset].name, count, (tier_idx == QNAV_AT_CARS_ON) ? "ON" : "OFF", edge_arrows ? "ON" : "OFF");
    }

    int n_want = qnav_tier_count(cfg, tier_idx);
    return snprintf(out, cap,
        "Cycle  |  " QNAV_TOK_L2_R2 " %s (%d)  |  " QNAV_TOK_CROSS " Top %d  |  " QNAV_TOK_TOUCHPAD " 360: %s",
        QNAV_PRESETS[preset].name, count, n_want, edge_arrows ? "ON" : "OFF");
}
