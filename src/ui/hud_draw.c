#include "hud_draw.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* GTA VI / Vice City category accents matching native HUD palette */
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
 * 1) Static 512x512 5-wedge obsidian glass wheel (rotates smoothly on GPU)
 * ========================================================================= */
void qnav_hud_draw_wheel_base(uint32_t *buf, uint32_t w, uint32_t h) {
    if (!buf || w < 256 || h < 256) return;
    memset(buf, 0, (size_t)w * (size_t)h * 4u);

    float cx = (float)w * 0.5f;
    float cy = (float)h * 0.5f;
    float sc = (float)w / 512.0f;

    /* Soft ambient drop shadow behind the wheel so it pops over bright streets */
    hq_draw_radial_glow(buf, w, h, cx, cy, 250.0f * sc, HQ_COL_SHADOW, 0.34f);

    /* 5 separated curved obsidian-glass wedges with clean 5.5 deg transparent gaps */
    const float r_in      = 148.0f * sc;
    const float r_out     = 236.0f * sc;
    const float step      = (2.0f * HQ_PI) / 5.0f;
    const float gap_rad   = (5.5f * HQ_PI) / 180.0f;
    const float half_span = (step - gap_rad) * 0.5f;
    const float corner_r  = 9.0f * sc;

    for (int i = 0; i < 5; i++) {
        float ang = -HQ_PI * 0.5f + (float)i * step; /* slot 0 centered at 12 o'clock */
        hq_draw_wedge(buf, w, h, cx, cy, r_in, r_out, ang, half_span, corner_r,
                      HQ_COL_OBSIDIAN, 0.84f,
                      HQ_COL_GLASS_TOP, 0.90f,
                      HQ_COL_ICE, 0.34f, 2.4f * sc);
    }

    /* Subtle dark recessed track ring inside the wedge cutout */
    hq_draw_ring(buf, w, h, cx, cy, 138.0f * sc, 2.0f * sc, HQ_COL_SHADOW, 0.40f);
}

/* =========================================================================
 * 2) Bold chunky GTA-style SDF icons (128x128 tile, white + dark halo)
 * ========================================================================= */
static void icon_star(uint32_t *buf, uint32_t w, uint32_t h, int ox, int oy, int sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.5f;
    float r_out = (float)sz * 0.37f;
    float r_in  = (float)sz * 0.135f;
    for (int y = oy; y < oy + sz; y++) {
        for (int x = ox; x < ox + sz; x++) {
            float dx = fabsf((float)x + 0.5f - cx);
            float dy = fabsf((float)y + 0.5f - cy);
            /* Crisp 4-point compass star diamond */
            float d1 = hq_sd_triangle(dx, dy, 0.0f, r_out, r_in, r_in, 0.0f, 0.0f);
            float d2 = hq_sd_triangle(dx, dy, r_out, 0.0f, r_in, r_in, 0.0f, 0.0f);
            float d = d1 < d2 ? d1 : d2;
            if (d < 4.5f) {
                float sa = hq_smoothstep(4.5f, 0.2f, d) * 0.55f;
                hq_blend_px(buf, w, h, x, y, HQ_COL_SHADOW, sa);
            }
            if (d < 1.2f) {
                hq_blend_px(buf, w, h, x, y, HQ_COL_WHITE, hq_clampf(0.5f - d, 0.0f, 1.0f));
            }
        }
    }
    hq_draw_circle(buf, w, h, cx, cy, (float)sz * 0.065f, HQ_COL_SHADOW, 0.25f);
}

static void icon_steering(uint32_t *buf, uint32_t w, uint32_t h, int ox, int oy, int sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.5f;
    float r  = (float)sz * 0.31f;
    float th = (float)sz * 0.088f;
    /* Soft dark shadow pass */
    hq_draw_ring(buf, w, h, cx, cy + 2.0f, r, th + 5.0f, HQ_COL_SHADOW, 0.45f);
    hq_draw_thick_line(buf, w, h, cx - r * 0.92f, cy + 2.0f, cx + r * 0.92f, cy + 2.0f, th * 0.48f + 2.2f, HQ_COL_SHADOW, 0.45f);
    hq_draw_thick_line(buf, w, h, cx, cy + 2.0f, cx, cy + r * 0.92f + 2.0f, th * 0.48f + 2.2f, HQ_COL_SHADOW, 0.45f);
    /* Crisp white steering wheel */
    hq_draw_ring(buf, w, h, cx, cy, r, th, HQ_COL_WHITE, 1.0f);
    hq_draw_thick_line(buf, w, h, cx - r * 0.92f, cy - r * 0.04f, cx + r * 0.92f, cy - r * 0.04f, th * 0.42f, HQ_COL_WHITE, 1.0f);
    hq_draw_thick_line(buf, w, h, cx, cy, cx, cy + r * 0.92f, th * 0.42f, HQ_COL_WHITE, 1.0f);
    hq_draw_circle(buf, w, h, cx, cy, (float)sz * 0.115f, HQ_COL_WHITE, 1.0f);
    hq_draw_circle(buf, w, h, cx, cy, (float)sz * 0.045f, HQ_COL_OBSIDIAN, 0.65f);
}

static void icon_store(uint32_t *buf, uint32_t w, uint32_t h, int ox, int oy, int sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.54f;
    float hw = (float)sz * 0.255f;
    float hh = (float)sz * 0.235f;
    /* Handle arc (upper half circle) */
    float hcx = cx, hcy = cy - hh + 2.0f, hr = (float)sz * 0.135f, hth = (float)sz * 0.058f;
    for (int y = oy; y < oy + sz; y++) {
        for (int x = ox; x < ox + sz; x++) {
            float dx = (float)x + 0.5f - hcx;
            float dy = (float)y + 0.5f - hcy;
            if (dy > 4.0f) continue;
            float d = fabsf(sqrtf(dx * dx + dy * dy) - hr) - hth * 0.5f;
            if (d < 4.0f) hq_blend_px(buf, w, h, x, y, HQ_COL_SHADOW, hq_smoothstep(4.0f, 0.2f, d) * 0.45f);
            if (d < 1.2f) hq_blend_px(buf, w, h, x, y, HQ_COL_WHITE, hq_clampf(0.5f - d, 0.0f, 1.0f));
        }
    }
    /* Solid chunky shopping bag body */
    for (int y = oy; y < oy + sz; y++) {
        for (int x = ox; x < ox + sz; x++) {
            float d = hq_sd_round_box((float)x + 0.5f, (float)y + 0.5f, cx, cy, hw, hh, (float)sz * 0.075f);
            if (d < 4.5f) hq_blend_px(buf, w, h, x, y, HQ_COL_SHADOW, hq_smoothstep(4.5f, 0.2f, d) * 0.48f);
            if (d < 1.2f) hq_blend_px(buf, w, h, x, y, HQ_COL_WHITE, hq_clampf(0.5f - d, 0.0f, 1.0f));
        }
    }
    /* Subtle handle clasp dots */
    hq_draw_circle(buf, w, h, cx - hr, cy - hh * 0.45f, 3.6f, HQ_COL_OBSIDIAN, 0.55f);
    hq_draw_circle(buf, w, h, cx + hr, cy - hh * 0.45f, 3.6f, HQ_COL_OBSIDIAN, 0.55f);
}

static void icon_explore(uint32_t *buf, uint32_t w, uint32_t h, int ox, int oy, int sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.5f;
    float r  = (float)sz * 0.315f;
    float th = (float)sz * 0.070f;
    hq_draw_ring(buf, w, h, cx, cy + 2.0f, r, th + 4.5f, HQ_COL_SHADOW, 0.45f);
    hq_draw_ring(buf, w, h, cx, cy, r, th, HQ_COL_WHITE, 1.0f);
    /* Bold angled compass needle */
    float nx = (float)sz * 0.165f;
    float ny = (float)sz * 0.195f;
    hq_draw_chevron(buf, w, h,
                    cx + nx, cy - ny,
                    cx - (float)sz * 0.06f, cy - (float)sz * 0.06f,
                    cx + (float)sz * 0.06f, cy + (float)sz * 0.06f,
                    HQ_COL_WHITE, 1.0f, HQ_COL_SHADOW, 0.35f);
    hq_draw_chevron(buf, w, h,
                    cx - nx, cy + ny,
                    cx - (float)sz * 0.06f, cy - (float)sz * 0.06f,
                    cx + (float)sz * 0.06f, cy + (float)sz * 0.06f,
                    HQ_COL_ICE, 0.85f, HQ_COL_SHADOW, 0.35f);
    hq_draw_circle(buf, w, h, cx, cy, (float)sz * 0.048f, HQ_COL_OBSIDIAN, 0.85f);
}

static void icon_diamond(uint32_t *buf, uint32_t w, uint32_t h, int ox, int oy, int sz) {
    float cx = (float)ox + (float)sz * 0.5f;
    float cy = (float)oy + (float)sz * 0.52f;
    float tw = (float)sz * 0.19f;
    float mw = (float)sz * 0.35f;
    float ty = cy - (float)sz * 0.24f;
    float my = cy - (float)sz * 0.06f;
    float by = cy + (float)sz * 0.29f;

    /* Shadow behind faceted heist diamond */
    hq_draw_chevron(buf, w, h, cx - mw, my + 2.0f, cx + mw, my + 2.0f, cx, by + 4.0f,
                    HQ_COL_SHADOW, 0.45f, HQ_COL_SHADOW, 0.0f);
    /* Lower triangle */
    hq_draw_chevron(buf, w, h, cx - mw, my, cx + mw, my, cx, by,
                    HQ_COL_WHITE, 1.0f, HQ_COL_SHADOW, 0.30f);
    /* Upper crown (two triangles forming flat-top trapezoid) */
    hq_draw_chevron(buf, w, h, cx - tw, ty, cx + tw, ty, cx - mw, my,
                    HQ_COL_WHITE, 1.0f, HQ_COL_SHADOW, 0.25f);
    hq_draw_chevron(buf, w, h, cx + tw, ty, cx + mw, my, cx - mw, my,
                    HQ_COL_WHITE, 1.0f, HQ_COL_SHADOW, 0.0f);
    /* Clean facet cut lines */
    hq_draw_thick_line(buf, w, h, cx - mw * 0.90f, my, cx + mw * 0.90f, my, 1.9f, HQ_COL_OBSIDIAN, 0.55f);
    hq_draw_thick_line(buf, w, h, cx - tw * 0.55f, my, cx, by * 0.96f, 1.7f, HQ_COL_OBSIDIAN, 0.42f);
    hq_draw_thick_line(buf, w, h, cx + tw * 0.55f, my, cx, by * 0.96f, 1.7f, HQ_COL_OBSIDIAN, 0.42f);
}

/* =========================================================================
 * 3) Static 512x512 atlas:
 *      (  0,   0, 256, 256): Active 12 o'clock wedge highlight + top chevron
 *      (256,   0, 128, 128): Icon 0 (Quick)
 *      (384,   0, 128, 128): Icon 1 (Auto)
 *      (  0, 256, 128, 128): Icon 2 (Stores)
 *      (128, 256, 128, 128): Icon 3 (Explore)
 *      (256, 256, 128, 128): Icon 4 (Robberies)
 *      (384, 256, 128, 128): Center accent bloom halo
 * ========================================================================= */
void qnav_hud_draw_atlas(uint32_t *buf, uint32_t w, uint32_t h) {
    if (!buf || w < 512 || h < 512) return;
    memset(buf, 0, (size_t)w * (size_t)h * 4u);

    /* Tile (0,0,256,256): White active wedge highlight at 12 o'clock (GPU tinted!) */
    {
        float cx = 128.0f, cy = 128.0f;
        float step = (2.0f * HQ_PI) / 5.0f;
        float gap_rad = (5.5f * HQ_PI) / 180.0f;
        float half_span = (step - gap_rad) * 0.5f;
        hq_draw_wedge(buf, w, h, cx, cy, 74.0f, 118.0f, -HQ_PI * 0.5f, half_span, 4.5f,
                      HQ_COL_WHITE, 0.16f,
                      HQ_COL_WHITE, 0.44f,
                      HQ_COL_WHITE, 0.96f, 2.5f);
        /* Crisp downward lock-in pointer chevron at 12 o'clock */
        hq_draw_chevron(buf, w, h,
                        cx - 10.0f, 3.0f,
                        cx + 10.0f, 3.0f,
                        cx, 15.0f,
                        HQ_COL_WHITE, 1.0f,
                        HQ_COL_SHADOW, 0.40f);
    }

    /* 5 bold chunky category icons */
    icon_star    (buf, w, h, 256,   0, 128);
    icon_steering(buf, w, h, 384,   0, 128);
    icon_store   (buf, w, h,   0, 256, 128);
    icon_explore (buf, w, h, 128, 256, 128);
    icon_diamond (buf, w, h, 256, 256, 128);

    /* Tile (384,256,128,128): Smooth soft radial bloom halo (tinted on GPU) */
    hq_draw_radial_glow(buf, w, h, 384.0f + 64.0f, 256.0f + 64.0f, 62.0f, HQ_COL_WHITE, 0.92f);
}

/* =========================================================================
 * 4) Dynamic 512x512 circular center hub disc (uploaded ONLY on state change)
 * ========================================================================= */
void qnav_hud_draw_hub(uint32_t *buf, uint32_t w, uint32_t h, const struct qnav_hud_state *st) {
    if (!buf || w < 256 || h < 256 || !st) return;
    hq_font_init();
    memset(buf, 0, (size_t)w * (size_t)h * 4u);

    int preset = st->preset;
    if (preset < 0) preset = 0;
    if (preset > 4) preset = 4;
    struct hq_rgb acc = TAB_ACCENTS[preset];
    int pure_van = (preset == 0 && st->tier_idx == 1);

    float cx = (float)w * 0.5f;
    float cy = (float)h * 0.5f;
    float sc = (float)w / 512.0f;

    /* 1) Obsidian-glass circular disc with subtle top sheen & bold accent border */
    float disc_r = 240.0f * sc;
    hq_draw_circle(buf, w, h, cx, cy, disc_r + 6.0f * sc, HQ_COL_SHADOW, 0.42f);
    hq_draw_circle(buf, w, h, cx, cy, disc_r, HQ_COL_OBSIDIAN, 0.93f);

    /* Subtle upper gradient lift for rich glass depth */
    {
        int y0 = (int)floorf(cy - disc_r);
        int y1 = (int)ceilf(cy + disc_r * 0.15f);
        int x0 = (int)floorf(cx - disc_r);
        int x1 = (int)ceilf(cx + disc_r);
        for (int y = y0; y <= y1; y++) {
            float vt = 1.0f - hq_clampf(((float)y - (cy - disc_r)) / (disc_r * 1.15f), 0.0f, 1.0f);
            float ga = vt * vt * 0.13f;
            if (ga < 0.004f) continue;
            for (int x = x0; x <= x1; x++) {
                float dx = (float)x + 0.5f - cx;
                float dy = (float)y + 0.5f - cy;
                float d = sqrtf(dx * dx + dy * dy) - (disc_r - 3.0f * sc);
                if (d < 1.0f) {
                    hq_blend_px(buf, w, h, x, y, HQ_COL_WHITE, ga * hq_clampf(0.5f - d, 0.0f, 1.0f));
                }
            }
        }
    }

    /* Bold category-colored outer ring + delicate inner hairline */
    hq_draw_ring(buf, w, h, cx, cy, 236.0f * sc, 7.0f * sc, acc, 0.92f);
    hq_draw_ring(buf, w, h, cx, cy, 224.0f * sc, 2.0f * sc, HQ_COL_WHITE, 0.12f);

    /* 2) Giant bold uppercase category title (effortlessly readable from couch!) */
    hq_draw_text_fit_centered(buf, w, h, cx, 184.0f * sc, 90.0f * sc, 396.0f * sc,
                              TAB_TITLES[preset], HQ_COL_WHITE, 1.0f, 0.85f);

    /* 3) Accent divider bar */
    hq_draw_pill(buf, w, h, cx, 240.0f * sc, 128.0f * sc, 7.0f * sc,
                 acc, 0.96f, acc, 0.0f, 0.0f);

    /* 4) Large crisp mode & marker count subtitle */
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
    hq_draw_text_fit_centered(buf, w, h, cx, 294.0f * sc, 52.0f * sc, 370.0f * sc,
                              sub, HQ_COL_ICE, 0.98f, 0.72f);

    /* 5) Bold high-contrast status pill(s): 360° + optional EV / DROP-OFF */
    const char *b1 = pure_van ? NULL : (st->edge_arrows ? "360° ON" : "360° OFF");
    const char *b2 = (preset == 0 && st->veh_is_ev && !pure_van) ? "EV"
                   : (preset == 4 && st->dropoff_active) ? "DROP-OFF"
                   : NULL;

    float py = 374.0f * sc;
    float ph = 52.0f * sc;
    float fsz = 34.0f * sc;

    if (b1 && b2) {
        float w1 = hq_text_width(b1, fsz) + 38.0f * sc;
        float w2 = hq_text_width(b2, fsz) + 38.0f * sc;
        float gap = 12.0f * sc;
        if (w1 + gap + w2 > 368.0f * sc) {
            fsz = 29.0f * sc;
            w1 = hq_text_width(b1, fsz) + 30.0f * sc;
            w2 = hq_text_width(b2, fsz) + 30.0f * sc;
        }
        float total = w1 + gap + w2;
        float c1 = cx - total * 0.5f + w1 * 0.5f;
        float c2 = cx + total * 0.5f - w2 * 0.5f;
        struct hq_rgb c2_col = (preset == 0) ? HQ_COL_EV_GREEN : acc;

        hq_draw_pill(buf, w, h, c1, py, w1, ph,
                     st->edge_arrows ? acc : HQ_COL_OBSIDIAN, st->edge_arrows ? 0.28f : 0.75f,
                     st->edge_arrows ? acc : HQ_COL_MUTED,    st->edge_arrows ? 0.94f : 0.55f, 2.8f * sc);
        hq_draw_text_centered(buf, w, h, c1, py, fsz, b1,
                              st->edge_arrows ? HQ_COL_WHITE : HQ_COL_MUTED, 1.0f, 0.55f);

        hq_draw_pill(buf, w, h, c2, py, w2, ph,
                     c2_col, 0.30f, c2_col, 0.95f, 2.8f * sc);
        hq_draw_text_centered(buf, w, h, c2, py, fsz, b2,
                              (preset == 0) ? HQ_COL_EV_GREEN : HQ_COL_WHITE, 1.0f, 0.55f);
    } else if (b1) {
        float w1 = hq_text_width(b1, fsz) + 52.0f * sc;
        hq_draw_pill(buf, w, h, cx, py, w1, ph,
                     st->edge_arrows ? acc : HQ_COL_OBSIDIAN, st->edge_arrows ? 0.28f : 0.75f,
                     st->edge_arrows ? acc : HQ_COL_MUTED,    st->edge_arrows ? 0.94f : 0.55f, 2.8f * sc);
        hq_draw_text_centered(buf, w, h, cx, py, fsz, b1,
                              st->edge_arrows ? HQ_COL_WHITE : HQ_COL_MUTED, 1.0f, 0.55f);
    }
}
