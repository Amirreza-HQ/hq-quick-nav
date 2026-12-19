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

    /* 1) Static radial wheel base */
    int opaque = 0;
    qnav_hud_draw_wheel_base(wheel, QNAV_HUD_WHEEL_W, QNAV_HUD_WHEEL_H);
    check_premul(wheel, QNAV_HUD_WHEEL_W, QNAV_HUD_WHEEL_H, &opaque);
    assert(opaque > 120000);
    assert((wheel[0] >> 24) == 0); /* corners outside circle transparent */

    /* 2) Static compass tick ring + 5 icons + glow halo atlas */
    qnav_hud_draw_atlas(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H);
    check_premul(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H, &opaque);
    assert(opaque > 18000);
    assert(count_bright_text(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H) > 10000);

    /* 3) Dynamic hub readout for all 5 categories + vanilla */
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
        assert(opaque > 3000);
        assert(count_bright_text(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H) >= 1200);
    }
    /* Vanilla mode */
    st.preset = 0; st.tier_idx = 1;
    qnav_hud_draw_hub(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H, &st);
    check_premul(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H, &opaque);
    assert(count_bright_text(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H) >= 800);

    /* 4) Circular shortest-path wrap math */
    assert(fabsf(qnav_wrap_delta5(0.0f, 4.0f) - (-1.0f)) < 1e-4f);
    assert(fabsf(qnav_wrap_delta5(4.0f, 0.0f) - ( 1.0f)) < 1e-4f);
    assert(fabsf(qnav_wrap_pos5(-0.5f) - 4.5f) < 1e-4f);

    /* 5) 9-quad rotated wheel layout math (bottom-left default) */
    struct qnav_hud_quad quads[QNAV_HUD_QUAD_COUNT];
    qnav_hud_layout_wheel(quads, 0x111ULL, 0x222ULL, 0x333ULL, 1.0f, 0.0f, 0.5f, 0, QNAV_UI_POS_BOTTOM_LEFT);
    for (uint32_t i = 0; i < QNAV_HUD_QUAD_COUNT; i++) {
        assert(quads[i].visible == 1u);
        assert(quads[i].tex_ui != 0ULL);
    }
    /* Wheel base center is bottom-left (x_ndc < -0.7, y_ndc < -0.4) */
    float bx = quads[0].mvp[0] * 0.5f + quads[0].mvp[1] * 0.5f + quads[0].mvp[3];
    float by = quads[0].mvp[4] * 0.5f + quads[0].mvp[5] * 0.5f + quads[0].mvp[7];
    assert(bx < -0.75f && by < -0.50f);
    /* Active icon 0 MUST sit straight above center at 12 o'clock (ix == bx, iy > by) */
    float i0x = quads[QNAV_Q_ICON_BASE + 0].mvp[0] * 0.5f + quads[QNAV_Q_ICON_BASE + 0].mvp[3];
    float i0y = quads[QNAV_Q_ICON_BASE + 0].mvp[5] * 0.5f + quads[QNAV_Q_ICON_BASE + 0].mvp[7];
    assert(fabsf(i0x - bx) < 1e-4f && i0y > by + 0.05f);
    /* Active icon 0 must be larger than inactive icon 2 */
    assert(quads[QNAV_Q_ICON_BASE + 0].mvp[0] > quads[QNAV_Q_ICON_BASE + 2].mvp[0]);
    /* Rotating tick ring by 1 tab must produce non-zero rotation terms */
    qnav_hud_layout_wheel(quads, 0x111ULL, 0x222ULL, 0x333ULL, 1.0f, 1.0f, 0.0f, 1, QNAV_UI_POS_BOTTOM_LEFT);
    assert(fabsf(quads[QNAV_Q_TICK_RING].mvp[1]) > 0.05f);

    /* 6) Native GXT2 DualSense prompt formatter + |UrgentPulse blip */
    char pbuf[QNAV_GXT_BUF_CAP];
    st.preset = 2; st.tier_idx = 0; st.edge_arrows = 1;
    qnav_format_native_prompt(pbuf, sizeof pbuf, &st, "Change Camera", 0u);
    assert(strstr(pbuf, "360 Off ~INPUT_MAP~") != NULL);
    assert(strstr(pbuf, "Top 10 ~INPUT_FRONTEND_ACCEPT~") != NULL);
    assert(strstr(pbuf, "Filter ~INPUT_SCRIPT_LT~~INPUT_SCRIPT_RT~") != NULL);
    assert(strstr(pbuf, "Change Camera") != NULL);
    assert(strstr(pbuf, "UrgentPulse") == NULL);

    qnav_format_native_prompt(pbuf, sizeof pbuf, &st, "Change Camera", QNAV_PULSE_R2 | QNAV_PULSE_TP);
    assert(strstr(pbuf, "~INPUT_SCRIPT_RT|UrgentPulse~") != NULL);
    assert(strstr(pbuf, "~INPUT_MAP|UrgentPulse~") != NULL);
    assert(strstr(pbuf, "~INPUT_SCRIPT_LT~") != NULL); /* unpressed button does not pulse */

    free(wheel);
    free(atlas);
    free(hub);
    printf("hud_draw_test: PASS\n");
    return 0;
}
