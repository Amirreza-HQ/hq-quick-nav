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
    assert(cfg.range_close_m == 400);
    assert(cfg.range_mid_m == 1200);
    assert(cfg.max_all_nearby == 12);

    qnav_cfg_parse(&cfg,
        "# comment\n"
        "range_close_m = 500\n"
        "range_mid_m = 200\n" /* clamped >= close */
        "max_atm_gas = 3\n"
        "toast = 0\n");
    assert(cfg.range_close_m == 500);
    assert(cfg.range_mid_m == 500);
    assert(cfg.max_atm_gas == 3);
    assert(cfg.toast == 0);

    char fmt[512];
    qnav_cfg_format(fmt, sizeof fmt, &cfg);
    assert(strstr(fmt, "range_close_m=500") != NULL);
    assert(strstr(fmt, "max_atm_gas=3") != NULL);

    /* Restore defaults for preset tests */
    qnav_cfg_defaults(&cfg);

    /* Preset matcher tests */
    assert(qnav_blip_matches(QNAV_PRESET_ATM_GAS, QNAV_CAT_MISC_ATM, QNAV_STYLE_ATM) == 1);
    assert(qnav_blip_matches(QNAV_PRESET_ATM_GAS, QNAV_CAT_GAS_FOOD, QNAV_STYLE_GAS) == 1);
    assert(qnav_blip_matches(QNAV_PRESET_ATM_GAS, QNAV_CAT_GAS_FOOD, 0x48B01986u) == 0); /* convenience store */
    assert(qnav_blip_matches(QNAV_PRESET_FOOD_STORES, QNAV_CAT_GAS_FOOD, 0x48B01986u) == 1);
    assert(qnav_blip_matches(QNAV_PRESET_FOOD_STORES, QNAV_CAT_GAS_FOOD, QNAV_STYLE_GAS) == 0);
    assert(qnav_blip_matches(QNAV_PRESET_ROBBERIES, QNAV_CAT_ROBBERIES, 0x6A1DF6ABu) == 1);
    assert(qnav_blip_matches(QNAV_PRESET_ROBBERIES, QNAV_CAT_HEISTS, 0x2E52CD0Fu) == 1);
    assert(qnav_blip_matches(QNAV_PRESET_ROBBERIES, 0xFC265F46u, 0x11111111u) == 0); /* main mission excluded */
    assert(qnav_blip_matches(QNAV_PRESET_VANILLA, QNAV_CAT_ROBBERIES, 0x6A1DF6ABu) == 0);

    /* Distance sorting + cap + range filtering */
    struct qnav_blip_info items[] = {
        { 10, QNAV_CAT_MISC_ATM,  QNAV_STYLE_ATM, 194.0f * 194.0f, 1 },
        { 20, QNAV_CAT_GAS_FOOD,  QNAV_STYLE_GAS,  38.0f *  38.0f, 1 },
        { 30, QNAV_CAT_GAS_FOOD,  QNAV_STYLE_GAS, 232.0f * 232.0f, 1 },
        { 40, QNAV_CAT_GAS_FOOD,  QNAV_STYLE_GAS, 900.0f * 900.0f, 1 },
        { 50, QNAV_CAT_ROBBERIES, 0x6A1DF6ABu,     75.0f *  75.0f, 1 },
        { 60, QNAV_CAT_HEISTS,    0x2E52CD0Fu,    534.0f * 534.0f, 1 },
        { 70, 0xFC265F46u,        0xE8780CB6u,    100.0f * 100.0f, 1 }, /* main mission */
    };
    uint8_t bs[QNAV_BITSET_BYTES];

    /* ATM & Gas, Close (400m), cap 2 -> should pick 20 (38m) and 10 (194m) only */
    int n = qnav_build_bitset(items, 7, QNAV_PRESET_ATM_GAS, 400.0f, 2, bs);
    assert(n == 2);
    assert(bit_is_set(bs, 20) && bit_is_set(bs, 10));
    assert(!bit_is_set(bs, 30) && !bit_is_set(bs, 40) && !bit_is_set(bs, 70));

    /* Robberies & Heists, Map-Wide (-1), cap 10 -> 50 and 60, never mission 70 */
    n = qnav_build_bitset(items, 7, QNAV_PRESET_ROBBERIES, -1.0f, 10, bs);
    assert(n == 2);
    assert(bit_is_set(bs, 50) && bit_is_set(bs, 60));
    assert(!bit_is_set(bs, 70));

    /* Vanilla returns 0 and clears bitset */
    n = qnav_build_bitset(items, 7, QNAV_PRESET_VANILLA, -1.0f, 10, bs);
    assert(n == 0);
    assert(!bit_is_set(bs, 50) && !bit_is_set(bs, 60));

    /* Prompt formatting */
    char pbuf[QNAV_PROMPT_CAP];
    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_VANILLA, 0, QNAV_RANGE_CLOSE, 0, &cfg);
    assert(strstr(pbuf, "Vanilla") != NULL);
    qnav_format_prompt(pbuf, sizeof pbuf, QNAV_PRESET_ROBBERIES, 12, QNAV_RANGE_ALL, 1, &cfg);
    assert(strstr(pbuf, "Robberies & Heists (12)") != NULL);
    assert(strstr(pbuf, "All") != NULL);
    assert(strstr(pbuf, "360: ON") != NULL);

    printf("filters_test: PASS\n");
    return 0;
}
