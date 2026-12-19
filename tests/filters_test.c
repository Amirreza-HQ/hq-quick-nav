#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "filters.h"

static int bit_is_set(const uint8_t bs[QNAV_BITSET_BYTES], uint32_t idx) {
    return (bs[idx >> 3] >> (idx & 7u)) & 1u;
}

static struct qnav_blip_info mk(uint32_t idx, uint32_t cat, uint32_t style, float dist_m, uint32_t t0, uint32_t t1) {
    struct qnav_blip_info b;
    memset(&b, 0, sizeof b);
    b.idx = idx;
    b.cat = cat;
    b.style = style;
    b.dist_sq = dist_m * dist_m;
    b.valid = 1;
    if (t0) b.tags[b.tag_cnt++] = t0;
    if (t1) b.tags[b.tag_cnt++] = t1;
    return b;
}

int main(void) {
    /* 1) Config defaults, custom parse, format round-trip */
    struct qnav_cfg cfg;
    qnav_cfg_defaults(&cfg);
    assert(cfg.config_version == 3);
    assert(cfg.default_tab == 1);
    assert(cfg.tier_counts[0] == 6 && cfg.tier_counts[1] == 10 && cfg.tier_counts[2] == 15);
    assert(cfg.auto_nearby_radius_m == 300);
    assert(cfg.veh_dropoff_window_min == 40);

    qnav_cfg_parse(&cfg,
        "config_version=3\n"
        "default_tab=2\n"
        "tier_counts=4,8,12\n"
        "auto_nearby_radius_m=450\n"
        "veh_dropoff_window_min=25\n"
        "quick_inc=gas,ev,atm,style:0x12345678\n"
        "util_exc=gas,tag:0xDEADBEEF\n"
        "ev_models=0x1004EDA4, 0xAABBCCDD\n"
        "gas_models=0xA4D99B7D\n");
    assert(cfg.default_tab == 2);
    assert(cfg.tier_counts[0] == 4 && cfg.tier_counts[1] == 8 && cfg.tier_counts[2] == 12);
    assert(cfg.auto_nearby_radius_m == 450);
    assert(cfg.veh_dropoff_window_min == 25);
    assert(cfg.quick_inc.cnt == 4);
    assert(cfg.quick_inc.items[3].kind == QNAV_RULE_STYLE && cfg.quick_inc.items[3].val == 0x12345678u);
    assert(cfg.util_exc.cnt == 2);
    assert(cfg.util_exc.items[1].kind == QNAV_RULE_TAG && cfg.util_exc.items[1].val == 0xDEADBEEFu);
    assert(cfg.ev_model_cnt == 2 && cfg.ev_models[0] == 0x1004EDA4u);
    assert(cfg.gas_model_cnt == 1 && cfg.gas_models[0] == 0xA4D99B7Du);

    char fmt[4096];
    int fn = qnav_cfg_format(fmt, sizeof fmt, &cfg);
    assert(fn > 100 && fn < (int)sizeof fmt);
    assert(strstr(fmt, "tier_counts=4,8,12") != NULL);
    assert(strstr(fmt, "style:0x12345678") != NULL);
    assert(strstr(fmt, "tag:0xDEADBEEF") != NULL);
    assert(strstr(fmt, "ev_models=0x1004EDA4,0xAABBCCDD") != NULL);

    /* 2) veh_db.h verified GTA VI lookups */
    const struct qnav_veh_entry *ve;
    ve = qnav_veh_lookup(0x1004EDA4u); /* '78 Tulip M-100 */
    assert(ve && ve->veh_class == QNAV_VCLS_MUSCLE && ve->is_ev == 0);
    ve = qnav_veh_lookup(0xA4D99B7Du); /* Raiden */
    assert(ve && ve->is_ev == 1);
    ve = qnav_veh_lookup(0x91CA96EEu); /* Neon */
    assert(ve && ve->is_ev == 1);
    ve = qnav_veh_lookup(0x015E402Du); /* FAN-E */
    assert(ve && ve->is_ev == 1);
    ve = qnav_veh_lookup(0x0535315Eu); /* Pulsebike */
    assert(ve && ve->is_ev == 1);
    assert(qnav_veh_lookup(0xDEADC0DEu) == NULL);

    /* Restore default config for tab tests */
    qnav_cfg_defaults(&cfg);
    uint8_t bs[QNAV_BITSET_BYTES];
    struct qnav_eval_ctx ctx;

    /* 3) Quick + Vanilla: Gas vs EV switching + fallback */
    struct qnav_blip_info quick_items[] = {
        mk(10, QNAV_CAT_GAS_FOOD,  QNAV_STYLE_GAS,  50.0f, QNAV_TAG_GAS, 0),
        mk(11, QNAV_CAT_GAS_FOOD,  QNAV_STYLE_GAS, 250.0f, QNAV_TAG_GAS, 0),
        mk(12, QNAV_CAT_MISC,      QNAV_STYLE_EV,   90.0f, 0, 0),
        mk(13, QNAV_CAT_MISC,      QNAV_STYLE_EV,  300.0f, 0, 0),
        mk(14, QNAV_CAT_MISC,      QNAV_STYLE_ATM, 120.0f, QNAV_TAG_ATM, 0),
        mk(15, QNAV_CAT_MISC,      QNAV_STYLE_ATM, 400.0f, QNAV_TAG_ATM, 0),
        mk(16, QNAV_CAT_ACTIVITIES,QNAV_STYLE_GYM, 800.0f, 0, 0),
        mk(17, QNAV_CAT_ACTIVITIES,QNAV_STYLE_GYM, 1900.0f, 0, 0),
    };
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 0 };
    int n = qnav_build_bitset(quick_items, 8, QNAV_PRESET_QUICK_VANILLA, 0, &cfg, &ctx, bs);
    assert(n == 3);
    assert(bit_is_set(bs, 10) && bit_is_set(bs, 14) && bit_is_set(bs, 16));
    assert(!bit_is_set(bs, 12) && !bit_is_set(bs, 11));

    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_SEDAN, 1, 0 };
    n = qnav_build_bitset(quick_items, 8, QNAV_PRESET_QUICK_VANILLA, 0, &cfg, &ctx, bs);
    assert(n == 3);
    assert(bit_is_set(bs, 12) && bit_is_set(bs, 14) && bit_is_set(bs, 16));
    assert(!bit_is_set(bs, 10));

    /* EV fallback to Gas if no EV chargers exist in pool */
    struct qnav_blip_info quick_no_ev[] = {
        mk(10, QNAV_CAT_GAS_FOOD,  QNAV_STYLE_GAS,  50.0f, QNAV_TAG_GAS, 0),
        mk(14, QNAV_CAT_MISC,      QNAV_STYLE_ATM, 120.0f, QNAV_TAG_ATM, 0),
        mk(16, QNAV_CAT_ACTIVITIES,QNAV_STYLE_GYM, 800.0f, 0, 0),
    };
    n = qnav_build_bitset(quick_no_ev, 3, QNAV_PRESET_QUICK_VANILLA, 0, &cfg, &ctx, bs);
    assert(n == 3 && bit_is_set(bs, 10) && bit_is_set(bs, 14) && bit_is_set(bs, 16));

    /* 4) Auto & Transit: specialty dedup vs separate + 300m nearby cutoff */
    struct qnav_blip_info auto_items[] = {
        mk(20, QNAV_CAT_SHOPS_AUTO, QNAV_STYLE_PAY_N_SPRAY, 200.0f, QNAV_TAG_PAY_N_SPRAY, 0),
        mk(21, QNAV_CAT_SHOPS_AUTO, 0x38BDCA70u,            100.0f, QNAV_TAG_MOD_SHOP, 0), /* Rideout (Donk) */
        mk(22, QNAV_CAT_SHOPS_AUTO, 0x7AC08618u,            600.0f, QNAV_TAG_MOD_SHOP, 0), /* Capri Classic (Muscle) */
        mk(23, QNAV_CAT_GAS_FOOD,   QNAV_STYLE_CAR_WASH,    250.0f, 0, 0),                 /* <= 300m */
        mk(24, QNAV_CAT_GAS_FOOD,   QNAV_STYLE_CAR_WASH,    350.0f, 0, 0),                 /* > 300m */
        mk(25, QNAV_CAT_TRANSIT,    QNAV_STYLE_BUS_TRAIN,   180.0f, 0, 0),                 /* <= 300m */
        mk(26, QNAV_CAT_TRANSIT,    QNAV_STYLE_FERRY,       420.0f, 0, 0),                 /* > 300m */
        mk(27, QNAV_CAT_GAS_FOOD,   QNAV_STYLE_RENTAL_1,    290.0f, 0, 0),                 /* <= 300m */
    };
    /* Muscle car: closest mod shop (21 Rideout) != specialty (22 Capri Classic) -> BOTH shown */
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 0 };
    n = qnav_build_bitset(auto_items, 8, QNAV_PRESET_AUTO_TRANSIT, 0, &cfg, &ctx, bs);
    assert(n == 6);
    assert(bit_is_set(bs, 20) && bit_is_set(bs, 21) && bit_is_set(bs, 22));
    assert(bit_is_set(bs, 23) && bit_is_set(bs, 25) && bit_is_set(bs, 27));
    assert(!bit_is_set(bs, 24) && !bit_is_set(bs, 26));

    /* Donk: closest mod shop (21 Rideout) IS specialty -> deduplicated (5 instead of 6) */
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_DONK, 0, 0 };
    n = qnav_build_bitset(auto_items, 8, QNAV_PRESET_AUTO_TRANSIT, 0, &cfg, &ctx, bs);
    assert(n == 5);
    assert(bit_is_set(bs, 20) && bit_is_set(bs, 21) && !bit_is_set(bs, 22));

    /* 5) Utilities: Top N (6/10/15), excludes gas / car wash / rental */
    struct qnav_blip_info util_items[12];
    for (int i = 0; i < 8; i++)
        util_items[i] = mk(100u + (uint32_t)i, QNAV_CAT_GAS_FOOD, 0x881D1193u, 50.0f + i * 20.0f, 0, 0);
    util_items[8]  = mk(108, QNAV_CAT_SHOPS_AUTO, 0xB634C66Cu, 40.0f, QNAV_TAG_STYLE, 0);
    util_items[9]  = mk(109, QNAV_CAT_SHOPS_AUTO, QNAV_STYLE_GUNS_1, 30.0f, QNAV_TAG_GUNS, 0);
    util_items[10] = mk(110, QNAV_CAT_GAS_FOOD, QNAV_STYLE_GAS, 10.0f, QNAV_TAG_GAS, 0);
    util_items[11] = mk(111, QNAV_CAT_GAS_FOOD, QNAV_STYLE_CAR_WASH, 12.0f, 0, 0);
    n = qnav_build_bitset(util_items, 12, QNAV_PRESET_UTILITIES, 0, &cfg, &ctx, bs);
    assert(n == 6);
    assert(!bit_is_set(bs, 110) && !bit_is_set(bs, 111));
    assert(bit_is_set(bs, 109) && bit_is_set(bs, 108) && bit_is_set(bs, 100));
    n = qnav_build_bitset(util_items, 12, QNAV_PRESET_UTILITIES, 1, &cfg, &ctx, bs);
    assert(n == 10);

    /* 6) Exploration: excludes Pawn Shop, ATM, EV */
    struct qnav_blip_info expl_items[] = {
        mk(200, QNAV_CAT_ACTIVITIES,    0x3E16338Au,     100.0f, 0, 0),
        mk(201, QNAV_CAT_MISC,          0xADFD162Au,     120.0f, 0, 0), /* hoop */
        mk(202, QNAV_CAT_MISSIONS_EXPL, 0x84BA40CCu,     140.0f, QNAV_TAG_EXPL_1, 0),
        mk(203, QNAV_CAT_SMASH_GRAB,    QNAV_STYLE_PAWN,  50.0f, QNAV_TAG_SMASH_GRAB, 0),
        mk(204, QNAV_CAT_MISC,          QNAV_STYLE_ATM,   30.0f, QNAV_TAG_ATM, 0),
        mk(205, QNAV_CAT_MISC,          QNAV_STYLE_EV,    20.0f, 0, 0),
    };
    n = qnav_build_bitset(expl_items, 6, QNAV_PRESET_EXPLORATION, 0, &cfg, &ctx, bs);
    assert(n == 3);
    assert(bit_is_set(bs, 200) && bit_is_set(bs, 201) && bit_is_set(bs, 202));
    assert(!bit_is_set(bs, 203) && !bit_is_set(bs, 204) && !bit_is_set(bs, 205));

    /* 7) Robberies: A/B/C >=1 each, A+B+C fill, D fallback only when < N, always Goods Fence, optional Vehicle Drop-Off */
    struct qnav_blip_info rob_items[] = {
        mk(300, QNAV_CAT_MISSIONS_EXPL, QNAV_STYLE_ROB_PURP_VEH_1, 900.0f, QNAV_TAG_ROB_PURP_1, 0), /* A */
        mk(301, QNAV_CAT_ILLEGAL_OPS,   0x2E52CD0Fu,               800.0f, 0, 0),                   /* B */
        mk(302, QNAV_CAT_ILLEGAL_OPS,   0x41E65AA9u,               850.0f, 0, 0),                   /* B */
        mk(303, QNAV_CAT_SMASH_GRAB,    QNAV_STYLE_PAWN,           100.0f, QNAV_TAG_SMASH_GRAB, 0), /* C */
        mk(304, QNAV_CAT_SMASH_GRAB,    QNAV_STYLE_JEWELRY_1,      150.0f, QNAV_TAG_SMASH_GRAB, 0), /* C */
        mk(305, QNAV_CAT_SMASH_GRAB,    QNAV_STYLE_JEWELRY_2,      200.0f, QNAV_TAG_SMASH_GRAB, 0), /* C */
        mk(306, QNAV_CAT_SMASH_GRAB,    QNAV_STYLE_PAWN,           250.0f, QNAV_TAG_SMASH_GRAB, 0), /* C */
        mk(310, QNAV_CAT_GAS_FOOD,      QNAV_STYLE_STICKUP,         15.0f, 0, 0),                   /* D (very close!) */
        mk(311, QNAV_CAT_FENCES,        QNAV_STYLE_FENCE_TYRONE,   500.0f, QNAV_TAG_GOODS_FENCE, 0),
        mk(312, QNAV_CAT_FENCES,        QNAV_STYLE_FENCE_DUNK,     950.0f, QNAV_TAG_GOODS_FENCE, 0),
        mk(313, QNAV_CAT_FENCES,        QNAV_STYLE_FENCE_MOSES,    400.0f, QNAV_TAG_VEH_DROPOFF, 0),
    };
    /* Enough A+B+C (7 >= 6), dropoff=0 -> 6 targets + 1 Goods Fence (311) = 7; NO stickup (310), NO Moses (313) */
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 0 };
    n = qnav_build_bitset(rob_items, 11, QNAV_PRESET_ROBBERIES, 0, &cfg, &ctx, bs);
    assert(n == 7);
    assert(bit_is_set(bs, 300) && bit_is_set(bs, 301) && bit_is_set(bs, 303));
    assert(bit_is_set(bs, 304) && bit_is_set(bs, 305) && bit_is_set(bs, 306));
    assert(bit_is_set(bs, 311) && !bit_is_set(bs, 312));
    assert(!bit_is_set(bs, 310) && !bit_is_set(bs, 313) && !bit_is_set(bs, 302));

    /* Tier 1 (Top 10): only 7 A+B+C exist -> falls back to Stick-Up (310); dropoff=1 -> adds Moses (313)! */
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 1 };
    n = qnav_build_bitset(rob_items, 11, QNAV_PRESET_ROBBERIES, 1, &cfg, &ctx, bs);
    assert(n == 10); /* 7 ABC + 1 D + 1 Goods Fence + 1 Moses */
    assert(bit_is_set(bs, 302) && bit_is_set(bs, 310) && bit_is_set(bs, 311) && bit_is_set(bs, 313));

    /* 8) Prompt formatting */
    char pbuf[QNAV_PROMPT_CAP];
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_SEDAN, 1, 0 };
    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_QUICK_VANILLA, 3, 0, 1, &cfg, &ctx);
    assert(strstr(pbuf, "Quick + Vanilla [EV] (+3)") != NULL);
    assert(strstr(pbuf, "Top") == NULL);

    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_ROBBERIES, 7, 0, 1, &cfg, &ctx);
    assert(strstr(pbuf, "Robberies (7)") != NULL);
    assert(strstr(pbuf, "Top 6") != NULL);

    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_VANILLA, 0, 0, 0, &cfg, &ctx);
    assert(strstr(pbuf, "Vanilla") != NULL);

    printf("filters_test: PASS\n");
    return 0;
}
