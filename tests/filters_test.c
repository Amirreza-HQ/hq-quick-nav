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
    /* 1) Config v7 defaults, custom parse, format round-trip */
    struct qnav_cfg cfg;
    qnav_cfg_defaults(&cfg);
    assert(cfg.config_version == 7);
    assert(cfg.default_tab == 0);
    assert(cfg.always_reset_tab == 1);
    assert(cfg.tier_counts[0] == 6 && cfg.tier_counts[1] == 10 && cfg.tier_counts[2] == 15);
    assert(cfg.auto_nearby_radius_m == 300);
    assert(cfg.veh_dropoff_window_min == 40);
    assert(cfg.hud_enabled == 1);
    assert(cfg.ui_pos == QNAV_UI_POS_BOTTOM_LEFT);
    assert(cfg.toast == 0);
    assert(cfg.quick_main_inc.cnt == 2 &&
           cfg.quick_main_inc.items[0].val == QNAV_GRP_MAIN_ICONS &&
           cfg.quick_main_inc.items[1].val == QNAV_GRP_LAST_VEH);
    assert(cfg.auto_cars_inc.cnt == 1 &&
           cfg.auto_cars_inc.items[0].val == QNAV_GRP_PERSONAL_CARS);

    qnav_cfg_parse(&cfg,
        "config_version=7\n"
        "default_tab=1\n"
        "always_reset_tab=0\n"
        "tier_counts=4,8,12\n"
        "auto_nearby_radius_m=450\n"
        "veh_dropoff_window_min=25\n"
        "hud=1\n"
        "ui_pos=top_left\n"
        "toast=0\n"
        "quick_main_inc=main_icons,last_veh\n"
        "auto_cars_inc=personal_cars\n"
        "quick_inc=gas,ev,atm,style:0x12345678\n"
        "util_exc=gas,tag:0xDEADBEEF\n"
        "ev_models=0x1004EDA4, 0xAABBCCDD\n"
        "gas_models=0xA4D99B7D\n");
    assert(cfg.default_tab == 1);
    assert(cfg.always_reset_tab == 0);
    assert(cfg.tier_counts[0] == 4 && cfg.tier_counts[1] == 8 && cfg.tier_counts[2] == 12);
    assert(cfg.auto_nearby_radius_m == 450);
    assert(cfg.veh_dropoff_window_min == 25);
    assert(cfg.hud_enabled == 1);
    assert(cfg.ui_pos == QNAV_UI_POS_TOP_LEFT);
    assert(cfg.toast == 0);
    assert(cfg.quick_inc.cnt == 4);
    assert(cfg.quick_inc.items[3].kind == QNAV_RULE_STYLE && cfg.quick_inc.items[3].val == 0x12345678u);
    assert(cfg.util_exc.cnt == 2);
    assert(cfg.util_exc.items[1].kind == QNAV_RULE_TAG && cfg.util_exc.items[1].val == 0xDEADBEEFu);
    assert(cfg.ev_model_cnt == 2 && cfg.ev_models[0] == 0x1004EDA4u);
    assert(cfg.gas_model_cnt == 1 && cfg.gas_models[0] == 0xA4D99B7Du);

    char fmt[4096];
    int fn = qnav_cfg_format(fmt, sizeof fmt, &cfg);
    assert(fn > 100 && fn < (int)sizeof fmt);
    assert(strstr(fmt, "config_version=7") != NULL);
    assert(strstr(fmt, "hud=1") != NULL);
    assert(strstr(fmt, "ui_pos=top_left") != NULL);
    assert(strstr(fmt, "always_reset_tab=0") != NULL);
    assert(strstr(fmt, "quick_main_inc=main_icons,last_veh") != NULL);
    assert(strstr(fmt, "auto_cars_inc=personal_cars") != NULL);
    assert(strstr(fmt, "tier_counts=4,8,12") != NULL);

    /* 2) veh_db.h verified GTA VI lookups + Capri Classic only for muscle fallback */
    const struct qnav_veh_entry *ve;
    ve = qnav_veh_lookup(0x1004EDA4u); /* '78 Tulip M-100 */
    assert(ve && ve->veh_class == QNAV_VCLS_MUSCLE && ve->is_ev == 0);
    assert(qnav_style_matches_veh_specialty(0x7AC08618u, QNAV_VCLS_MUSCLE) == 1); /* Capri Classic */
    assert(qnav_style_matches_veh_specialty(0xEC0FFCD0u, QNAV_VCLS_MUSCLE) == 0); /* Stockyard is HotRod */
    ve = qnav_veh_lookup(0xA4D99B7Du); /* Raiden */
    assert(ve && ve->is_ev == 1);
    ve = qnav_veh_lookup(0x91CA96EEu); /* Neon */
    assert(ve && ve->is_ev == 1);
    assert(qnav_veh_lookup(0xDEADC0DEu) == NULL);

    /* Restore default config for tab tests */
    qnav_cfg_defaults(&cfg);
    uint8_t bs[QNAV_BITSET_BYTES];
    struct qnav_eval_ctx ctx;

    /* 3) Tab 0 Tier 0 (Quick): keeps main_icons + 1 closest Gas/EV, ATM, Gym; hides clutter & Tyrone! */
    struct qnav_blip_info quick_items[] = {
        mk( 1, QNAV_CAT_STORY_HUB,    0xE8780CB6u,    900.0f, 0, 0),                        /* Story Hub */
        mk( 2, QNAV_CAT_MISSIONS_EXPL,0x0A626622u,    500.0f, 0, 0),                        /* Main Mission */
        mk( 3, QNAV_CAT_SAFEHOUSE,    0x9386A142u,    300.0f, QNAV_TAG_SAFEHOUSE, 0),       /* Safehouse */
        mk( 4, QNAV_CAT_PERSONAL_VEH, 0x682549AAu,     20.0f, QNAV_TAG_PERSONAL_VEH, 0),    /* Personal Car */
        mk( 5, QNAV_CAT_USER_MARKER,  0x67FA19ACu,    700.0f, 0, 0),                        /* Custom Pin */
        mk( 6, QNAV_CAT_STORY_HUB,    QNAV_STYLE_FENCE_TYRONE, 400.0f, QNAV_TAG_GOODS_FENCE, 0), /* Tyrone moved to story cat -> excluded from main_icons */
        mk( 7, QNAV_CAT_GAS_FOOD,     QNAV_STYLE_STICKUP, 15.0f, 0, 0),                     /* Clutter convenience store */
        mk( 8, QNAV_CAT_SMASH_GRAB,   QNAV_STYLE_PAWN,    60.0f, QNAV_TAG_SMASH_GRAB, 0),   /* Pawn shop */
        mk( 9, QNAV_CAT_MISSIONS_EXPL,0x84BA40CCu,    100.0f, QNAV_TAG_EXPL_1, 0),          /* Exploration stranger */
        mk(10, QNAV_CAT_GAS_FOOD,     QNAV_STYLE_GAS,  50.0f, QNAV_TAG_GAS, 0),
        mk(11, QNAV_CAT_GAS_FOOD,     QNAV_STYLE_GAS, 250.0f, QNAV_TAG_GAS, 0),
        mk(12, QNAV_CAT_MISC,         QNAV_STYLE_EV,   90.0f, 0, 0),
        mk(13, QNAV_CAT_MISC,         QNAV_STYLE_EV_2, 70.0f, 0, 0),
        mk(14, QNAV_CAT_MISC,         QNAV_STYLE_ATM, 120.0f, QNAV_TAG_ATM, 0),
        mk(16, QNAV_CAT_ACTIVITIES,   QNAV_STYLE_GYM, 800.0f, 0, 0),
    };
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 0, 0, 4u }; /* last driven = personal car 4 */
    int n = qnav_build_bitset(quick_items, 15, QNAV_PRESET_QUICK_VANILLA, QNAV_QT_QUICK, &cfg, &ctx, bs);
    assert(n == 7); /* 3 main_icons + last_veh(4) + Gas(10) + ATM(14) + Gym(16) */
    assert(bit_is_set(bs, 1) && bit_is_set(bs, 2) && bit_is_set(bs, 3) && bit_is_set(bs, 4));
    assert(!bit_is_set(bs, 5)); /* custom map marker OFF by default */
    assert(bit_is_set(bs, 10) && bit_is_set(bs, 14) && bit_is_set(bs, 16));
    assert(!bit_is_set(bs, 6) && !bit_is_set(bs, 7) && !bit_is_set(bs, 8) && !bit_is_set(bs, 9));
    assert(!bit_is_set(bs, 11) && !bit_is_set(bs, 12) && !bit_is_set(bs, 13));

    /* Quick tab with grey NPC car as last_veh shows ONLY the grey NPC car (not inactive personal car!) */
    struct qnav_blip_info quick_veh[] = {
        mk( 1, QNAV_CAT_SAFEHOUSE,    0x9386A142u, 300.0f, QNAV_TAG_SAFEHOUSE, 0),
        mk( 4, QNAV_CAT_PERSONAL_VEH, 0x682549AAu, 45.0f,  QNAV_TAG_PERSONAL_VEH, 0x3081450Du),
        mk( 5, QNAV_CAT_PERSONAL_VEH, 0x682549AAu, 3300.0f,QNAV_TAG_PERSONAL_VEH, 0x1F3EF202u),
        mk( 6, QNAV_CAT_PERSONAL_VEH, 0x682549AAu, 11.9f,  QNAV_TAG_TEMP_VEH, 0), /* grey NPC car */
    };
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 0, 0, 6u };
    n = qnav_build_bitset(quick_veh, 4, QNAV_PRESET_QUICK_VANILLA, QNAV_QT_QUICK, &cfg, &ctx, bs);
    assert(n == 2 && bit_is_set(bs, 1) && bit_is_set(bs, 6) && !bit_is_set(bs, 4) && !bit_is_set(bs, 5));

    /* Opting in via quick_main_inc=main_icons,map_markers,last_veh includes custom map markers */
    struct qnav_cfg cfg_mk;
    qnav_cfg_parse(&cfg_mk, "config_version=7\nquick_main_inc=main_icons,map_markers,last_veh\n");
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 0, 0, 4u };
    n = qnav_build_bitset(quick_items, 15, QNAV_PRESET_QUICK_VANILLA, QNAV_QT_QUICK, &cfg_mk, &ctx, bs);
    assert(n == 8 && bit_is_set(bs, 5));

    /* EV switches Gas -> closest EV Charger (including second style 0x23A38653u!) */
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_SEDAN, 1, 0, 0, 4u };
    n = qnav_build_bitset(quick_items, 15, QNAV_PRESET_QUICK_VANILLA, QNAV_QT_QUICK, &cfg, &ctx, bs);
    assert(n == 7 && bit_is_set(bs, 13) && !bit_is_set(bs, 12) && !bit_is_set(bs, 10));

    /* Second EV Charger style is excluded from Exploration */
    n = qnav_build_bitset(quick_items, 15, QNAV_PRESET_EXPLORATION, 0, &cfg, &ctx, bs);
    assert(!bit_is_set(bs, 12) && !bit_is_set(bs, 13));

    /* Tab 0 Tier 1 (Vanilla): pure vanilla */
    assert(qnav_is_pure_vanilla(QNAV_PRESET_QUICK_VANILLA, QNAV_QT_VANILLA) == 1);
    assert(qnav_is_pure_vanilla(QNAV_PRESET_QUICK_VANILLA, QNAV_QT_QUICK) == 0);
    n = qnav_build_bitset(quick_items, 15, QNAV_PRESET_QUICK_VANILLA, QNAV_QT_VANILLA, &cfg, &ctx, bs);
    assert(n == 0);

    /* 4) Auto & Transit: live blue specialty tag 0x392D5F64 beats Special Edition 0x3C845A55! */
    struct qnav_blip_info auto_live[] = {
        mk(20, QNAV_CAT_SHOPS_AUTO, QNAV_STYLE_PAY_N_SPRAY, 200.0f, QNAV_TAG_PAY_N_SPRAY, 0),
        mk(21, QNAV_CAT_SHOPS_AUTO, 0x38BDCA70u,            123.0f, QNAV_TAG_MOD_SHOP, 0x3C845A55u), /* Rideout (Special Edition, NOT specialty!) */
        mk(22, QNAV_CAT_SHOPS_AUTO, 0x7AC08618u,           5878.0f, QNAV_TAG_MOD_SHOP, QNAV_TAG_SPECIALTY_MOD), /* Capri Classic (blue badge!) */
        mk(23, QNAV_CAT_SHOPS_AUTO, 0xEC0FFCD0u,           1238.0f, QNAV_TAG_MOD_SHOP, 0), /* Stockyard */
        mk(24, QNAV_CAT_GAS_FOOD,   QNAV_STYLE_CAR_WASH,    250.0f, 0, 0),
        mk(25, QNAV_CAT_GAS_FOOD,   QNAV_STYLE_CAR_WASH,    350.0f, 0, 0),
    };
    /* Auto & Transit personal_cars toggle (tier 0 = ON, tier 1 = OFF; excludes grey NPC car!) */
    struct qnav_blip_info auto_cars[] = {
        mk(20, QNAV_CAT_SHOPS_AUTO,  QNAV_STYLE_PAY_N_SPRAY, 200.0f, QNAV_TAG_PAY_N_SPRAY, 0),
        mk(557, QNAV_CAT_PERSONAL_VEH, 0x682549AAu,         3300.0f, QNAV_TAG_PERSONAL_VEH, 0x1F3EF202u),
        mk(561, QNAV_CAT_PERSONAL_VEH, 0x682549AAu,           45.0f, QNAV_TAG_PERSONAL_VEH, 0x3081450Du),
        mk(670, QNAV_CAT_PERSONAL_VEH, 0x682549AAu,           11.9f, QNAV_TAG_TEMP_VEH, 0), /* grey NPC car */
    };
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 0, 0, 670u };
    n = qnav_build_bitset(auto_cars, 4, QNAV_PRESET_AUTO_TRANSIT, QNAV_AT_CARS_ON, &cfg, &ctx, bs);
    assert(n == 3 && bit_is_set(bs, 20) && bit_is_set(bs, 557) && bit_is_set(bs, 561) && !bit_is_set(bs, 670));
    n = qnav_build_bitset(auto_cars, 4, QNAV_PRESET_AUTO_TRANSIT, QNAV_AT_CARS_OFF, &cfg, &ctx, bs);
    assert(n == 1 && bit_is_set(bs, 20) && !bit_is_set(bs, 557) && !bit_is_set(bs, 561) && !bit_is_set(bs, 670));

    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_DONK, 0, 0, 0, QNAV_NO_BLIP_IDX }; /* Even if fallback says Donk, live 0x392D5F64 wins! */
    n = qnav_build_bitset(auto_live, 6, QNAV_PRESET_AUTO_TRANSIT, 0, &cfg, &ctx, bs);
    assert(n == 4);
    assert(bit_is_set(bs, 20) && bit_is_set(bs, 21) && bit_is_set(bs, 22) && bit_is_set(bs, 24));
    assert(!bit_is_set(bs, 23) && !bit_is_set(bs, 25));

    /* Fallback when NO live 0x392D5F64 tag exists uses veh_db.h (Muscle -> Capri Classic only!) */
    struct qnav_blip_info auto_fb[] = {
        mk(20, QNAV_CAT_SHOPS_AUTO, QNAV_STYLE_PAY_N_SPRAY, 200.0f, QNAV_TAG_PAY_N_SPRAY, 0),
        mk(21, QNAV_CAT_SHOPS_AUTO, 0x38BDCA70u,            123.0f, QNAV_TAG_MOD_SHOP, 0),
        mk(22, QNAV_CAT_SHOPS_AUTO, 0x7AC08618u,           5878.0f, QNAV_TAG_MOD_SHOP, 0),
        mk(23, QNAV_CAT_SHOPS_AUTO, 0xEC0FFCD0u,           1238.0f, QNAV_TAG_MOD_SHOP, 0),
    };
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 0, 0, QNAV_NO_BLIP_IDX };
    n = qnav_build_bitset(auto_fb, 4, QNAV_PRESET_AUTO_TRANSIT, 0, &cfg, &ctx, bs);
    assert(n == 3 && bit_is_set(bs, 20) && bit_is_set(bs, 21) && bit_is_set(bs, 22) && !bit_is_set(bs, 23));

    /* 5) Universal fences: Tyrone on cat=0xFC265F46, future fence tag 0x854B6D77, future drop-off 0x464D6249 */
    struct qnav_blip_info rob_items[] = {
        mk(300, QNAV_CAT_MISSIONS_EXPL, QNAV_STYLE_ROB_PURP_VEH_1, 900.0f, QNAV_TAG_ROB_PURP_1, 0),
        mk(301, QNAV_CAT_ILLEGAL_OPS,   0x2E52CD0Fu,               800.0f, 0, 0),
        mk(303, QNAV_CAT_SMASH_GRAB,    QNAV_STYLE_PAWN,           100.0f, QNAV_TAG_SMASH_GRAB, 0),
        mk(310, QNAV_CAT_GAS_FOOD,      QNAV_STYLE_STICKUP,         15.0f, 0, 0),
        mk(311, QNAV_CAT_STORY_HUB,     QNAV_STYLE_FENCE_TYRONE,   500.0f, QNAV_TAG_GOODS_FENCE, 0), /* moved to story hub! */
        mk(312, QNAV_CAT_FENCES,        0x99999999u,               250.0f, QNAV_TAG_FENCE_GOODS_3, 0), /* future unknown fence! */
        mk(313, QNAV_CAT_FENCES,        0x88888888u,               400.0f, QNAV_TAG_VEH_DROPOFF, 0),   /* future drop-off! */
    };
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 0, 0, QNAV_NO_BLIP_IDX };
    n = qnav_build_bitset(rob_items, 7, QNAV_PRESET_ROBBERIES, 0, &cfg, &ctx, bs);
    assert(n == 5); /* 3 ABC + 1 D fallback + closest goods fence (312, NOT 311) */
    assert(bit_is_set(bs, 312) && !bit_is_set(bs, 311) && !bit_is_set(bs, 313));

    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_MUSCLE, 0, 1, 0, QNAV_NO_BLIP_IDX };
    n = qnav_build_bitset(rob_items, 7, QNAV_PRESET_ROBBERIES, 0, &cfg, &ctx, bs);
    assert(n == 6 && bit_is_set(bs, 312) && bit_is_set(bs, 313));

    /* 6) Prompt formatting (Cross = tier cycle, Touchpad = ~INPUT_MAP~ for 360) */
    char pbuf[QNAV_PROMPT_CAP];
    ctx = (struct qnav_eval_ctx){ QNAV_VCLS_SEDAN, 1, 0, 0, QNAV_NO_BLIP_IDX };
    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_QUICK_VANILLA, 8, QNAV_QT_QUICK, 1, &cfg, &ctx);
    assert(strstr(pbuf, "Quick + Vanilla [EV] (8)") != NULL);
    assert(strstr(pbuf, QNAV_TOK_CROSS " Quick") != NULL);
    assert(strstr(pbuf, QNAV_TOK_TOUCHPAD " 360: ON") != NULL);

    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_QUICK_VANILLA, 0, QNAV_QT_VANILLA, 0, &cfg, &ctx);
    assert(strstr(pbuf, QNAV_TOK_CROSS " Vanilla") != NULL);
    assert(strstr(pbuf, "360:") == NULL);

    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_AUTO_TRANSIT, 4, QNAV_AT_CARS_ON, 1, &cfg, &ctx);
    assert(strstr(pbuf, "Auto & Transit (4)") != NULL);
    assert(strstr(pbuf, QNAV_TOK_CROSS " Cars: ON") != NULL);
    assert(strstr(pbuf, QNAV_TOK_TOUCHPAD " 360: ON") != NULL);
    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_AUTO_TRANSIT, 2, QNAV_AT_CARS_OFF, 1, &cfg, &ctx);
    assert(strstr(pbuf, QNAV_TOK_CROSS " Cars: OFF") != NULL);

    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_ROBBERIES, 6, 0, 1, &cfg, &ctx);
    assert(strstr(pbuf, "Robberies (6)") != NULL);
    assert(strstr(pbuf, QNAV_TOK_CROSS " Top 6") != NULL);
    assert(strstr(pbuf, QNAV_TOK_TOUCHPAD " 360: ON") != NULL);

    printf("filters_test: PASS\n");
    return 0;
}
