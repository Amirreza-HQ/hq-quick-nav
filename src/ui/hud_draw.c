#include "hud_draw.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Sleek Vice City / GTA VI category neon accents */
static const struct hq_rgb TAB_ACCENTS[5] = {
    { 255,  77, 166 }, /* 0: Quick       (Vice Pink — matches native mission markers) */
    {  47, 228, 255 }, /* 1: Auto        (Electric Cyan) */
    {  59, 232, 155 }, /* 2: Utilities   (Emerald Mint) */
    { 255, 184,  77 }, /* 3: Exploration (Warm Gold) */
    { 255,  77,  94 }, /* 4: Robberies   (Crimson Coral) */
};

static const char *TAB_TITLES[5] = {
    "QUICK",
    "AUTO",
    "STORES",
    "EXPLORE",
    "ROBBERIES"
};

int qnav_hud_init_font(void) {
    return hq_font_init();
}

void qnav_hud_tab_accent(int preset, uint8_t *r, uint8_t *g, uint8_t *b) {
    if (preset < 0) preset = 0;
    if (preset > 4) preset = 4;
    if (r) *r = TAB_ACCENTS[preset].r;
    if (g) *g = TAB_ACCENTS[preset].g;
    if (b) *b = TAB_ACCENTS[preset].b;
}

const char *qnav_hud_tab_title(int preset) {
    if (preset < 0) preset = 0;
    if (preset > 4) preset = 4;
    return TAB_TITLES[preset];
}

/* =========================================================================
 * 1) Static 1024x1024 slender translucent smoked-glass 5-wedge wheel
 * ========================================================================= */
void qnav_hud_draw_wheel_base(uint32_t *buf, uint32_t w, uint32_t h) {
    if (!buf || w < 512 || h < 512) return;
    memset(buf, 0, (size_t)w * (size_t)h * 4u);

    float cx = (float)w * 0.5f;
    float cy = (float)h * 0.5f;
    float sc = (float)w / 1024.0f;

    /* Whisper-soft ambient shadow for airy depth without looking heavy */
    hq_draw_radial_glow(buf, w, h, cx, cy, 496.0f * sc, HQ_COL_SHADOW, 0.18f);

    /* 5 slender curved smoked-glass wedges with clean 7.0 deg transparent gaps */
    const float r_in      = 328.0f * sc;
    const float r_out     = 468.0f * sc;
    const float step      = (2.0f * HQ_PI) / 5.0f;
    const float gap_rad   = (7.0f * HQ_PI) / 180.0f;
    const float half_span = (step - gap_rad) * 0.5f;
    const float corner_r  = 18.0f * sc;

    for (int i = 0; i < 5; i++) {
        float ang = -HQ_PI * 0.5f + (float)i * step;
        hq_draw_wedge(buf, w, h, cx, cy, r_in, r_out, ang, half_span, corner_r,
                      HQ_COL_OBSIDIAN, 0.50f,
                      HQ_COL_GLASS_TOP, 0.62f,
                      HQ_COL_ICE, 0.24f, 2.4f * sc);
    }
}

/* =========================================================================
 * 2) Sleek modern SDF vector icons (192x192 tile, white + subtle shadow)
 * ========================================================================= */
static void icon_star(uint32_t *buf, uint32_t w, uint32_t h, int ox, int oy, int sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.5f;
    float r_out = (float)sz * 0.36f;
    float r_in  = (float)sz * 0.125f;
    for (int y = oy; y < oy + sz; y++) {
        for (int x = ox; x < ox + sz; x++) {
            float dx = fabsf((float)x + 0.5f - cx);
            float dy = fabsf((float)y + 0.5f - cy);
            float d1 = hq_sd_triangle(dx, dy, 0.0f, r_out, r_in, r_in, 0.0f, 0.0f);
            float d2 = hq_sd_triangle(dx, dy, r_out, 0.0f, r_in, r_in, 0.0f, 0.0f);
            float d = d1 < d2 ? d1 : d2;
            if (d < 5.5f)
                hq_blend_px(buf, w, h, x, y, HQ_COL_SHADOW, hq_smoothstep(5.5f, 0.3f, d) * 0.42f);
            if (d < 1.2f)
                hq_blend_px(buf, w, h, x, y, HQ_COL_WHITE, hq_clampf(0.5f - d, 0.0f, 1.0f));
        }
    }
}

static void icon_steering(uint32_t *buf, uint32_t w, uint32_t h, int ox, int oy, int sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.5f;
    float r  = (float)sz * 0.31f;
    float th = (float)sz * 0.074f;
    hq_draw_ring(buf, w, h, cx, cy + 2.5f, r, th + 5.0f, HQ_COL_SHADOW, 0.35f);
    hq_draw_thick_line(buf, w, h, cx - r * 0.90f, cy + 2.5f, cx + r * 0.90f, cy + 2.5f, th * 0.44f + 2.2f, HQ_COL_SHADOW, 0.35f);
    hq_draw_thick_line(buf, w, h, cx, cy + 2.5f, cx, cy + r * 0.90f + 2.5f, th * 0.44f + 2.2f, HQ_COL_SHADOW, 0.35f);

    hq_draw_ring(buf, w, h, cx, cy, r, th, HQ_COL_WHITE, 1.0f);
    hq_draw_thick_line(buf, w, h, cx - r * 0.90f, cy - r * 0.03f, cx + r * 0.90f, cy - r * 0.03f, th * 0.38f, HQ_COL_WHITE, 1.0f);
    hq_draw_thick_line(buf, w, h, cx, cy, cx, cy + r * 0.90f, th * 0.38f, HQ_COL_WHITE, 1.0f);
    hq_draw_circle(buf, w, h, cx, cy, (float)sz * 0.105f, HQ_COL_WHITE, 1.0f);
    hq_draw_circle(buf, w, h, cx, cy, (float)sz * 0.042f, HQ_COL_OBSIDIAN, 0.58f);
}

static void icon_store(uint32_t *buf, uint32_t w, uint32_t h, int ox, int oy, int sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.54f;
    float hw = (float)sz * 0.245f;
    float hh = (float)sz * 0.225f;
    float hcx = cx, hcy = cy - hh + 2.0f, hr = (float)sz * 0.125f, hth = (float)sz * 0.052f;
    for (int y = oy; y < oy + sz; y++) {
        for (int x = ox; x < ox + sz; x++) {
            float dx = (float)x + 0.5f - hcx;
            float dy = (float)y + 0.5f - hcy;
            if (dy > 5.0f) continue;
            float d = fabsf(sqrtf(dx * dx + dy * dy) - hr) - hth * 0.5f;
            if (d < 4.5f) hq_blend_px(buf, w, h, x, y, HQ_COL_SHADOW, hq_smoothstep(4.5f, 0.3f, d) * 0.36f);
            if (d < 1.2f) hq_blend_px(buf, w, h, x, y, HQ_COL_WHITE, hq_clampf(0.5f - d, 0.0f, 1.0f));
        }
    }
    for (int y = oy; y < oy + sz; y++) {
        for (int x = ox; x < ox + sz; x++) {
            float d = hq_sd_round_box((float)x + 0.5f, (float)y + 0.5f, cx, cy, hw, hh, (float)sz * 0.072f);
            if (d < 5.5f) hq_blend_px(buf, w, h, x, y, HQ_COL_SHADOW, hq_smoothstep(5.5f, 0.3f, d) * 0.38f);
            if (d < 1.2f) hq_blend_px(buf, w, h, x, y, HQ_COL_WHITE, hq_clampf(0.5f - d, 0.0f, 1.0f));
        }
    }
    hq_draw_circle(buf, w, h, cx - hr, cy - hh * 0.48f, (float)sz * 0.026f, HQ_COL_OBSIDIAN, 0.50f);
    hq_draw_circle(buf, w, h, cx + hr, cy - hh * 0.48f, (float)sz * 0.026f, HQ_COL_OBSIDIAN, 0.50f);
}

static void icon_explore(uint32_t *buf, uint32_t w, uint32_t h, int ox, int oy, int sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.5f;
    float r  = (float)sz * 0.31f;
    float th = (float)sz * 0.062f;
    hq_draw_ring(buf, w, h, cx, cy + 2.5f, r, th + 5.0f, HQ_COL_SHADOW, 0.35f);
    hq_draw_ring(buf, w, h, cx, cy, r, th, HQ_COL_WHITE, 1.0f);
    float nx = (float)sz * 0.165f;
    float ny = (float)sz * 0.195f;
    hq_draw_chevron(buf, w, h,
                    cx + nx, cy - ny,
                    cx - (float)sz * 0.055f, cy - (float)sz * 0.055f,
                    cx + (float)sz * 0.055f, cy + (float)sz * 0.055f,
                    HQ_COL_WHITE, 1.0f, HQ_COL_SHADOW, 0.25f);
    hq_draw_chevron(buf, w, h,
                    cx - nx, cy + ny,
                    cx - (float)sz * 0.055f, cy - (float)sz * 0.055f,
                    cx + (float)sz * 0.055f, cy + (float)sz * 0.055f,
                    HQ_COL_ICE, 0.82f, HQ_COL_SHADOW, 0.25f);
    hq_draw_circle(buf, w, h, cx, cy, (float)sz * 0.044f, HQ_COL_OBSIDIAN, 0.78f);
}

static void icon_diamond(uint32_t *buf, uint32_t w, uint32_t h, int ox, int oy, int sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.52f;
    float tw = (float)sz * 0.185f;
    float mw = (float)sz * 0.34f;
    float ty = cy - (float)sz * 0.23f;
    float my = cy - (float)sz * 0.055f;
    float by = cy + (float)sz * 0.28f;

    hq_draw_chevron(buf, w, h, cx - mw, my + 3.0f, cx + mw, my + 3.0f, cx, by + 5.0f,
                    HQ_COL_SHADOW, 0.36f, HQ_COL_SHADOW, 0.0f);
    hq_draw_chevron(buf, w, h, cx - mw, my, cx + mw, my, cx, by,
                    HQ_COL_WHITE, 1.0f, HQ_COL_SHADOW, 0.22f);
    hq_draw_chevron(buf, w, h, cx - tw, ty, cx + tw, ty, cx - mw, my,
                    HQ_COL_WHITE, 1.0f, HQ_COL_SHADOW, 0.20f);
    hq_draw_chevron(buf, w, h, cx + tw, ty, cx + mw, my, cx - mw, my,
                    HQ_COL_WHITE, 1.0f, HQ_COL_SHADOW, 0.0f);
    hq_draw_thick_line(buf, w, h, cx - mw * 0.89f, my, cx + mw * 0.89f, my, (float)sz * 0.015f, HQ_COL_OBSIDIAN, 0.48f);
    hq_draw_thick_line(buf, w, h, cx - tw * 0.52f, my, cx, by * 0.96f, (float)sz * 0.013f, HQ_COL_OBSIDIAN, 0.36f);
    hq_draw_thick_line(buf, w, h, cx + tw * 0.52f, my, cx, by * 0.96f, (float)sz * 0.013f, HQ_COL_OBSIDIAN, 0.36f);
}

/* =========================================================================
 * 3) Static 1024x1024 atlas:
 *      (  0,   0, 1024, 512): FULL 1024px active 12 o'clock wedge + chevron
 *      (  0, 512,  192, 192): Icon 0 (Quick)
 *      (192, 512,  192, 192): Icon 1 (Auto)
 *      (384, 512,  192, 192): Icon 2 (Stores)
 *      (576, 512,  192, 192): Icon 3 (Explore)
 *      (768, 512,  192, 192): Icon 4 (Robberies)
 *      (  0, 768,  256, 256): Soft radial accent bloom halo
 * ========================================================================= */
void qnav_hud_draw_atlas(uint32_t *buf, uint32_t w, uint32_t h) {
    if (!buf || w < 1024 || h < 1024) return;
    memset(buf, 0, (size_t)w * (size_t)h * 4u);

    /* Top half (0, 0, 1024, 512): razor-sharp native 1024px active wedge (GPU tinted!) */
    {
        float cx = 512.0f, cy = 512.0f;
        float step = (2.0f * HQ_PI) / 5.0f;
        float gap_rad = (7.0f * HQ_PI) / 180.0f;
        float half_span = (step - gap_rad) * 0.5f;
        hq_draw_wedge(buf, w, h, cx, cy, 328.0f, 472.0f, -HQ_PI * 0.5f, half_span, 18.0f,
                      HQ_COL_WHITE, 0.16f,
                      HQ_COL_WHITE, 0.36f,
                      HQ_COL_WHITE, 0.96f, 4.2f);

        /* Sleek refined top pointer chevron floating cleanly above r_out (y=40) */
        hq_draw_chevron(buf, w, h,
                        cx - 16.0f, 10.0f,
                        cx + 16.0f, 10.0f,
                        cx, 30.0f,
                        HQ_COL_WHITE, 1.0f,
                        HQ_COL_SHADOW, 0.30f);
    }

    /* 5 sleek 192x192 icons along row y=512 */
    icon_star    (buf, w, h,   0, 512, 192);
    icon_steering(buf, w, h, 192, 512, 192);
    icon_store   (buf, w, h, 384, 512, 192);
    icon_explore (buf, w, h, 576, 512, 192);
    icon_diamond (buf, w, h, 768, 512, 192);

    /* Bottom-left (0, 768, 256, 256): ultra-smooth radial bloom halo */
    hq_draw_radial_glow(buf, w, h, 128.0f, 768.0f + 128.0f, 124.0f, HQ_COL_WHITE, 0.88f);
}

/* Pre-baked 512x512 smoked-glass hub background cache (cuts per-switch CPU raster >10x!) */
static uint32_t *g_hub_glass_bg = NULL;

static void build_hub_glass_bg(uint32_t *dst, uint32_t w, uint32_t h) {
    memset(dst, 0, (size_t)w * (size_t)h * 4u);
    float cx = (float)w * 0.5f;
    float cy = (float)h * 0.5f;
    float sc = (float)w / 512.0f;

    float disc_r = 238.0f * sc;
    hq_draw_circle(dst, w, h, cx, cy, disc_r + 5.0f * sc, HQ_COL_SHADOW, 0.24f);
    hq_draw_circle(dst, w, h, cx, cy, disc_r, HQ_COL_OBSIDIAN, 0.68f);

    /* Subtle upper specular sheen for sleek frosted glass finish */
    int y0 = (int)floorf(cy - disc_r);
    int y1 = (int)ceilf(cy + disc_r * 0.12f);
    int x0 = (int)floorf(cx - disc_r);
    int x1 = (int)ceilf(cx + disc_r);
    for (int y = y0; y <= y1; y++) {
        float vt = 1.0f - hq_clampf(((float)y - (cy - disc_r)) / (disc_r * 1.12f), 0.0f, 1.0f);
        float ga = vt * vt * 0.10f;
        if (ga < 0.004f) continue;
        for (int x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx;
            float dy = (float)y + 0.5f - cy;
            float d = sqrtf(dx * dx + dy * dy) - (disc_r - 2.0f * sc);
            if (d < 1.0f)
                hq_blend_px(dst, w, h, x, y, HQ_COL_WHITE, ga * hq_clampf(0.5f - d, 0.0f, 1.0f));
        }
    }

    /* Whisper inner hairline */
    hq_draw_ring(dst, w, h, cx, cy, 226.0f * sc, 1.5f * sc, HQ_COL_WHITE, 0.10f);
}

/* =========================================================================
 * 4) Dynamic 512x512 translucent frosted-glass circular center hub
 * ========================================================================= */
void qnav_hud_draw_hub(uint32_t *buf, uint32_t w, uint32_t h, const struct qnav_hud_state *st) {
    if (!buf || w < 256 || h < 256 || !st) return;
    hq_font_init();

    int preset = st->preset;
    if (preset < 0) preset = 0;
    if (preset > 4) preset = 4;
    struct hq_rgb acc = TAB_ACCENTS[preset];
    int pure_van = (preset == 0 && st->tier_idx == 1);

    float cx = (float)w * 0.5f;
    float cy = (float)h * 0.5f;
    float sc = (float)w / 512.0f;

    /* 1) Copy pre-baked smoked-glass disc (<0.2 ms!) or fall back for non-512 test sizes */
    if (w == 512u && h == 512u) {
        if (!g_hub_glass_bg) {
            g_hub_glass_bg = (uint32_t *)malloc(512u * 512u * 4u);
            if (g_hub_glass_bg) build_hub_glass_bg(g_hub_glass_bg, 512u, 512u);
        }
        if (g_hub_glass_bg)
            memcpy(buf, g_hub_glass_bg, 512u * 512u * 4u);
        else
            build_hub_glass_bg(buf, w, h);
    } else {
        build_hub_glass_bg(buf, w, h);
    }

    /* Thin refined category-accent outer ring (only touches ring pixels!) */
    {
        const float r_mid = 236.0f * sc;
        const float ht = 2.0f * sc;
        const float r_lo = r_mid - ht - 1.5f;
        const float r_hi = r_mid + ht + 1.5f;
        const float r_lo2 = r_lo * r_lo;
        const float r_hi2 = r_hi * r_hi;
        int y0 = (int)floorf(cy - r_hi); if (y0 < 0) y0 = 0;
        int y1 = (int)ceilf (cy + r_hi); if (y1 >= (int)h) y1 = (int)h - 1;
        int x0 = (int)floorf(cx - r_hi); if (x0 < 0) x0 = 0;
        int x1 = (int)ceilf (cx + r_hi); if (x1 >= (int)w) x1 = (int)w - 1;
        for (int y = y0; y <= y1; y++) {
            float dy = (float)y + 0.5f - cy;
            float dy2 = dy * dy;
            for (int x = x0; x <= x1; x++) {
                float dx = (float)x + 0.5f - cx;
                float r2 = dx * dx + dy2;
                if (r2 < r_lo2 || r2 > r_hi2) continue;
                float d = fabsf(sqrtf(r2) - r_mid) - ht;
                if (d < 1.2f)
                    hq_blend_px(buf, w, h, x, y, acc, 0.88f * hq_clampf(0.5f - d, 0.0f, 1.0f));
            }
        }
    }

    /* 2) Crisp bold uppercase category title */
    hq_draw_text_fit_centered(buf, w, h, cx, 184.0f * sc, 84.0f * sc, 390.0f * sc,
                              TAB_TITLES[preset], HQ_COL_WHITE, 1.0f, 0.72f);

    /* 3) Slender glowing accent hairline */
    hq_draw_pill(buf, w, h, cx, 238.0f * sc, 100.0f * sc, 4.5f * sc,
                 acc, 0.94f, acc, 0.0f, 0.0f);

    /* 4) Clean mode & marker count subtitle */
    char sub[64];
    if (pure_van) {
        snprintf(sub, sizeof sub, "GAME DEFAULT");
    } else if (preset == 0) {
        snprintf(sub, sizeof sub, "ENHANCED  •  %d", st->marker_count);
    } else if (preset == 1) {
        snprintf(sub, sizeof sub, "%dM  •  %d", st->auto_radius_m > 0 ? st->auto_radius_m : 300, st->marker_count);
    } else {
        int tv = st->tier_counts[st->tier_idx % 3];
        if (tv <= 0) tv = (st->tier_idx == 0) ? 6 : (st->tier_idx == 1) ? 10 : 15;
        snprintf(sub, sizeof sub, "TOP %d  •  %d", tv, st->marker_count);
    }
    hq_draw_text_fit_centered(buf, w, h, cx, 290.0f * sc, 46.0f * sc, 360.0f * sc,
                              sub, HQ_COL_ICE, 0.98f, 0.60f);

    /* 5) Modern frosted glass status capsule(s) */
    const char *b1 = pure_van ? NULL : (st->edge_arrows ? "360° ON" : "360° OFF");
    const char *b2 = (preset == 0 && st->veh_is_ev && !pure_van) ? "EV"
                   : (preset == 1 && st->tier_idx == 0) ? "CARS ON"
                   : (preset == 1 && st->tier_idx != 0) ? "CARS OFF"
                   : (preset == 4 && st->dropoff_active) ? "DROP-OFF"
                   : NULL;
    int b2_active = !((preset == 1 && st->tier_idx != 0));

    float py = 368.0f * sc;
    float ph = 46.0f * sc;
    float fsz = 31.0f * sc;

    if (b1 && b2) {
        float w1 = hq_text_width(b1, fsz) + 34.0f * sc;
        float w2 = hq_text_width(b2, fsz) + 34.0f * sc;
        float gap = 12.0f * sc;
        if (w1 + gap + w2 > 362.0f * sc) {
            fsz = 26.0f * sc;
            w1 = hq_text_width(b1, fsz) + 26.0f * sc;
            w2 = hq_text_width(b2, fsz) + 26.0f * sc;
        }
        float total = w1 + gap + w2;
        float c1 = cx - total * 0.5f + w1 * 0.5f;
        float c2 = cx + total * 0.5f - w2 * 0.5f;
        struct hq_rgb c2_col = (preset == 0) ? HQ_COL_EV_GREEN : acc;

        hq_draw_pill(buf, w, h, c1, py, w1, ph,
                     st->edge_arrows ? acc : HQ_COL_OBSIDIAN, st->edge_arrows ? 0.22f : 0.45f,
                     st->edge_arrows ? acc : HQ_COL_MUTED,    st->edge_arrows ? 0.88f : 0.48f, 2.2f * sc);
        hq_draw_text_centered(buf, w, h, c1, py, fsz, b1,
                              st->edge_arrows ? HQ_COL_WHITE : HQ_COL_MUTED, 1.0f, 0.48f);

        hq_draw_pill(buf, w, h, c2, py, w2, ph,
                     b2_active ? c2_col : HQ_COL_OBSIDIAN, b2_active ? 0.24f : 0.45f,
                     b2_active ? c2_col : HQ_COL_MUTED,    b2_active ? 0.90f : 0.48f, 2.2f * sc);
        hq_draw_text_centered(buf, w, h, c2, py, fsz, b2,
                              !b2_active ? HQ_COL_MUTED : (preset == 0) ? HQ_COL_EV_GREEN : HQ_COL_WHITE,
                              1.0f, 0.48f);
    } else if (b1) {
        float w1 = hq_text_width(b1, fsz) + 46.0f * sc;
        hq_draw_pill(buf, w, h, cx, py, w1, ph,
                     st->edge_arrows ? acc : HQ_COL_OBSIDIAN, st->edge_arrows ? 0.22f : 0.45f,
                     st->edge_arrows ? acc : HQ_COL_MUTED,    st->edge_arrows ? 0.88f : 0.48f, 2.2f * sc);
        hq_draw_text_centered(buf, w, h, cx, py, fsz, b1,
                              st->edge_arrows ? HQ_COL_WHITE : HQ_COL_MUTED, 1.0f, 0.48f);
    }
}
