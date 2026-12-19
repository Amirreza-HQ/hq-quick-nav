#pragma once

#include <stddef.h>
#include <stdint.h>
#include "qnav_ctrl.h"

struct qnav_hud_state {
    int   preset;         /* 0..4 active tab */
    float anim_tab_pos;   /* 0.0..4.0 smooth sliding highlight position */
    int   tier_idx;       /* active tier index for current tab */
    int   edge_arrows;    /* 0 or 1 */
    int   marker_count;   /* active matched marker count */
    int   veh_is_ev;      /* 1 when driving / last drove EV */
    int   auto_radius_m;  /* e.g. 300 */
    int   tier_counts[3]; /* e.g. {6, 10, 15} */
    int   show_prompts;   /* 0 or 1 */
    int   dropoff_active; /* 1 when Moses drop-off window active */
};

/* Initializes embedded Roboto-Medium font (idempotent). Returns 1 on success. */
int qnav_hud_init_font(void);

/* Renders the 1024x128 Top Filter Bar into premultiplied RGBA8 (R in low byte). */
void qnav_hud_draw_bar(uint32_t *buf, uint32_t w, uint32_t h, const struct qnav_hud_state *st);

/* Renders the 1024x64 Bottom-Left DualSense Prompt Strip into premultiplied RGBA8. */
void qnav_hud_draw_prompts(uint32_t *buf, uint32_t w, uint32_t h, const struct qnav_hud_state *st);

/* Computes Scaleform HAL screen-space MVP 2x4 matrix:
 *   x0, y0, w, h in normalized [0..1] screen coords (top-left origin).
 * Matches GTA VI constant ymm0=(2, 0, 0, -1, 0, -2, 0, 1). */
static inline void qnav_hud_compute_mvp(float mvp[8], float x0, float y0, float w, float h) {
    mvp[0] =  2.0f * w;
    mvp[1] =  0.0f;
    mvp[2] =  0.0f;
    mvp[3] =  2.0f * x0 - 1.0f;
    mvp[4] =  0.0f;
    mvp[5] = -2.0f * h;
    mvp[6] =  0.0f;
    mvp[7] =  1.0f - 2.0f * y0;
}

/* Sets identity 2x4 UV transform matrix. */
static inline void qnav_hud_set_identity_uv(float uv[8]) {
    uv[0] = 1.0f; uv[1] = 0.0f; uv[2] = 0.0f; uv[3] = 0.0f;
    uv[4] = 0.0f; uv[5] = 1.0f; uv[6] = 0.0f; uv[7] = 0.0f;
}

/* Computes top-bar and bottom-left prompt screen MVPs with smooth slide animation.
 * open_t: 0.0 (hidden/slid off) .. 1.0 (fully settled on screen).
 * ui_pos: QNAV_UI_POS_TOP_RIGHT or QNAV_UI_POS_TOP_LEFT. */
static inline void qnav_hud_layout_panels(struct qnav_hud_panel panels[QNAV_HUD_PANEL_COUNT],
                                          float open_t, int ui_pos) {
    float inv = 1.0f - open_t;
    /* Top bar: 1024x128 (8:1). On 16:9 screen: w=0.44 => h=0.44*16/(9*8)=0.09778 for 1:1 px. */
    const float bar_w = 0.44f;
    const float bar_h = 0.0977778f;
    float bar_x0 = (ui_pos == QNAV_UI_POS_TOP_LEFT) ? 0.032f : (0.968f - bar_w);
    float bar_y0 = 0.036f - 0.032f * inv;

    /* Bottom-left prompt strip: 1024x64 (16:1). On 16:9 screen: w=0.44 => h=0.04889 for 1:1 px. */
    const float pr_w = 0.44f;
    const float pr_h = 0.0488889f;
    float pr_x0 = 0.032f;
    float pr_y0 = 0.912f + 0.026f * inv;

    qnav_hud_compute_mvp(panels[0].mvp, bar_x0, bar_y0, bar_w, bar_h);
    qnav_hud_set_identity_uv(panels[0].uv);
    panels[0].cxform_mul[0] = open_t;
    panels[0].cxform_mul[1] = open_t;
    panels[0].cxform_mul[2] = open_t;
    panels[0].cxform_mul[3] = open_t;
    panels[0].cxform_add[0] = 0.0f;
    panels[0].cxform_add[1] = 0.0f;
    panels[0].cxform_add[2] = 0.0f;
    panels[0].cxform_add[3] = 0.0f;

    qnav_hud_compute_mvp(panels[1].mvp, pr_x0, pr_y0, pr_w, pr_h);
    qnav_hud_set_identity_uv(panels[1].uv);
    panels[1].cxform_mul[0] = open_t;
    panels[1].cxform_mul[1] = open_t;
    panels[1].cxform_mul[2] = open_t;
    panels[1].cxform_mul[3] = open_t;
    panels[1].cxform_add[0] = 0.0f;
    panels[1].cxform_add[1] = 0.0f;
    panels[1].cxform_add[2] = 0.0f;
    panels[1].cxform_add[3] = 0.0f;
}
