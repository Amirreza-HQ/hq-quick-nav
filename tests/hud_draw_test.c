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

    /* 1) Static 1024x1024 slender translucent smoked-glass 5-wedge wheel */
    int opaque = 0;
    qnav_hud_draw_wheel_base(wheel, QNAV_HUD_WHEEL_W, QNAV_HUD_WHEEL_H);
    check_premul(wheel, QNAV_HUD_WHEEL_W, QNAV_HUD_WHEEL_H, &opaque);
    assert(opaque > 250000);
    assert((wheel[0] >> 24) == 0);
    assert((wheel[512u * 1024u + 512u] >> 24) < 80u); /* airy center cutout */

    /* 2) Static 1024x1024 atlas: full 1024x512 top active wedge + 5x 192x192 icons + bloom */
    qnav_hud_draw_atlas(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H);
    check_premul(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H, &opaque);
    assert(opaque > 40000); /* active wedge glass interior is intentionally translucent (<96/255) */
    assert(count_bright_text(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H) > 25000);
    /* Verify top chevron tip around (512, 24) is populated */
    assert((atlas[24u * 1024u + 512u] >> 24) > 200u);

    /* 3) Dynamic 512x512 translucent frosted-glass hub disc */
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
        assert(count_bright_text(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H) >= 4000);
        assert((hub[0] >> 24) == 0);
        /* Verify QUICK Game Default (tier 1) and AUTO CARS OFF (tier 1) render cleanly */
        if (tab == 0 || tab == 1) {
            st.tier_idx = 1;
            qnav_hud_draw_hub(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H, &st);
            check_premul(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H, &opaque);
            assert(count_bright_text(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H) >= (tab == 0 ? 3000 : 3500));
        }
        /* Verify genuine smoked-glass translucency in empty hub interior (y=110, x=256) */
        uint32_t glass_a = (hub[110u * 512u + 256u] >> 24) & 0xFFu;
        assert(glass_a > 120u && glass_a < 215u);
    }

    /* 4) Circular wrap & spring physics */
    assert(fabsf(qnav_wrap_delta5(0.0f, 4.0f) - (-1.0f)) < 1e-4f);
    assert(fabsf(qnav_wrap_delta5(4.0f, 0.0f) - ( 1.0f)) < 1e-4f);
    assert(fabsf(qnav_wrap_pos5(-0.5f) - 4.5f) < 1e-4f);
    float sp = 0.0f, sv = 0.0f;
    for (int k = 0; k < 120; k++) hq_spring_step(&sp, &sv, 1.0f, 18.0f, 0.008f);
    assert(fabsf(sp - 1.0f) < 0.01f);

    /* 5) Sleeker 0.150f 9-quad layout math */
    struct qnav_hud_quad quads[QNAV_HUD_QUAD_COUNT];
    qnav_hud_layout_wheel(quads, 0x111ULL, 0x222ULL, 0x333ULL, 1.0f, 0.0f, 0.5f, 0, QNAV_UI_POS_BOTTOM_LEFT);
    for (uint32_t i = 0; i < QNAV_HUD_QUAD_COUNT; i++) {
        assert(quads[i].visible == 1u);
        assert(quads[i].tex_ui != 0ULL);
    }
    /* Wheel base width should be ~0.30 in NDC (0.150 screen width) */
    assert(quads[0].mvp[0] > 0.28f && quads[0].mvp[0] < 0.32f);
    /* Active wedge uses full top half of atlas (u=0..1, v=0..0.5) */
    assert(fabsf(quads[QNAV_Q_ACTIVE_WEDGE].uv[0] - 1.0f) < 1e-5f);
    assert(fabsf(quads[QNAV_Q_ACTIVE_WEDGE].uv[5] - 0.5f) < 1e-5f);

    /* 6) Always-complete native GXT2 "Markers" prompt formatter */
    char pbuf[QNAV_GXT_BUF_CAP];
    st.preset = 0; st.tier_idx = 1; /* even in Game Default mode, all 3 controls remain listed! */
    qnav_format_native_prompt(pbuf, sizeof pbuf, &st, "Markers", 0u);
    assert(strstr(pbuf, "360° ~INPUT_MAP~") != NULL);
    assert(strstr(pbuf, "Mode ~INPUT_FRONTEND_ACCEPT~") != NULL);
    assert(strstr(pbuf, "Filter ~INPUT_SCRIPT_LT~~INPUT_SCRIPT_RT~") != NULL);
    assert(strstr(pbuf, "Markers") != NULL);
    assert(strstr(pbuf, "UrgentPulse") == NULL);

    free(wheel);
    free(atlas);
    free(hub);
    printf("hud_draw_test: PASS\n");
    return 0;
}
