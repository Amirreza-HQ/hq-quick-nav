#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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
        if (a > 128u) opaque++;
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

    uint32_t *bar = calloc(QNAV_HUD_BAR_W * QNAV_HUD_BAR_H, 4u);
    uint32_t *pr  = calloc(QNAV_HUD_PROMPT_W * QNAV_HUD_PROMPT_H, 4u);
    assert(bar && pr);

    struct qnav_hud_state st;
    st.preset = 0;
    st.anim_tab_pos = 0.0f;
    st.tier_idx = 0;
    st.edge_arrows = 1;
    st.marker_count = 8;
    st.veh_is_ev = 1;
    st.auto_radius_m = 300;
    st.tier_counts[0] = 6;
    st.tier_counts[1] = 10;
    st.tier_counts[2] = 15;
    st.show_prompts = 1;
    st.dropoff_active = 1;

    int opaque_bar = 0, opaque_pr = 0;
    for (int tab = 0; tab < 5; tab++) {
        st.preset = tab;
        st.anim_tab_pos = (float)tab;
        st.tier_idx = 0;
        qnav_hud_draw_bar(bar, QNAV_HUD_BAR_W, QNAV_HUD_BAR_H, &st);
        check_premul(bar, QNAV_HUD_BAR_W, QNAV_HUD_BAR_H, &opaque_bar);
        assert(opaque_bar > 50000);
        assert(count_bright_text(bar, QNAV_HUD_BAR_W, QNAV_HUD_BAR_H) >= 400);
        /* Top-left corner outside rounded card must remain transparent */
        assert((bar[0] >> 24) == 0);

        qnav_hud_draw_prompts(pr, QNAV_HUD_PROMPT_W, QNAV_HUD_PROMPT_H, &st);
        check_premul(pr, QNAV_HUD_PROMPT_W, QNAV_HUD_PROMPT_H, &opaque_pr);
        assert(opaque_pr > 5000);
        assert(count_bright_text(pr, QNAV_HUD_PROMPT_W, QNAV_HUD_PROMPT_H) >= 200);
        /* Far right unused area of prompt bar stays transparent */
        assert((pr[QNAV_HUD_PROMPT_W * 32u + (QNAV_HUD_PROMPT_W - 10u)] >> 24) == 0);
    }

    /* Mid-slide animation frame */
    st.preset = 2;
    st.anim_tab_pos = 1.42f;
    qnav_hud_draw_bar(bar, QNAV_HUD_BAR_W, QNAV_HUD_BAR_H, &st);
    check_premul(bar, QNAV_HUD_BAR_W, QNAV_HUD_BAR_H, &opaque_bar);
    assert(opaque_bar > 50000);

    /* Pure vanilla prompt & bar */
    st.preset = 0;
    st.anim_tab_pos = 0.0f;
    st.tier_idx = 1;
    qnav_hud_draw_bar(bar, QNAV_HUD_BAR_W, QNAV_HUD_BAR_H, &st);
    check_premul(bar, QNAV_HUD_BAR_W, QNAV_HUD_BAR_H, &opaque_bar);
    assert(opaque_bar > 50000);

    qnav_hud_draw_prompts(pr, QNAV_HUD_PROMPT_W, QNAV_HUD_PROMPT_H, &st);
    check_premul(pr, QNAV_HUD_PROMPT_W, QNAV_HUD_PROMPT_H, &opaque_pr);
    assert(opaque_pr > 3000);

    /* Prompts disabled -> completely transparent */
    st.show_prompts = 0;
    qnav_hud_draw_prompts(pr, QNAV_HUD_PROMPT_W, QNAV_HUD_PROMPT_H, &st);
    check_premul(pr, QNAV_HUD_PROMPT_W, QNAV_HUD_PROMPT_H, &opaque_pr);
    assert(opaque_pr == 0);

    /* MVP transform check */
    struct qnav_hud_panel panels[2];
    qnav_hud_layout_panels(panels, 1.0f, QNAV_UI_POS_TOP_RIGHT);
    assert(panels[0].mvp[0] > 0.8f && panels[0].mvp[5] < -0.15f);
    assert(panels[0].mvp[3] > 0.0f); /* right half of screen */
    assert(panels[0].cxform_mul[0] == 1.0f);
    qnav_hud_layout_panels(panels, 1.0f, QNAV_UI_POS_TOP_LEFT);
    assert(panels[0].mvp[3] < -0.8f); /* left half of screen */
    assert(panels[1].mvp[3] < -0.8f && panels[1].mvp[7] < -0.7f); /* bottom-left */

    free(bar);
    free(pr);
    printf("hud_draw_test: PASS\n");
    return 0;
}
