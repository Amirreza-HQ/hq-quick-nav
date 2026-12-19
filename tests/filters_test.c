#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "filters.h"

static int bit_is_set(const uint8_t bs[QNAV_BITSET_BYTES], uint32_t idx) {
    return (bs[idx >> 3] >> (idx & 7u)) & 1u;
}

int main(void) {
    struct qnav_cfg cfg;
    qnav_cfg_defaults(&cfg);
    assert(cfg.range_near_m == 600);
    assert(cfg.range_max_m == 1500);
    assert(cfg.max_all_nearby == 12);

    /* Legacy key fallback still parses */
    qnav_cfg_parse(&cfg,
        "# comment\n"
        "range_close_m = 500\n"
        "range_mid_m = 200\n" /* clamped >= near */
        "max_atm_gas = 3\n"
        "toast = 0\n");
    assert(cfg.range_near_m == 500);
    assert(cfg.range_max_m == 500);
    assert(cfg.max_atm_gas == 3);
    assert(cfg.toast == 0);

    /* New keys parse */
    qnav_cfg_parse(&cfg, "range_near_m=650\nrange_max_m=1800\n");
    assert(cfg.range_near_m == 650);
    assert(cfg.range_max_m == 1800);

    char fmt[512];
    qnav_cfg_format(fmt, sizeof fmt, &cfg);
    assert(strstr(fmt, "range_near_m=650") != NULL);
    assert(strstr(fmt, "range_max_m=1800") != NULL);

    /* Restore defaults for preset tests */
    qnav_cfg_defaults(&cfg);

    /* Preset matcher tests */
    assert(qnav_blip_matches(QNAV_PRESET_ATM_GAS, QNAV_CAT_MISC_ATM, QNAV_STYLE_ATM) == 1);
    assert(qnav_blip_matches(QNAV_PRESET_ATM_GAS, QNAV_CAT_GAS_FOOD, QNAV_STYLE_GAS) == 1);
    assert(qnav_blip_matches(QNAV_PRESET_ATM_GAS, QNAV_CAT_GAS_FOOD, 0x48B01986u) == 0);
    assert(qnav_blip_matches(QNAV_PRESET_FOOD_STORES, QNAV_CAT_GAS_FOOD, 0x48B01986u) == 1);
    assert(qnav_blip_matches(QNAV_PRESET_FOOD_STORES, QNAV_CAT_GAS_FOOD, QNAV_STYLE_GAS) == 0);
    assert(qnav_blip_matches(QNAV_PRESET_ROBBERIES, QNAV_CAT_ROBBERIES, 0x6A1DF6ABu) == 1);
    assert(qnav_blip_matches(QNAV_PRESET_ROBBERIES, QNAV_CAT_HEISTS, 0x2E52CD0Fu) == 1);
    assert(qnav_blip_matches(QNAV_PRESET_ROBBERIES, 0xFC265F46u, 0x11111111u) == 0);
    assert(qnav_blip_matches(QNAV_PRESET_VANILLA, QNAV_CAT_ROBBERIES, 0x6A1DF6ABu) == 0);

    struct qnav_blip_info items[] = {
        { 10, QNAV_CAT_MISC_ATM,  QNAV_STYLE_ATM, 194.0f * 194.0f, 1 },
        { 20, QNAV_CAT_GAS_FOOD,  QNAV_STYLE_GAS,  38.0f *  38.0f, 1 },
        { 30, QNAV_CAT_GAS_FOOD,  QNAV_STYLE_GAS, 232.0f * 232.0f, 1 },
        { 40, QNAV_CAT_GAS_FOOD,  QNAV_STYLE_GAS, 900.0f * 900.0f, 1 },
        { 50, QNAV_CAT_ROBBERIES, 0x6A1DF6ABu,     75.0f *  75.0f, 1 }, /* Pawn 1 */
        { 51, QNAV_CAT_ROBBERIES, 0x6A1DF6ABu,    340.0f * 340.0f, 1 }, /* Pawn 2 (same style, farther) */
        { 52, QNAV_CAT_ROBBERIES, 0xB3BC59B5u,    450.0f * 450.0f, 1 }, /* Jewelry */
        { 60, QNAV_CAT_HEISTS,    0x2E52CD0Fu,    534.0f * 534.0f, 1 }, /* Heist near */
        { 61, QNAV_CAT_HEISTS,    0x41E65AA9u,   2800.0f * 2800.0f, 1 }, /* Heist > 1500m max */
        { 70, 0xFC265F46u,        0xE8780CB6u,    100.0f * 100.0f, 1 }, /* Main mission */
    };
    uint8_t bs[QNAV_BITSET_BYTES];

    /* Tier 0 (Closest): 1 closest per unique style_hash within range_max_m (1500m) */
    int n = qnav_build_bitset(items, 10, QNAV_PRESET_ATM_GAS, QNAV_RANGE_CLOSEST, &cfg, bs);
    assert(n == 2);
    assert(bit_is_set(bs, 20) && bit_is_set(bs, 10));
    assert(!bit_is_set(bs, 30) && !bit_is_set(bs, 40));

    n = qnav_build_bitset(items, 10, QNAV_PRESET_ROBBERIES, QNAV_RANGE_CLOSEST, &cfg, bs);
    assert(n == 3);
    assert(bit_is_set(bs, 50) && bit_is_set(bs, 52) && bit_is_set(bs, 60));
    assert(!bit_is_set(bs, 51) && !bit_is_set(bs, 61) && !bit_is_set(bs, 70));

    /* Tier 1 (Near 600m): includes both Pawns (75m, 340m), Jewelry (450m), Heist (534m) */
    n = qnav_build_bitset(items, 10, QNAV_PRESET_ROBBERIES, QNAV_RANGE_NEAR, &cfg, bs);
    assert(n == 4);
    assert(bit_is_set(bs, 50) && bit_is_set(bs, 51) && bit_is_set(bs, 52) && bit_is_set(bs, 60));
    assert(!bit_is_set(bs, 61));

    /* Tier 2 (Max 1500m): still excludes 2800m Heist 61 */
    n = qnav_build_bitset(items, 10, QNAV_PRESET_ATM_GAS, QNAV_RANGE_MAX, &cfg, bs);
    assert(n == 4);
    assert(bit_is_set(bs, 10) && bit_is_set(bs, 20) && bit_is_set(bs, 30) && bit_is_set(bs, 40));

    /* Vanilla returns 0 and clears bitset */
    n = qnav_build_bitset(items, 10, QNAV_PRESET_VANILLA, QNAV_RANGE_MAX, &cfg, bs);
    assert(n == 0);
    assert(!bit_is_set(bs, 50) && !bit_is_set(bs, 60));

    /* Prompt formatting */
    char pbuf[QNAV_PROMPT_CAP];
    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_ROBBERIES, 3, QNAV_RANGE_CLOSEST, 1, &cfg);
    assert(strstr(pbuf, "Closest") != NULL);
    assert(strstr(pbuf, "360: ON") != NULL);
    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_ROBBERIES, 4, QNAV_RANGE_NEAR, 0, &cfg);
    assert(strstr(pbuf, "600m") != NULL);
    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_ROBBERIES, 4, QNAV_RANGE_MAX, 1, &cfg);
    assert(strstr(pbuf, "1500m") != NULL);

    printf("filters_test: PASS\n");
    return 0;
}
