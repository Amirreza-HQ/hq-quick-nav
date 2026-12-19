#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../third_party/stb_truetype.h"
#include "roboto_ttf.h"
#include "hud_draw.h"

struct qnav_rgb {
    uint8_t r, g, b;
};

/* Crisp GTA VI-native palette: deep translucent charcoal + pure white + restrained category accents. */
static const struct qnav_rgb COL_WHITE      = { 248, 250, 255 };
static const struct qnav_rgb COL_MUTED      = { 178, 186, 200 };
static const struct qnav_rgb COL_SHADOW     = {   4,   6,  10 };
static const struct qnav_rgb COL_CHARCOAL   = {  14,  17,  22 };
static const struct qnav_rgb COL_INNER      = {  10,  12,  16 };
static const struct qnav_rgb COL_EV_GREEN   = {  72, 224, 152 };

static const struct qnav_rgb TAB_ACCENTS[5] = {
    { 242, 204, 118 }, /* 0: Quick       (warm gold) */
    {  96, 198, 255 }, /* 1: Auto        (ice cyan) */
    { 118, 228, 168 }, /* 2: Utilities   (fresh mint) */
    { 196, 160, 255 }, /* 3: Exploration (soft violet) */
    { 255, 114, 108 }, /* 4: Robberies   (signal coral) */
};

static const char *TAB_TITLES[5] = {
    "QUICK",
    "AUTO",
    "UTILITIES",
    "EXPLORE",
    "ROBBERIES"
};

static stbtt_fontinfo g_font;
static int g_font_ready = 0;

int qnav_hud_init_font(void) {
    if (g_font_ready) return 1;
    if (stbtt_InitFont(&g_font, QNAV_ROBOTO_TTF, stbtt_GetFontOffsetForIndex(QNAV_ROBOTO_TTF, 0))) {
        g_font_ready = 1;
        return 1;
    }
    return 0;
}

void qnav_hud_tab_accent(int preset, uint8_t *r, uint8_t *g, uint8_t *b) {
    if (preset < 0) preset = 0;
    if (preset > 4) preset = 4;
    if (r) *r = TAB_ACCENTS[preset].r;
    if (g) *g = TAB_ACCENTS[preset].g;
    if (b) *b = TAB_ACCENTS[preset].b;
}

static inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

static inline float smoothstep(float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

/* Source-over premultiplied RGBA8 (R in low byte, A in high byte). */
static inline void blend_px(uint32_t *buf, uint32_t w, uint32_t h,
                            int x, int y, struct qnav_rgb c, float alpha) {
    if ((unsigned)x >= w || (unsigned)y >= h) return;
    if (alpha <= 0.001f) return;
    if (alpha > 1.0f) alpha = 1.0f;

    uint32_t sa = (uint32_t)(alpha * 255.0f + 0.5f);
    if (sa == 0) return;
    uint32_t sr = (uint32_t)((float)c.r * alpha + 0.5f);
    uint32_t sg = (uint32_t)((float)c.g * alpha + 0.5f);
    uint32_t sb = (uint32_t)((float)c.b * alpha + 0.5f);
    if (sr > sa) sr = sa;
    if (sg > sa) sg = sa;
    if (sb > sa) sb = sa;

    uint32_t d = buf[(size_t)y * w + (size_t)x];
    uint32_t dr =  d        & 0xFFu;
    uint32_t dg = (d >>  8) & 0xFFu;
    uint32_t db = (d >> 16) & 0xFFu;
    uint32_t da = (d >> 24) & 0xFFu;
    uint32_t ia = 255u - sa;

    uint32_t oa = sa + (da * ia + 127u) / 255u;
    uint32_t or_ = sr + (dr * ia + 127u) / 255u;
    uint32_t og = sg + (dg * ia + 127u) / 255u;
    uint32_t ob = sb + (db * ia + 127u) / 255u;
    if (oa > 255u) oa = 255u;
    if (or_ > oa) or_ = oa;
    if (og > oa) og = oa;
    if (ob > oa) ob = oa;

    buf[(size_t)y * w + (size_t)x] = or_ | (og << 8) | (ob << 16) | (oa << 24);
}

static inline float sd_segment(float px, float py, float ax, float ay, float bx, float by) {
    float pax = px - ax, pay = py - ay;
    float bax = bx - ax, bay = by - ay;
    float denom = bax * bax + bay * bay;
    float h = (denom > 1e-6f) ? clampf((pax * bax + pay * bay) / denom, 0.0f, 1.0f) : 0.0f;
    float dx = pax - bax * h, dy = pay - bay * h;
    return sqrtf(dx * dx + dy * dy);
}

static inline float sd_circle(float px, float py, float cx, float cy, float r) {
    float dx = px - cx, dy = py - cy;
    return sqrtf(dx * dx + dy * dy) - r;
}

static inline float sd_round_box(float px, float py, float cx, float cy,
                                 float hw, float hh, float r) {
    float qx = fabsf(px - cx) - hw + r;
    float qy = fabsf(py - cy) - hh + r;
    float ox = qx > 0.0f ? qx : 0.0f;
    float oy = qy > 0.0f ? qy : 0.0f;
    float inside = (qx > qy ? qx : qy);
    if (inside > 0.0f) inside = 0.0f;
    return sqrtf(ox * ox + oy * oy) + inside - r;
}

static inline float ang_diff(float a, float b) {
    float d = a - b;
    while (d >  QNAV_PI) d -= 2.0f * QNAV_PI;
    while (d < -QNAV_PI) d += 2.0f * QNAV_PI;
    return d;
}

/* =========================================================================
 * Tex 0 (512x512): Static GTA VI Radial Wheel Base (uploaded ONCE)
 * ========================================================================= */
void qnav_hud_draw_wheel_base(uint32_t *buf, uint32_t w, uint32_t h) {
    if (!buf || w < 128 || h < 128) return;
    memset(buf, 0, (size_t)w * (size_t)h * 4u);

    const float cx = (float)w * 0.5f;
    const float cy = (float)h * 0.5f;
    const float sc = (float)w / 512.0f;
    const float r_outer = 232.0f * sc;
    const float r_ring_in = 126.0f * sc;
    const float r_hub = 121.0f * sc;
    const float step = (2.0f * QNAV_PI) / 5.0f;

    for (uint32_t y = 0; y < h; y++) {
        for (uint32_t x = 0; x < w; x++) {
            float px = (float)x + 0.5f;
            float py = (float)y + 0.5f;
            float dx = px - cx;
            float dy = py - cy;
            float r = sqrtf(dx * dx + dy * dy);
            float ang = atan2f(dy, dx); /* -PI/2 is 12 o'clock top */

            /* 1) Soft outer drop shadow for crisp separation from bright Vice City streets */
            if (r > r_outer - 4.0f * sc && r < r_outer + 20.0f * sc) {
                float sa = (1.0f - smoothstep(r_outer, r_outer + 18.0f * sc, r)) * 0.42f;
                blend_px(buf, w, h, (int)x, (int)y, COL_SHADOW, sa);
            }

            /* 2) Main frosted dark charcoal outer ring */
            float ring_cov = clampf(r_outer - r + 0.5f, 0.0f, 1.0f) *
                             clampf(r - r_ring_in + 0.5f, 0.0f, 1.0f);
            if (ring_cov > 0.001f) {
                float t_rad = clampf((r - r_ring_in) / (r_outer - r_ring_in), 0.0f, 1.0f);
                /* Subtle vertical sheen like Rockstar's weapon wheel */
                float top_sheen = clampf(0.5f * (1.0f - dy / r_outer), 0.0f, 1.0f);
                struct qnav_rgb base = {
                    (uint8_t)(COL_CHARCOAL.r + (uint8_t)(12.0f * top_sheen + 4.0f * t_rad)),
                    (uint8_t)(COL_CHARCOAL.g + (uint8_t)(14.0f * top_sheen + 5.0f * t_rad)),
                    (uint8_t)(COL_CHARCOAL.b + (uint8_t)(18.0f * top_sheen + 6.0f * t_rad)),
                };
                float base_a = (0.74f + 0.12f * (1.0f - t_rad)) * ring_cov;
                blend_px(buf, w, h, (int)x, (int)y, base, base_a);

                /* 3) Highlighted 12-o'clock active wedge (-126 deg .. -54 deg) */
                float ad = fabsf(ang_diff(ang, -QNAV_PI * 0.5f));
                float half_wedge = step * 0.5f;
                float wedge_cov = clampf((half_wedge - ad) * r + 0.5f, 0.0f, 1.0f);
                if (wedge_cov > 0.001f) {
                    float wa = (0.14f + 0.14f * (1.0f - t_rad)) * wedge_cov * ring_cov;
                    blend_px(buf, w, h, (int)x, (int)y, COL_WHITE, wa);
                }

                /* 4) Hairline 5-sector dividers (72 deg apart, centered around 12 o'clock) */
                float min_div_d = 1e6f;
                for (int s = 0; s < 5; s++) {
                    float div_a = -QNAV_PI * 0.5f + ((float)s - 0.5f) * step;
                    float dd = fabsf(ang_diff(ang, div_a)) * r;
                    if (dd < min_div_d) min_div_d = dd;
                }
                if (min_div_d < 2.2f * sc) {
                    float da = clampf(1.2f * sc - min_div_d, 0.0f, 1.0f) * 0.24f * ring_cov;
                    blend_px(buf, w, h, (int)x, (int)y, COL_WHITE, da);
                }

                /* 5) Crisp active top rim arc (12 o'clock) */
                float d_rim = fabsf(r - (r_outer - 2.0f * sc));
                if (wedge_cov > 0.001f && d_rim < 3.4f * sc) {
                    float arc_a = clampf(2.2f * sc - d_rim, 0.0f, 1.0f) * 0.92f * wedge_cov;
                    blend_px(buf, w, h, (int)x, (int)y, COL_WHITE, arc_a);
                }
            }

            /* 6) Inner translucent center hub disc (slightly darker for punchy typography) */
            float hub_cov = clampf(r_hub - r + 0.5f, 0.0f, 1.0f);
            if (hub_cov > 0.001f) {
                float vig = clampf(r / r_hub, 0.0f, 1.0f);
                blend_px(buf, w, h, (int)x, (int)y, COL_INNER, (0.64f + 0.14f * vig) * hub_cov);
            }

            /* 7) Outer & inner hairline bevel rings */
            float d_out = fabsf(r - r_outer);
            if (d_out < 1.8f * sc)
                blend_px(buf, w, h, (int)x, (int)y, COL_WHITE, clampf(1.1f * sc - d_out, 0.0f, 1.0f) * 0.30f);

            float d_in = fabsf(r - r_ring_in);
            if (d_in < 1.6f * sc)
                blend_px(buf, w, h, (int)x, (int)y, COL_WHITE, clampf(1.0f * sc - d_in, 0.0f, 1.0f) * 0.22f);

            /* 8) Subtle top 12-o'clock chevron notch (Phase 2 upward expansion cue!) */
            float ch_y = cy - r_outer - 10.5f * sc;
            float d_cl = sd_segment(px, py, cx - 8.5f * sc, ch_y + 4.5f * sc, cx, ch_y - 3.5f * sc);
            float d_cr = sd_segment(px, py, cx + 8.5f * sc, ch_y + 4.5f * sc, cx, ch_y - 3.5f * sc);
            float d_ch = (d_cl < d_cr ? d_cl : d_cr);
            if (d_ch < 2.6f * sc)
                blend_px(buf, w, h, (int)x, (int)y, COL_WHITE, clampf(1.7f * sc - d_ch, 0.0f, 1.0f) * 0.72f);
        }
    }
}

/* =========================================================================
 * Tex 1 (512x512): Static Compass Tick Ring + 5 Crisp Vector Icons + Halo
 * ========================================================================= */
static void draw_tick_ring(uint32_t *buf, uint32_t bw, uint32_t bh,
                           uint32_t ox, uint32_t oy, uint32_t sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.5f;
    float sc = (float)sz / 256.0f;
    float r_mid = 66.0f * sc;

    for (uint32_t ly = 0; ly < sz; ly++) {
        for (uint32_t lx = 0; lx < sz; lx++) {
            float px = (float)(ox + lx) + 0.5f;
            float py = (float)(oy + ly) + 0.5f;
            float dx = px - cx, dy = py - cy;
            float r = sqrtf(dx * dx + dy * dy);
            if (r < 54.0f * sc || r > 118.0f * sc) continue;

            float ang = atan2f(dy, dx);
            /* 60 fine ticks around r = 63..69, with 5 major ticks aligned at -90 deg + s*72 deg */
            if (r > 59.0f * sc && r < 72.0f * sc) {
                float rel_a = ang - (-QNAV_PI * 0.5f);
                while (rel_a < 0.0f) rel_a += 2.0f * QNAV_PI;
                while (rel_a >= 2.0f * QNAV_PI) rel_a -= 2.0f * QNAV_PI;
                float slot = rel_a / (2.0f * QNAV_PI) * 60.0f;
                int si = ((int)floorf(slot + 0.5f)) % 60;
                float frac = fabsf(slot - floorf(slot + 0.5f)) * (2.0f * QNAV_PI / 60.0f) * r;
                int major = ((si % 12) == 0);
                float half_len = major ? 5.2f * sc : 2.6f * sc;
                float dr = fabsf(r - r_mid);
                if (dr < half_len + 1.0f * sc && frac < (major ? 2.0f : 1.25f) * sc) {
                    float cov_r = clampf(half_len + 0.5f * sc - dr, 0.0f, 1.0f);
                    float cov_a = clampf((major ? 1.3f : 0.7f) * sc - frac, 0.0f, 1.0f);
                    blend_px(buf, bw, bh, (int)(ox + lx), (int)(oy + ly),
                             COL_WHITE, cov_r * cov_a * (major ? 0.65f : 0.24f));
                }
            }
            /* 5 subtle outer sector diamond pips aligned with icon angles (rotate with ring!) */
            if (r > 106.0f * sc && r < 116.0f * sc) {
                for (int s = 0; s < 5; s++) {
                    float pa = -QNAV_PI * 0.5f + (float)s * (2.0f * QNAV_PI / 5.0f);
                    float sx = cx + 111.5f * sc * cosf(pa);
                    float sy = cy + 111.5f * sc * sinf(pa);
                    float d = sd_circle(px, py, sx, sy, 2.3f * sc);
                    if (d < 1.2f * sc)
                        blend_px(buf, bw, bh, (int)(ox + lx), (int)(oy + ly),
                                 COL_WHITE, clampf(0.8f * sc - d, 0.0f, 1.0f) * 0.38f);
                }
            }
        }
    }
}

/* 4x4 supersampled SDF icon cell helper */
static void draw_icon_sdf(uint32_t *buf, uint32_t bw, uint32_t bh,
                          uint32_t ox, uint32_t oy, uint32_t sz,
                          float (*sdf_fn)(float nx, float ny)) {
    for (uint32_t ly = 0; ly < sz; ly++) {
        for (uint32_t lx = 0; lx < sz; lx++) {
            float cov = 0.0f;
            float sh_cov = 0.0f;
            for (int sy = 0; sy < 4; sy++) {
                for (int sx = 0; sx < 4; sx++) {
                    float nx = (((float)lx + ((float)sx + 0.5f) * 0.25f) / (float)sz) * 2.0f - 1.0f;
                    float ny = (((float)ly + ((float)sy + 0.5f) * 0.25f) / (float)sz) * 2.0f - 1.0f;
                    float d = sdf_fn(nx, ny);
                    if (d <= 0.0f) cov += 1.0f;
                    float ds = sdf_fn(nx - 0.02f, ny - 0.045f);
                    if (ds <= 0.025f) sh_cov += 1.0f;
                }
            }
            cov *= (1.0f / 16.0f);
            sh_cov *= (1.0f / 16.0f);
            if (sh_cov > 0.01f)
                blend_px(buf, bw, bh, (int)(ox + lx), (int)(oy + ly), COL_SHADOW, sh_cov * 0.45f);
            if (cov > 0.01f)
                blend_px(buf, bw, bh, (int)(ox + lx), (int)(oy + ly), COL_WHITE, cov);
        }
    }
}

/* Icon 0: Quick — crisp 4-point spark star */
static float sdf_icon_quick(float x, float y) {
    float ax = fabsf(x), ay = fabsf(y);
    float d_v = sd_segment(ax, ay, 0.0f, 0.0f, 0.0f, 0.62f) - (0.20f * (1.0f - clampf(ay / 0.65f, 0.0f, 1.0f)) + 0.02f);
    float d_h = sd_segment(ax, ay, 0.0f, 0.0f, 0.62f, 0.0f) - (0.20f * (1.0f - clampf(ax / 0.65f, 0.0f, 1.0f)) + 0.02f);
    float d_c = sd_circle(x, y, 0.0f, 0.0f, 0.21f);
    float d = d_v < d_h ? d_v : d_h;
    return d < d_c ? d : d_c;
}

/* Icon 1: Auto — crisp steering wheel */
static float sdf_icon_auto(float x, float y) {
    float r_rim = fabsf(sd_circle(x, y, 0.0f, 0.0f, 0.50f)) - 0.088f;
    float d_hub = sd_circle(x, y, 0.0f, 0.04f, 0.14f);
    float d_l = sd_segment(x, y, -0.45f, -0.02f, -0.10f, 0.04f) - 0.068f;
    float d_r = sd_segment(x, y,  0.45f, -0.02f,  0.10f, 0.04f) - 0.068f;
    float d_b = sd_segment(x, y,  0.0f,   0.12f,  0.0f,  0.47f) - 0.072f;
    float d = r_rim;
    if (d_hub < d) d = d_hub;
    if (d_l < d) d = d_l;
    if (d_r < d) d = d_r;
    if (d_b < d) d = d_b;
    return d;
}

/* Icon 2: Utilities — crisp shopping bag */
static float sdf_icon_util(float x, float y) {
    float d_body = sd_round_box(x, y, 0.0f, 0.16f, 0.44f, 0.40f, 0.09f);
    /* Handle arc above body */
    float r_h = fabsf(sd_circle(x, y, 0.0f, -0.22f, 0.23f)) - 0.075f;
    if (y > -0.16f) r_h = 1.0f;
    /* Cut small inner handle slot */
    float d_slot = sd_round_box(x, y, 0.0f, 0.00f, 0.11f, 0.045f, 0.02f);
    float d = (d_body < r_h) ? d_body : r_h;
    if (-d_slot > d) d = -d_slot;
    return d;
}

/* Icon 3: Exploration — crisp compass rose */
static float sdf_icon_explore(float x, float y) {
    float d_ring = fabsf(sd_circle(x, y, 0.0f, 0.0f, 0.54f)) - 0.068f;
    /* Diagonal needle NE -> SW */
    float rx = (x + y) * 0.70710678f;
    float ry = (y - x) * 0.70710678f;
    float d_n = sd_segment(rx, ry, 0.0f, -0.34f, 0.0f, 0.34f) -
                (0.145f * (1.0f - clampf(fabsf(ry) / 0.36f, 0.0f, 1.0f)) + 0.01f);
    float d_hole = sd_circle(x, y, 0.0f, 0.0f, 0.065f);
    float d = d_ring < d_n ? d_ring : d_n;
    if (-d_hole > d) d = -d_hole;
    return d;
}

/* Icon 4: Robberies — crisp faceted diamond */
static float sdf_icon_rob(float x, float y) {
    float ax = fabsf(x);
    /* Top trapezoid + bottom triangle */
    float d_top_edge = (-0.42f - y);
    float d_shoulder = ((ax - 0.34f) * 0.78f + (-0.42f - y) * 0.62f);
    float d_side_bot = ((ax - 0.58f) * 0.78f + (y + 0.12f) * 0.62f);
    float d_gem = d_top_edge;
    if (d_shoulder > d_gem) d_gem = d_shoulder;
    if (d_side_bot > d_gem) d_gem = d_side_bot;
    /* Subtle facet line across crown */
    float d_cut1 = fabsf(y + 0.13f) - 0.028f;
    if (d_gem < -0.02f && -d_cut1 > d_gem) d_gem = -d_cut1;
    return d_gem;
}

static void draw_halo_cell(uint32_t *buf, uint32_t bw, uint32_t bh,
                           uint32_t ox, uint32_t oy, uint32_t sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.5f;
    float max_r = (float)sz * 0.48f;
    for (uint32_t ly = 0; ly < sz; ly++) {
        for (uint32_t lx = 0; lx < sz; lx++) {
            float dx = ((float)(ox + lx) + 0.5f) - cx;
            float dy = ((float)(oy + ly) + 0.5f) - cy;
            float t = clampf(sqrtf(dx * dx + dy * dy) / max_r, 0.0f, 1.0f);
            float a = (1.0f - t);
            a = a * a * 0.85f;
            blend_px(buf, bw, bh, (int)(ox + lx), (int)(oy + ly), COL_WHITE, a);
        }
    }
}

void qnav_hud_draw_atlas(uint32_t *buf, uint32_t w, uint32_t h) {
    if (!buf || w < 512 || h < 512) return;
    memset(buf, 0, (size_t)w * (size_t)h * 4u);

    draw_tick_ring(buf, w, h,   0,   0, 256);
    draw_icon_sdf (buf, w, h, 256,   0, 128, sdf_icon_quick);
    draw_icon_sdf (buf, w, h, 384,   0, 128, sdf_icon_auto);
    draw_icon_sdf (buf, w, h,   0, 256, 128, sdf_icon_util);
    draw_icon_sdf (buf, w, h, 128, 256, 128, sdf_icon_explore);
    draw_icon_sdf (buf, w, h, 256, 256, 128, sdf_icon_rob);
    draw_halo_cell(buf, w, h, 384, 256, 128);
}

/* =========================================================================
 * Tex 2 (512x256): Dynamic Center Hub Readout (updated ONLY on change)
 * ========================================================================= */
static unsigned utf8_next(const char **s) {
    const unsigned char *p = (const unsigned char *)*s;
    unsigned c = *p++;
    if (c >= 0xF0u && p[0] && p[1] && p[2]) {
        c = ((c & 7u) << 18) | ((p[0] & 63u) << 12) | ((p[1] & 63u) << 6) | (p[2] & 63u);
        p += 3;
    } else if (c >= 0xE0u && p[0] && p[1]) {
        c = ((c & 15u) << 12) | ((p[0] & 63u) << 6) | (p[1] & 63u);
        p += 2;
    } else if (c >= 0xC0u && p[0]) {
        c = ((c & 31u) << 6) | (p[0] & 63u);
        p += 1;
    }
    *s = (const char *)p;
    return c;
}

static float text_width_px(const char *s, float px_h) {
    if (!g_font_ready || !s) return 0.0f;
    float sc = stbtt_ScaleForPixelHeight(&g_font, px_h);
    float pen = 0.0f;
    while (*s) {
        int cp = (int)utf8_next(&s);
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&g_font, cp, &adv, &lsb);
        pen += (float)adv * sc;
        if (*s) {
            const char *p2 = s;
            int next_cp = (int)utf8_next(&p2);
            pen += (float)stbtt_GetCodepointKernAdvance(&g_font, cp, next_cp) * sc;
        }
    }
    return pen;
}

static void draw_text_centered_shadow(uint32_t *buf, uint32_t w, uint32_t h,
                                      float cx, float cy, float px_h, const char *s,
                                      struct qnav_rgb col, float alpha) {
    if (!g_font_ready || !s || !s[0]) return;
    float sc = stbtt_ScaleForPixelHeight(&g_font, px_h);
    int asc = 0, desc = 0, gap = 0;
    stbtt_GetFontVMetrics(&g_font, &asc, &desc, &gap);
    float tw = text_width_px(s, px_h);
    float x0 = cx - tw * 0.5f;
    float baseline = cy + ((float)(asc + desc) * 0.5f) * sc;

    /* Pass 1: crisp subtle drop shadow for readability over any scene */
    const float sh_dx = 1.8f, sh_dy = 2.6f;
    for (int pass = 0; pass < 2; pass++) {
        struct qnav_rgb c = (pass == 0) ? COL_SHADOW : col;
        float a_mul = (pass == 0) ? (alpha * 0.72f) : alpha;
        float pen = x0 + ((pass == 0) ? sh_dx : 0.0f);
        float base = baseline + ((pass == 0) ? sh_dy : 0.0f);
        const char *p = s;
        while (*p) {
            int cp = (int)utf8_next(&p);
            int adv = 0, lsb = 0;
            stbtt_GetCodepointHMetrics(&g_font, cp, &adv, &lsb);
            float shift_x = pen - floorf(pen);
            int gx0 = 0, gy0 = 0, gx1 = 0, gy1 = 0;
            stbtt_GetCodepointBitmapBoxSubpixel(&g_font, cp, sc, sc, shift_x, 0.0f,
                                                &gx0, &gy0, &gx1, &gy1);
            int bw = gx1 - gx0, bh = gy1 - gy0;
            if (bw > 0 && bh > 0) {
                unsigned char *bm = stbtt_GetCodepointBitmapSubpixel(
                    &g_font, sc, sc, shift_x, 0.0f, cp, &bw, &bh, &gx0, &gy0);
                if (bm) {
                    int base_x = (int)floorf(pen) + gx0;
                    int base_y = (int)floorf(base + 0.5f) + gy0;
                    for (int iy = 0; iy < bh; iy++) {
                        for (int ix = 0; ix < bw; ix++) {
                            float ga = ((float)bm[iy * bw + ix] / 255.0f) * a_mul;
                            if (ga > 0.01f)
                                blend_px(buf, w, h, base_x + ix, base_y + iy, c, ga);
                        }
                    }
                    stbtt_FreeBitmap(bm, NULL);
                }
            }
            pen += (float)adv * sc;
            if (*p) {
                const char *p2 = p;
                int next_cp = (int)utf8_next(&p2);
                pen += (float)stbtt_GetCodepointKernAdvance(&g_font, cp, next_cp) * sc;
            }
        }
    }
}

static void draw_pill(uint32_t *buf, uint32_t w, uint32_t h,
                      float cx, float cy, float pw, float ph,
                      struct qnav_rgb fill, float fill_a,
                      struct qnav_rgb border, float border_a) {
    float r = ph * 0.5f;
    float hw = pw * 0.5f;
    float hh = ph * 0.5f;
    int x0 = (int)floorf(cx - hw - 2.0f);
    int x1 = (int)ceilf (cx + hw + 2.0f);
    int y0 = (int)floorf(cy - hh - 2.0f);
    int y1 = (int)ceilf (cy + hh + 2.0f);
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float d = sd_round_box((float)x + 0.5f, (float)y + 0.5f, cx, cy, hw, hh, r);
            if (d < 1.2f) {
                float cov = clampf(0.5f - d, 0.0f, 1.0f);
                blend_px(buf, w, h, x, y, fill, fill_a * cov);
                float bd = fabsf(d + 1.0f);
                if (bd < 1.6f)
                    blend_px(buf, w, h, x, y, border, border_a * clampf(1.2f - bd, 0.0f, 1.0f));
            }
        }
    }
}

void qnav_hud_draw_hub(uint32_t *buf, uint32_t w, uint32_t h, const struct qnav_hud_state *st) {
    if (!buf || w < 256 || h < 128 || !st) return;
    qnav_hud_init_font();
    memset(buf, 0, (size_t)w * (size_t)h * 4u);

    int preset = st->preset;
    if (preset < 0) preset = 0;
    if (preset > 4) preset = 4;
    struct qnav_rgb acc = TAB_ACCENTS[preset];
    int pure_van = (preset == 0 && st->tier_idx == 1);

    float cx = (float)w * 0.5f;
    float cy = (float)h * 0.5f;

    /* Main category uppercase title */
    draw_text_centered_shadow(buf, w, h, cx, cy - 30.0f, 58.0f, TAB_TITLES[preset], COL_WHITE, 1.0f);

    /* Accent underline bar */
    draw_pill(buf, w, h, cx, cy + 8.0f, 92.0f, 5.0f, acc, 0.92f, acc, 0.0f);

    /* Tier / Mode + Count subtitle */
    char sub[64];
    if (pure_van) {
        snprintf(sub, sizeof sub, "VANILLA");
    } else if (preset == 0) {
        snprintf(sub, sizeof sub, "QUICK  •  %d", st->marker_count);
    } else if (preset == 1) {
        snprintf(sub, sizeof sub, "%dM  •  %d", st->auto_radius_m > 0 ? st->auto_radius_m : 300, st->marker_count);
    } else {
        int tv = st->tier_counts[st->tier_idx % 3];
        if (tv <= 0) tv = (st->tier_idx == 0) ? 6 : (st->tier_idx == 1) ? 10 : 15;
        snprintf(sub, sizeof sub, "TOP %d  •  %d", tv, st->marker_count);
    }
    draw_text_centered_shadow(buf, w, h, cx, cy + 36.0f, 30.0f, sub, COL_MUTED, 0.96f);

    /* Bottom status pill(s): 360° + optional EV / DROP-OFF */
    const char *b1 = pure_van ? NULL : (st->edge_arrows ? "360 ON" : "360 OFF");
    const char *b2 = (preset == 0 && st->veh_is_ev && !pure_van) ? "EV"
                   : (preset == 4 && st->dropoff_active) ? "DROP-OFF"
                   : NULL;

    if (b1 && b2) {
        float w1 = text_width_px(b1, 22.0f) + 28.0f;
        float w2 = text_width_px(b2, 22.0f) + 28.0f;
        float gap = 10.0f;
        float total = w1 + gap + w2;
        float c1 = cx - total * 0.5f + w1 * 0.5f;
        float c2 = cx + total * 0.5f - w2 * 0.5f;
        struct qnav_rgb c2_col = (preset == 0) ? COL_EV_GREEN : acc;
        draw_pill(buf, w, h, c1, cy + 78.0f, w1, 32.0f,
                  st->edge_arrows ? acc : COL_CHARCOAL, st->edge_arrows ? 0.24f : 0.65f,
                  st->edge_arrows ? acc : COL_MUTED, st->edge_arrows ? 0.85f : 0.45f);
        draw_text_centered_shadow(buf, w, h, c1, cy + 78.0f, 22.0f, b1,
                                  st->edge_arrows ? COL_WHITE : COL_MUTED, 0.98f);
        draw_pill(buf, w, h, c2, cy + 78.0f, w2, 32.0f, c2_col, 0.26f, c2_col, 0.88f);
        draw_text_centered_shadow(buf, w, h, c2, cy + 78.0f, 22.0f, b2,
                                  (preset == 0) ? COL_EV_GREEN : COL_WHITE, 1.0f);
    } else if (b1) {
        float w1 = text_width_px(b1, 22.0f) + 32.0f;
        draw_pill(buf, w, h, cx, cy + 78.0f, w1, 32.0f,
                  st->edge_arrows ? acc : COL_CHARCOAL, st->edge_arrows ? 0.24f : 0.65f,
                  st->edge_arrows ? acc : COL_MUTED, st->edge_arrows ? 0.85f : 0.45f);
        draw_text_centered_shadow(buf, w, h, cx, cy + 78.0f, 22.0f, b1,
                                  st->edge_arrows ? COL_WHITE : COL_MUTED, 0.98f);
    }
}
