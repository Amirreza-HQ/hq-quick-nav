#pragma once

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "qnav_ctrl.h"
#include "hq_ui.h"

#ifndef QNAV_PI
#define QNAV_PI HQ_PI
#endif

/* Quad slots inside struct qnav_hud_blk.quads[] (draw order: 0 -> 8) */
#define QNAV_Q_WHEEL_BASE   0u /* rotating 5-wedge obsidian glass wheel (tex[0]) */
#define QNAV_Q_ACTIVE_WEDGE 1u /* stationary 12 o'clock accent wedge + chevron (tex[1]) */
#define QNAV_Q_ICON_BASE    2u /* 2..6 = 5 orbiting category icons (tex[1]) */
#define QNAV_Q_HUB_GLOW     7u /* accent pulse bloom behind center hub (tex[1]) */
#define QNAV_Q_HUB_TEXT     8u /* stationary 512x512 circular center hub disc (tex[2]) */

/* Native prompt button-press highlight bits (uses verified ~b~...~s~) */
#define QNAV_PULSE_L2       (1u << 0)
#define QNAV_PULSE_R2       (1u << 1)
#define QNAV_PULSE_CROSS    (1u << 2)
#define QNAV_PULSE_TP       (1u << 3)

struct qnav_hud_state {
    int   preset;         /* 0..4 active tab */
    float anim_angle;     /* continuous wheel tab position (0.0..5.0 wrapped) */
    int   tier_idx;       /* active tier index for current tab */
    int   edge_arrows;    /* 0 or 1 */
    int   marker_count;   /* active matched marker count */
    int   veh_is_ev;      /* 1 when driving / last drove EV */
    int   auto_radius_m;  /* e.g. 300 */
    int   tier_counts[3]; /* e.g. {6, 10, 15} */
    int   show_prompts;   /* 0 or 1 */
    int   dropoff_active; /* 1 when Moses drop-off window active */
};

int  qnav_hud_init_font(void);
void qnav_hud_draw_wheel_base(uint32_t *buf, uint32_t w, uint32_t h);
void qnav_hud_draw_atlas(uint32_t *buf, uint32_t w, uint32_t h);
void qnav_hud_draw_hub(uint32_t *buf, uint32_t w, uint32_t h, const struct qnav_hud_state *st);
void qnav_hud_tab_accent(int preset, uint8_t *r, uint8_t *g, uint8_t *b);
const char *qnav_hud_tab_title(int preset);

static inline float qnav_wrap_delta5(float cur, float target) {
    return hq_wrap_delta(cur, target, 5.0f);
}

static inline float qnav_wrap_pos5(float x) {
    return hq_wrap_pos(x, 5.0f);
}

static inline void qnav_hud_compute_mvp_rot(float mvp[8], float cx, float cy,
                                            float w, float h, float angle_rad, float aspect) {
    hq_quad_mvp_rot(mvp, cx, cy, w, h, angle_rad, aspect);
}

static inline void qnav_hud_set_identity_uv(float uv[8]) {
    hq_uv_identity(uv);
}

static inline void qnav_hud_set_sub_uv(float uv[8], float u0, float v0, float uw, float vh) {
    hq_uv_sub(uv, u0, v0, uw, vh);
}

/* Computes screen-space transforms and premultiplied cxform tints for all 9 wheel quads.
 * Sized to true GTA weapon/radio-wheel presence (~19.2% screen width) with bottom-left
 * headroom reserved for future upward sub-filter expansion. */
static inline void qnav_hud_layout_wheel(struct qnav_hud_quad quads[QNAV_HUD_QUAD_COUNT],
                                         uint64_t tex_wheel, uint64_t tex_atlas, uint64_t tex_hub,
                                         float open_t, float anim_angle, float snap_pulse,
                                         int preset, int ui_pos) {
    const float aspect = 16.0f / 9.0f;
    float clamped_t = hq_clampf(open_t, 0.0f, 1.0f);
    float inv = 1.0f - clamped_t;

    /* Crisp subtle GTA scale-in pop (allows slight spring overshoot up to 1.04) */
    float scale_in = 0.88f + 0.12f * hq_clampf(open_t, 0.0f, 1.06f);
    float base_w = 0.192f * scale_in; /* ~369 px @ 1080p, ~737 px @ 4K */
    float base_h = base_w * aspect;   /* ~0.341 screen height (exact circle on 16:9) */

    float cx = 0.138f;
    float cy = 0.775f;
    switch (ui_pos) {
        case QNAV_UI_POS_TOP_LEFT:     cx = 0.138f; cy = 0.225f; break;
        case QNAV_UI_POS_TOP_RIGHT:    cx = 0.862f; cy = 0.225f; break;
        case QNAV_UI_POS_BOTTOM_RIGHT: cx = 0.862f; cy = 0.775f; break;
        default:                       cx = 0.138f; cy = 0.775f; break;
    }
    if (ui_pos == QNAV_UI_POS_TOP_LEFT || ui_pos == QNAV_UI_POS_TOP_RIGHT)
        cy -= 0.022f * inv;
    else
        cy += 0.022f * inv;

    uint8_t ar = 255u, ag = 255u, ab = 255u;
    qnav_hud_tab_accent(preset, &ar, &ag, &ab);
    float rf = (float)ar / 255.0f;
    float gf = (float)ag / 255.0f;
    float bf = (float)ab / 255.0f;

    uint32_t vis = (clamped_t > 0.005f) ? 1u : 0u;
    float step = (2.0f * QNAV_PI) / 5.0f;

    memset(quads, 0, sizeof(struct qnav_hud_quad) * QNAV_HUD_QUAD_COUNT);

    /* Quad 0: Rotating 5-wedge obsidian glass wheel (tex[0]) */
    float wheel_ang = -anim_angle * step;
    hq_quad_mvp_rot(quads[QNAV_Q_WHEEL_BASE].mvp, cx, cy, base_w, base_h, wheel_ang, aspect);
    hq_uv_identity(quads[QNAV_Q_WHEEL_BASE].uv);
    hq_cxform_tint(quads[QNAV_Q_WHEEL_BASE].cxform_mul, quads[QNAV_Q_WHEEL_BASE].cxform_add,
                   1.0f, 1.0f, 1.0f, clamped_t);
    quads[QNAV_Q_WHEEL_BASE].tex_ui = tex_wheel;
    quads[QNAV_Q_WHEEL_BASE].visible = vis;

    /* Quad 1: Stationary 12 o'clock active neon wedge highlight + top pointer chevron (tex[1] 0,0) */
    float wedge_alpha = clamped_t * (0.86f + 0.14f * snap_pulse);
    hq_quad_mvp_rot(quads[QNAV_Q_ACTIVE_WEDGE].mvp, cx, cy, base_w, base_h, 0.0f, aspect);
    hq_uv_sub(quads[QNAV_Q_ACTIVE_WEDGE].uv, 0.0f, 0.0f, 0.5f, 0.5f);
    hq_cxform_tint(quads[QNAV_Q_ACTIVE_WEDGE].cxform_mul, quads[QNAV_Q_ACTIVE_WEDGE].cxform_add,
                   rf, gf, bf, wedge_alpha);
    quads[QNAV_Q_ACTIVE_WEDGE].tex_ui = tex_atlas;
    quads[QNAV_Q_ACTIVE_WEDGE].visible = vis;

    /* Quads 2..6: 5 orbiting category icons (ALWAYS upright, centered inside each wedge!) */
    static const float icon_uv[5][2] = {
        { 0.50f, 0.00f }, /* 0: Quick       (256,   0) */
        { 0.75f, 0.00f }, /* 1: Auto        (384,   0) */
        { 0.00f, 0.50f }, /* 2: Utilities   (  0, 256) */
        { 0.25f, 0.50f }, /* 3: Exploration (128, 256) */
        { 0.50f, 0.50f }, /* 4: Robberies   (256, 256) */
    };
    const float r_frac = 192.0f / 512.0f; /* exact mid-radius of wedges (148..236) */
    const float orbit_rx = base_w * r_frac;
    const float orbit_ry = base_h * r_frac;

    for (int i = 0; i < 5; i++) {
        float diff = (float)i - anim_angle;
        float theta = -QNAV_PI * 0.5f + diff * step; /* -90 deg = 12 o'clock top */
        float ix = cx + orbit_rx * cosf(theta);
        float iy = cy + orbit_ry * sinf(theta);

        /* Proximity to 12 o'clock: 1.0 at top, 0.0 elsewhere */
        float c_top = 0.5f * (1.0f - sinf(theta));
        float prox = c_top * c_top * c_top * c_top;
        float iscale = 0.88f + 0.30f * prox + ((i == preset) ? 0.08f * snap_pulse : 0.0f);
        float iw = base_w * 0.132f * iscale;
        float ih = iw * aspect;

        float ialpha = clamped_t * (0.58f + 0.42f * prox);
        /* Inactive icons clean crisp silver-white; active slot pops pure white */
        float tint_r = 0.86f + 0.14f * prox;
        float tint_g = 0.90f + 0.10f * prox;
        float tint_b = 0.96f + 0.04f * prox;

        struct qnav_hud_quad *q = &quads[QNAV_Q_ICON_BASE + (uint32_t)i];
        hq_quad_mvp(q->mvp, ix, iy, iw, ih, aspect);
        hq_uv_sub(q->uv, icon_uv[i][0], icon_uv[i][1], 0.25f, 0.25f);
        hq_cxform_tint(q->cxform_mul, q->cxform_add, tint_r, tint_g, tint_b, ialpha);
        q->tex_ui = tex_atlas;
        q->visible = vis;
    }

    /* Quad 7: Subtle accent glow bloom behind center hub on open/switch pulse */
    float glow_a = clamped_t * (0.20f + 0.42f * snap_pulse);
    float glow_w = base_w * (0.64f + 0.08f * snap_pulse);
    float glow_h = glow_w * aspect;
    hq_quad_mvp(quads[QNAV_Q_HUB_GLOW].mvp, cx, cy, glow_w, glow_h, aspect);
    hq_uv_sub(quads[QNAV_Q_HUB_GLOW].uv, 0.75f, 0.50f, 0.25f, 0.25f);
    hq_cxform_tint(quads[QNAV_Q_HUB_GLOW].cxform_mul, quads[QNAV_Q_HUB_GLOW].cxform_add,
                   rf, gf, bf, glow_a);
    quads[QNAV_Q_HUB_GLOW].tex_ui = tex_atlas;
    quads[QNAV_Q_HUB_GLOW].visible = vis;

    /* Quad 8: Stationary circular 512x512 center hub disc (tex[2]) */
    float hub_w = base_w * 0.54f; /* ~199 px @ 1080p, ~398 px @ 4K */
    float hub_h = hub_w * aspect; /* exact 1:1 circle */
    hq_quad_mvp(quads[QNAV_Q_HUB_TEXT].mvp, cx, cy, hub_w, hub_h, aspect);
    hq_uv_identity(quads[QNAV_Q_HUB_TEXT].uv);
    hq_cxform_tint(quads[QNAV_Q_HUB_TEXT].cxform_mul, quads[QNAV_Q_HUB_TEXT].cxform_add,
                   1.0f, 1.0f, 1.0f, clamped_t);
    quads[QNAV_Q_HUB_TEXT].tex_ui = tex_hub;
    quads[QNAV_Q_HUB_TEXT].visible = vis;
}

/* Formats the native GTA VI PS5 DualSense control prompt injected into GXT2 "Markers" slots,
 * extending cleanly leftwards just like HQ Cash Control on ATMs.
 * Uses ONLY verified GTA VI tokens (NO |UrgentPulse — not present in GTA VI's GXT2 bank).
 * pulse_mask bits (QNAV_PULSE_*) highlight the pressed label with verified ~b~...~s~. */
static inline int qnav_format_native_prompt(char *out, size_t cap,
                                            const struct qnav_hud_state *st,
                                            const char *orig_label,
                                            uint32_t pulse_mask) {
    if (!out || cap == 0 || !st || !orig_label) return 0;
    if (!st->show_prompts)
        return snprintf(out, cap, "%s", orig_label);

    int preset = st->preset;
    if (preset < 0) preset = 0;
    if (preset > 4) preset = 4;
    int pure_van = (preset == 0 && st->tier_idx == 1);
    int has_tiers = (preset != 1);

    int p_filt  = ((pulse_mask & (QNAV_PULSE_L2 | QNAV_PULSE_R2)) != 0);
    int p_cross = ((pulse_mask & QNAV_PULSE_CROSS) != 0);
    int p_tp    = ((pulse_mask & QNAV_PULSE_TP) != 0);

    char edge_seg[64];
    edge_seg[0] = 0;
    if (!pure_van) {
        if (p_tp)
            snprintf(edge_seg, sizeof edge_seg, "~b~360°~s~ ~INPUT_MAP~  |  ");
        else
            snprintf(edge_seg, sizeof edge_seg, "360° ~INPUT_MAP~  |  ");
    }

    char tier_seg[80];
    tier_seg[0] = 0;
    if (has_tiers) {
        if (preset == 0) {
            if (p_cross)
                snprintf(tier_seg, sizeof tier_seg, "~b~Mode~s~ ~INPUT_FRONTEND_ACCEPT~  |  ");
            else
                snprintf(tier_seg, sizeof tier_seg, "Mode ~INPUT_FRONTEND_ACCEPT~  |  ");
        } else {
            int tv = st->tier_counts[st->tier_idx % 3];
            if (tv <= 0) tv = (st->tier_idx == 0) ? 6 : (st->tier_idx == 1) ? 10 : 15;
            if (p_cross)
                snprintf(tier_seg, sizeof tier_seg, "~b~Top %d~s~ ~INPUT_FRONTEND_ACCEPT~  |  ", tv);
            else
                snprintf(tier_seg, sizeof tier_seg, "Top %d ~INPUT_FRONTEND_ACCEPT~  |  ", tv);
        }
    }

    const char *filt_lbl = p_filt ? "~b~Filter~s~" : "Filter";
    return snprintf(out, cap, "%s%s%s ~INPUT_SCRIPT_LT~~INPUT_SCRIPT_RT~  |  %s",
                    edge_seg, tier_seg, filt_lbl, orig_label);
}
