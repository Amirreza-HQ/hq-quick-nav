#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui/hud_draw.h"

static void check_premul(const uint32_t *buf, uint32_t w, uint32_t h, int *opaque_out) {
    int opaque = 0;
    for (uint32_t i = 0; i < w * h; i++) {
        uint32_t p = buf[i];
        uint32_t r =  p        & 0xFFu;
        uint32_t g = (p >>  8) & 0xFFu;
        uint32_t b = (p >> 16) & 0xFFu;
        uint32_t a = (p >> 24) & 0xFFu;
        assert(r <= a && g <= a && b <= a);
        if (a > 96u) opaque++;
    }
    if (opaque_out) *opaque_out = opaque;
}

static int count_bright_text(const uint32_t *buf, uint32_t w, uint32_t h) {
    int bright = 0;
    for (uint32_t i = 0; i < w * h; i++) {
        uint32_t p = buf[i];
        uint32_t r =  p        & 0xFFu;
        uint32_t g = (p >>  8) & 0xFFu;
        uint32_t b = (p >> 16) & 0xFFu;
        if (r > 180u && g > 180u && b > 180u) bright++;
    }
    return bright;
}

int main(void) {
    assert(qnav_hud_init_font() == 1);

    uint32_t *wheel = calloc(QNAV_HUD_WHEEL_W * QNAV_HUD_WHEEL_H, 4u);
    uint32_t *atlas = calloc(QNAV_HUD_ATLAS_W * QNAV_HUD_ATLAS_H, 4u);
    uint32_t *hub   = calloc(QNAV_HUD_HUB_W * QNAV_HUD_HUB_H, 4u);
    assert(wheel && atlas && hub);

    /* 1) Static 5-wedge obsidian glass wheel base */
    int opaque = 0;
    qnav_hud_draw_wheel_base(wheel, QNAV_HUD_WHEEL_W, QNAV_HUD_WHEEL_H);
    check_premul(wheel, QNAV_HUD_WHEEL_W, QNAV_HUD_WHEEL_H, &opaque);
    assert(opaque > 75000);
    assert((wheel[0] >> 24) == 0); /* corners outside wheel transparent */
    assert((wheel[256u * 512u + 256u] >> 24) < 120u); /* center cutout mostly transparent */

    /* 2) Static active wedge + top chevron + 5 icons + bloom halo atlas */
    qnav_hud_draw_atlas(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H);
    check_premul(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H, &opaque);
    assert(opaque > 20000);
    assert(count_bright_text(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H) > 12000);

    /* 3) Dynamic 512x512 hub disc for all 5 categories + vanilla */
    struct qnav_hud_state st;
    memset(&st, 0, sizeof st);
    st.edge_arrows = 1;
    st.marker_count = 8;
    st.veh_is_ev = 1;
    st.auto_radius_m = 300;
    st.tier_counts[0] = 6;
    st.tier_counts[1] = 10;
    st.tier_counts[2] = 15;
    st.show_prompts = 1;
    st.dropoff_active = 1;

    for (int tab = 0; tab < 5; tab++) {
        st.preset = tab;
        st.tier_idx = 0;
        qnav_hud_draw_hub(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H, &st);
        check_premul(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H, &opaque);
        assert(opaque > 150000);
        assert(count_bright_text(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H) >= 5000);
        assert((hub[0] >> 24) == 0); /* corners outside circular hub transparent */
    }
    /* Vanilla mode */
    st.preset = 0; st.tier_idx = 1;
    qnav_hud_draw_hub(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H, &st);
    check_premul(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H, &opaque);
    assert(count_bright_text(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H) >= 4000);

    /* 4) Circular shortest-path wrap math & spring step */
    assert(fabsf(qnav_wrap_delta5(0.0f, 4.0f) - (-1.0f)) < 1e-4f);
    assert(fabsf(qnav_wrap_delta5(4.0f, 0.0f) - ( 1.0f)) < 1e-4f);
    assert(fabsf(qnav_wrap_pos5(-0.5f) - 4.5f) < 1e-4f);
    float sp = 0.0f, sv = 0.0f;
    for (int k = 0; k < 120; k++) hq_spring_step(&sp, &sv, 1.0f, 22.0f, 0.008f);
    assert(fabsf(sp - 1.0f) < 0.01f);

    /* 5) 9-quad rotated wheel layout math (bottom-left default, ~19.2% screen width) */
    struct qnav_hud_quad quads[QNAV_HUD_QUAD_COUNT];
    qnav_hud_layout_wheel(quads, 0x111ULL, 0x222ULL, 0x333ULL, 1.0f, 0.0f, 0.5f, 0, QNAV_UI_POS_BOTTOM_LEFT);
    for (uint32_t i = 0; i < QNAV_HUD_QUAD_COUNT; i++) {
        assert(quads[i].visible == 1u);
        assert(quads[i].tex_ui != 0ULL);
    }
    /* Wheel base center is bottom-left */
    float bx = quads[0].mvp[0] * 0.5f + quads[0].mvp[1] * 0.5f + quads[0].mvp[3];
    float by = quads[0].mvp[4] * 0.5f + quads[0].mvp[5] * 0.5f + quads[0].mvp[7];
    assert(bx < -0.60f && bx > -0.82f && by < -0.45f && by > -0.70f);
    /* Active icon 0 sits straight above center at 12 o'clock (ix == bx, iy > by) */
    float i0x = quads[QNAV_Q_ICON_BASE + 0].mvp[0] * 0.5f + quads[QNAV_Q_ICON_BASE + 0].mvp[3];
    float i0y = quads[QNAV_Q_ICON_BASE + 0].mvp[5] * 0.5f + quads[QNAV_Q_ICON_BASE + 0].mvp[7];
    assert(fabsf(i0x - bx) < 1e-4f && i0y > by + 0.10f);
    /* Active icon 0 larger than inactive icon 2 */
    assert(quads[QNAV_Q_ICON_BASE + 0].mvp[0] > quads[QNAV_Q_ICON_BASE + 2].mvp[0]);
    /* Rotating wheel base by 1 tab must produce non-zero rotation terms */
    qnav_hud_layout_wheel(quads, 0x111ULL, 0x222ULL, 0x333ULL, 1.0f, 1.0f, 0.0f, 1, QNAV_UI_POS_BOTTOM_LEFT);
    assert(fabsf(quads[QNAV_Q_WHEEL_BASE].mvp[1]) > 0.05f);

    /* 6) Verified native GXT2 "Markers" prompt formatter (ZERO UrgentPulse!) */
    char pbuf[QNAV_GXT_BUF_CAP];
    st.preset = 2; st.tier_idx = 0; st.edge_arrows = 1;
    qnav_format_native_prompt(pbuf, sizeof pbuf, &st, "Markers", 0u);
    assert(strstr(pbuf, "360° ~INPUT_MAP~") != NULL);
    assert(strstr(pbuf, "Top 6 ~INPUT_FRONTEND_ACCEPT~") != NULL);
    assert(strstr(pbuf, "Filter ~INPUT_SCRIPT_LT~~INPUT_SCRIPT_RT~") != NULL);
    assert(strstr(pbuf, "Markers") != NULL);
    assert(strstr(pbuf, "UrgentPulse") == NULL);

    qnav_format_native_prompt(pbuf, sizeof pbuf, &st, "Markers", QNAV_PULSE_R2 | QNAV_PULSE_TP);
    assert(strstr(pbuf, "~b~Filter~s~") != NULL);
    assert(strstr(pbuf, "~b~360°~s~") != NULL);
    assert(strstr(pbuf, "Top 6 ~INPUT_FRONTEND_ACCEPT~") != NULL); /* unpressed does not highlight */
    assert(strstr(pbuf, "UrgentPulse") == NULL);

    /* Auto tab (no tier) omits Top N */
    st.preset = 1; st.tier_idx = 0;
    qnav_format_native_prompt(pbuf, sizeof pbuf, &st, "Markers", 0u);
    assert(strstr(pbuf, "INPUT_FRONTEND_ACCEPT") == NULL);
    assert(strstr(pbuf, "Markers") != NULL);

    /* Vanilla mode omits 360° */
    st.preset = 0; st.tier_idx = 1;
    qnav_format_native_prompt(pbuf, sizeof pbuf, &st, "Markers", 0u);
    assert(strstr(pbuf, "360°") == NULL);
    assert(strstr(pbuf, "Mode ~INPUT_FRONTEND_ACCEPT~") != NULL);
    assert(strstr(pbuf, "Markers") != NULL);

    free(wheel);
    free(atlas);
    free(hub);
    printf("hud_draw_test: PASS\n");
    return 0;
}
