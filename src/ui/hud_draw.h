#pragma once

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "qnav_ctrl.h"

#ifndef QNAV_PI
#define QNAV_PI 3.14159265358979323846f
#endif

/* Quad slots inside struct qnav_hud_blk.quads[] (draw order: 0 -> 8) */
#define QNAV_Q_WHEEL_BASE  0u
#define QNAV_Q_TICK_RING   1u
#define QNAV_Q_TOP_HALO    2u /* drawn BEHIND the active 12-o'clock icon */
#define QNAV_Q_ICON_BASE   3u /* 3..7 = 5 category icons */
#define QNAV_Q_HUB_TEXT    8u

/* Native prompt button-press pulse bits */
#define QNAV_PULSE_L2      (1u << 0)
#define QNAV_PULSE_R2      (1u << 1)
#define QNAV_PULSE_CROSS   (1u << 2)
#define QNAV_PULSE_TP      (1u << 3)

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

/* Initializes embedded Roboto-Medium font (idempotent). Returns 1 on success. */
int qnav_hud_init_font(void);

/* Renders static 512x512 radial wheel disc (uploaded once at attach). */
void qnav_hud_draw_wheel_base(uint32_t *buf, uint32_t w, uint32_t h);

/* Renders static 512x512 atlas:
 *   (0,   0, 256, 256): Rotating compass tick ring
 *   (256, 0, 128, 128): Icon 0 (Quick)
 *   (384, 0, 128, 128): Icon 1 (Auto)
 *   (0, 256, 128, 128): Icon 2 (Utilities)
 *   (128,256,128, 128): Icon 3 (Exploration)
 *   (256,256,128, 128): Icon 4 (Robberies)
 *   (384,256,128, 128): Top 12-o'clock glow halo */
void qnav_hud_draw_atlas(uint32_t *buf, uint32_t w, uint32_t h);

/* Renders dynamic 512x256 centered hub readout (uploaded only on state change). */
void qnav_hud_draw_hub(uint32_t *buf, uint32_t w, uint32_t h, const struct qnav_hud_state *st);

/* Returns the RGBA accent color for category 0..4 (0..255). */
void qnav_hud_tab_accent(int preset, uint8_t *r, uint8_t *g, uint8_t *b);

/* Returns shortest signed circular delta from cur to target on a 5-slot ring (-2.5..+2.5). */
static inline float qnav_wrap_delta5(float cur, float target) {
    float d = target - cur;
    while (d >  2.5f) d -= 5.0f;
    while (d < -2.5f) d += 5.0f;
    return d;
}

/* Normalizes a continuous 5-slot ring position into [0, 5). */
static inline float qnav_wrap_pos5(float x) {
    while (x >= 5.0f) x -= 5.0f;
    while (x <  0.0f) x += 5.0f;
    return x;
}

/* Computes aspect-corrected rotated 2x4 screen-space MVP mapping unit quad [0..1]^2
 * centered at normalized (cx, cy) with normalized width w, height h. */
static inline void qnav_hud_compute_mvp_rot(float mvp[8], float cx, float cy,
                                            float w, float h, float angle_rad, float aspect) {
    float c = cosf(angle_rad);
    float s = sinf(angle_rad);
    float ax =  2.0f * w * c;
    float bx = -2.0f * (h / aspect) * s;
    float ay = -2.0f * (w * aspect) * s;
    float by = -2.0f * h * c;
    mvp[0] = ax;
    mvp[1] = bx;
    mvp[2] = 0.0f;
    mvp[3] = (2.0f * cx - 1.0f) - 0.5f * (ax + bx);
    mvp[4] = ay;
    mvp[5] = by;
    mvp[6] = 0.0f;
    mvp[7] = (1.0f - 2.0f * cy) - 0.5f * (ay + by);
}

/* Sets identity 2x4 UV transform matrix. */
static inline void qnav_hud_set_identity_uv(float uv[8]) {
    uv[0] = 1.0f; uv[1] = 0.0f; uv[2] = 0.0f; uv[3] = 0.0f;
    uv[4] = 0.0f; uv[5] = 1.0f; uv[6] = 0.0f; uv[7] = 0.0f;
}

/* Sets sub-rectangle 2x4 UV transform matrix inside [0..1]^2 atlas. */
static inline void qnav_hud_set_sub_uv(float uv[8], float u0, float v0, float uw, float vh) {
    uv[0] = uw;   uv[1] = 0.0f; uv[2] = 0.0f; uv[3] = u0;
    uv[4] = 0.0f; uv[5] = vh;   uv[6] = 0.0f; uv[7] = v0;
}

/* Computes screen-space transforms and premultiplied cxform tints for all 9 wheel quads.
 * open_t: 0.0 (hidden) .. 1.0 (settled).
 * anim_angle: continuous 5-slot ring position (0=Quick at 12 o'clock, 1=Auto, ...).
 * snap_pulse: 0.0..1.0 lock-in pulse on tab switch / button press.
 * preset: 0..4 active category for accent tint.
 * ui_pos: QNAV_UI_POS_* (default bottom_left). */
static inline void qnav_hud_layout_wheel(struct qnav_hud_quad quads[QNAV_HUD_QUAD_COUNT],
                                         uint64_t tex_wheel, uint64_t tex_atlas, uint64_t tex_hub,
                                         float open_t, float anim_angle, float snap_pulse,
                                         int preset, int ui_pos) {
    const float aspect = 16.0f / 9.0f;
    float inv = 1.0f - open_t;
    /* Subtle GTA scale-in pop on open */
    float scale_in = 0.86f + 0.14f * open_t;
    float base_w = 0.104f * scale_in; /* ~399 px diameter @ 4K, ~200 px @ 1080p */
    float base_h = base_w * aspect;   /* ~0.185 screen height (square on 16:9) */

    float cx = 0.088f;
    float cy = 0.808f;
    switch (ui_pos) {
        case QNAV_UI_POS_TOP_LEFT:     cx = 0.088f; cy = 0.192f; break;
        case QNAV_UI_POS_TOP_RIGHT:    cx = 0.912f; cy = 0.192f; break;
        case QNAV_UI_POS_BOTTOM_RIGHT: cx = 0.912f; cy = 0.808f; break;
        default:                       cx = 0.088f; cy = 0.808f; break;
    }
    /* Gentle vertical slide settle */
    if (ui_pos == QNAV_UI_POS_TOP_LEFT || ui_pos == QNAV_UI_POS_TOP_RIGHT)
        cy -= 0.018f * inv;
    else
        cy += 0.018f * inv;

    uint8_t ar = 255u, ag = 255u, ab = 255u;
    qnav_hud_tab_accent(preset, &ar, &ag, &ab);
    float rf = (float)ar / 255.0f;
    float gf = (float)ag / 255.0f;
    float bf = (float)ab / 255.0f;

    uint32_t vis = (open_t > 0.005f) ? 1u : 0u;
    float step = (2.0f * QNAV_PI) / 5.0f;

    /* Zero all quads first */
    memset(quads, 0, sizeof(struct qnav_hud_quad) * QNAV_HUD_QUAD_COUNT);

    /* Quad 0: Static radial wheel disc */
    qnav_hud_compute_mvp_rot(quads[QNAV_Q_WHEEL_BASE].mvp, cx, cy, base_w, base_h, 0.0f, aspect);
    qnav_hud_set_identity_uv(quads[QNAV_Q_WHEEL_BASE].uv);
    quads[QNAV_Q_WHEEL_BASE].cxform_mul[0] = open_t;
    quads[QNAV_Q_WHEEL_BASE].cxform_mul[1] = open_t;
    quads[QNAV_Q_WHEEL_BASE].cxform_mul[2] = open_t;
    quads[QNAV_Q_WHEEL_BASE].cxform_mul[3] = open_t;
    quads[QNAV_Q_WHEEL_BASE].tex_ui = tex_wheel;
    quads[QNAV_Q_WHEEL_BASE].visible = vis;

    /* Quad 1: Rotating precision compass tick ring (GPU affine rotation!) */
    float ring_ang = -anim_angle * step;
    float ring_w = base_w * 0.965f;
    float ring_h = ring_w * aspect;
    qnav_hud_compute_mvp_rot(quads[QNAV_Q_TICK_RING].mvp, cx, cy, ring_w, ring_h, ring_ang, aspect);
    qnav_hud_set_sub_uv(quads[QNAV_Q_TICK_RING].uv, 0.0f, 0.0f, 0.5f, 0.5f);
    quads[QNAV_Q_TICK_RING].cxform_mul[0] = open_t;
    quads[QNAV_Q_TICK_RING].cxform_mul[1] = open_t;
    quads[QNAV_Q_TICK_RING].cxform_mul[2] = open_t;
    quads[QNAV_Q_TICK_RING].cxform_mul[3] = open_t;
    quads[QNAV_Q_TICK_RING].tex_ui = tex_atlas;
    quads[QNAV_Q_TICK_RING].visible = vis;

    /* Quads 2..6: 5 orbiting category icons (active smoothly sits at 12 o'clock, ALWAYS upright!) */
    static const float icon_uv[5][2] = {
        { 0.50f, 0.00f }, /* 0: Quick       (256,   0) */
        { 0.75f, 0.00f }, /* 1: Auto        (384,   0) */
        { 0.00f, 0.50f }, /* 2: Utilities   (  0, 256) */
        { 0.25f, 0.50f }, /* 3: Exploration (128, 256) */
        { 0.50f, 0.50f }, /* 4: Robberies   (256, 256) */
    };
    const float orbit_rx = base_w * (179.0f / 512.0f);
    const float orbit_ry = base_h * (179.0f / 512.0f);

    /* Quad 7: Top 12-o'clock radial glow halo (drawn behind active icon visually via add/subtle alpha) */
    float halo_sc = 1.0f + 0.16f * snap_pulse;
    float halo_w = base_w * 0.34f * halo_sc;
    float halo_h = halo_w * aspect;
    float halo_alpha = open_t * (0.48f + 0.42f * snap_pulse);
    qnav_hud_compute_mvp_rot(quads[QNAV_Q_TOP_HALO].mvp, cx, cy - orbit_ry, halo_w, halo_h, 0.0f, aspect);
    qnav_hud_set_sub_uv(quads[QNAV_Q_TOP_HALO].uv, 0.75f, 0.50f, 0.25f, 0.25f);
    quads[QNAV_Q_TOP_HALO].cxform_mul[0] = halo_alpha * rf;
    quads[QNAV_Q_TOP_HALO].cxform_mul[1] = halo_alpha * gf;
    quads[QNAV_Q_TOP_HALO].cxform_mul[2] = halo_alpha * bf;
    quads[QNAV_Q_TOP_HALO].cxform_mul[3] = halo_alpha;
    quads[QNAV_Q_TOP_HALO].tex_ui = tex_atlas;
    quads[QNAV_Q_TOP_HALO].visible = vis;

    for (int i = 0; i < 5; i++) {
        float diff = (float)i - anim_angle;
        float theta = -QNAV_PI * 0.5f + diff * step; /* -90 deg = 12 o'clock top */
        float ix = cx + orbit_rx * cosf(theta);
        float iy = cy + orbit_ry * sinf(theta);

        /* Proximity to 12 o'clock: 1.0 right at top, 0.0 elsewhere */
        float c_top = 0.5f * (1.0f - sinf(theta)); /* sin(-pi/2) = -1 -> c_top = 1.0 */
        float prox = c_top * c_top * c_top;
        float iscale = 0.78f + 0.42f * prox + ((i == preset) ? 0.09f * snap_pulse : 0.0f);
        float iw = base_w * 0.145f * iscale;
        float ih = iw * aspect;

        float ialpha = open_t * (0.46f + 0.54f * prox);
        /* Blend gently from cool off-white to crisp accented white when centered at top */
        float tr = ialpha * (0.86f + 0.14f * (0.6f + 0.4f * rf) * prox);
        float tg = ialpha * (0.88f + 0.12f * (0.6f + 0.4f * gf) * prox);
        float tb = ialpha * (0.92f + 0.08f * (0.6f + 0.4f * bf) * prox);

        struct qnav_hud_quad *q = &quads[QNAV_Q_ICON_BASE + (uint32_t)i];
        qnav_hud_compute_mvp_rot(q->mvp, ix, iy, iw, ih, 0.0f, aspect);
        qnav_hud_set_sub_uv(q->uv, icon_uv[i][0], icon_uv[i][1], 0.25f, 0.25f);
        q->cxform_mul[0] = tr;
        q->cxform_mul[1] = tg;
        q->cxform_mul[2] = tb;
        q->cxform_mul[3] = ialpha;
        q->tex_ui = tex_atlas;
        q->visible = vis;
    }

    /* Quad 8: Center hub readout (512x256 -> 2:1 aspect inside inner ring) */
    float hub_w = base_w * 0.465f;
    float hub_h = hub_w * aspect * 0.5f;
    float hub_cy = cy + base_h * 0.015f;
    qnav_hud_compute_mvp_rot(quads[QNAV_Q_HUB_TEXT].mvp, cx, hub_cy, hub_w, hub_h, 0.0f, aspect);
    qnav_hud_set_identity_uv(quads[QNAV_Q_HUB_TEXT].uv);
    quads[QNAV_Q_HUB_TEXT].cxform_mul[0] = open_t;
    quads[QNAV_Q_HUB_TEXT].cxform_mul[1] = open_t;
    quads[QNAV_Q_HUB_TEXT].cxform_mul[2] = open_t;
    quads[QNAV_Q_HUB_TEXT].cxform_mul[3] = open_t;
    quads[QNAV_Q_HUB_TEXT].tex_ui = tex_hub;
    quads[QNAV_Q_HUB_TEXT].visible = vis;
}

/* Formats the native GTA VI PS5 DualSense control prompt injected into GXT2 "Change Camera" slots,
 * extending cleanly leftwards just like HQ Cash Control on ATMs.
 * pulse_mask bits (QNAV_PULSE_*) append |UrgentPulse to blip the exact pressed button! */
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

    const char *t_l2 = (pulse_mask & QNAV_PULSE_L2)    ? "~INPUT_SCRIPT_LT|UrgentPulse~"      : "~INPUT_SCRIPT_LT~";
    const char *t_r2 = (pulse_mask & QNAV_PULSE_R2)    ? "~INPUT_SCRIPT_RT|UrgentPulse~"      : "~INPUT_SCRIPT_RT~";
    const char *t_x  = (pulse_mask & QNAV_PULSE_CROSS) ? "~INPUT_FRONTEND_ACCEPT|UrgentPulse~" : "~INPUT_FRONTEND_ACCEPT~";
    const char *t_tp = (pulse_mask & QNAV_PULSE_TP)    ? "~INPUT_MAP|UrgentPulse~"            : "~INPUT_MAP~";

    char tier_seg[80];
    tier_seg[0] = 0;
    if (has_tiers) {
        if (preset == 0) {
            snprintf(tier_seg, sizeof tier_seg, "%s %s  |  ",
                     pure_van ? "Quick" : "Vanilla", t_x);
        } else {
            int next_t = (st->tier_idx + 1) % 3;
            int nv = st->tier_counts[next_t] > 0 ? st->tier_counts[next_t]
                   : (next_t == 0 ? 6 : next_t == 1 ? 10 : 15);
            snprintf(tier_seg, sizeof tier_seg, "Top %d %s  |  ", nv, t_x);
        }
    }

    char edge_seg[64];
    edge_seg[0] = 0;
    if (!pure_van) {
        snprintf(edge_seg, sizeof edge_seg, "%s %s  |  ",
                 st->edge_arrows ? "360 Off" : "360 On", t_tp);
    }

    return snprintf(out, cap, "%s%sFilter %s%s  |  %s",
                    edge_seg, tier_seg, t_l2, t_r2, orig_label);
}
