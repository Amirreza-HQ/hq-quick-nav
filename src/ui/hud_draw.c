#include "hud_draw.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../third_party/stb_truetype.h"
#include "roboto_ttf.h"

static stbtt_fontinfo g_font;
static int g_font_ready = 0;

struct qnav_rgb {
    uint8_t r, g, b;
};

static const struct qnav_rgb COL_BG_TOP    = {  14,  19,  29 };
static const struct qnav_rgb COL_BG_BOT    = {   9,  12,  20 };
static const struct qnav_rgb COL_WHITE     = { 248, 250, 252 };
static const struct qnav_rgb COL_MUTED     = { 158, 170, 188 };
static const struct qnav_rgb COL_DIM       = { 108, 118, 134 };
static const struct qnav_rgb COL_PILL_BG   = {  28,  35,  48 };
static const struct qnav_rgb COL_EV_GREEN  = {  52, 211, 153 };
static const struct qnav_rgb COL_PS_CROSS  = { 126, 168, 255 };
static const struct qnav_rgb COL_OFF_RED   = { 248, 113, 113 };

static const struct qnav_rgb TAB_ACCENTS[5] = {
    {  90, 215, 255 }, /* Quick + Vanilla: Ice Cyan */
    {  56, 189, 248 }, /* Auto & Transit: Electric Blue */
    { 245, 183,  73 }, /* Utilities: Warm Amber */
    {  74, 222, 128 }, /* Exploration: Emerald */
    { 251, 113, 133 }, /* Robberies: Coral Crimson */
};

static const char *const TAB_SHORT[5] = {
    "QUICK", "AUTO", "UTILITIES", "EXPLORE", "ROBBERIES"
};

static const char *const TAB_FULL[5] = {
    "Quick + Vanilla", "Auto & Transit", "Utilities", "Exploration", "Robberies"
};

int qnav_hud_init_font(void) {
    if (g_font_ready) return 1;
    int off = stbtt_GetFontOffsetForIndex(QNAV_ROBOTO_TTF, 0);
    if (off < 0) return 0;
    if (!stbtt_InitFont(&g_font, QNAV_ROBOTO_TTF, off)) return 0;
    g_font_ready = 1;
    return 1;
}

static inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

static inline struct qnav_rgb lerp_rgb(struct qnav_rgb a, struct qnav_rgb b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    return (struct qnav_rgb){
        (uint8_t)(a.r + (b.r - a.r) * t + 0.5f),
        (uint8_t)(a.g + (b.g - a.g) * t + 0.5f),
        (uint8_t)(a.b + (b.b - a.b) * t + 0.5f),
    };
}

/* Source-over blend into premultiplied RGBA8 (R in low byte, A in high byte). */
static inline void blend_px(uint32_t *buf, uint32_t w, uint32_t h, int x, int y,
                            struct qnav_rgb c, unsigned a) {
    if ((unsigned)x >= w || (unsigned)y >= h || a == 0) return;
    if (a > 255) a = 255;
    uint32_t *p = &buf[(size_t)y * w + (size_t)x];
    uint32_t d = *p;
    unsigned ia = 255u - a;
    unsigned dr =  d        & 0xFFu;
    unsigned dg = (d >>  8) & 0xFFu;
    unsigned db = (d >> 16) & 0xFFu;
    unsigned da = (d >> 24) & 0xFFu;

    unsigned r = (c.r * a + dr * ia + 127u) / 255u;
    unsigned g = (c.g * a + dg * ia + 127u) / 255u;
    unsigned b = (c.b * a + db * ia + 127u) / 255u;
    unsigned o = a + (da * ia + 127u) / 255u;
    if (r > 255u) r = 255u;
    if (g > 255u) g = 255u;
    if (b > 255u) b = 255u;
    if (o > 255u) o = 255u;
    *p = r | (g << 8) | (b << 16) | (o << 24);
}

/* Signed distance to rounded rectangle centered at (cx, cy) with half-size (hw, hh) and radius r. */
static inline float sdf_rrect(float px, float py, float cx, float cy, float hw, float hh, float r) {
    float dx = fabsf(px - cx) - (hw - r);
    float dy = fabsf(py - cy) - (hh - r);
    float qx = (dx > 0.0f) ? dx : 0.0f;
    float qy = (dy > 0.0f) ? dy : 0.0f;
    float inside = fminf(fmaxf(dx, dy), 0.0f);
    return sqrtf(qx * qx + qy * qy) + inside - r;
}

static inline float sdf_segment(float px, float py, float ax, float ay, float bx, float by) {
    float vx = bx - ax, vy = by - ay;
    float wx = px - ax, wy = py - ay;
    float len2 = vx * vx + vy * vy;
    float t = (len2 > 1e-6f) ? clampf((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
    float dx = px - (ax + vx * t);
    float dy = py - (ay + vy * t);
    return sqrtf(dx * dx + dy * dy);
}

static void draw_rrect_fill(uint32_t *buf, uint32_t w, uint32_t h,
                            float x0, float y0, float rw, float rh, float r,
                            struct qnav_rgb c, float alpha) {
    float cx = x0 + rw * 0.5f, cy = y0 + rh * 0.5f;
    float hw = rw * 0.5f, hh = rh * 0.5f;
    int ix0 = (int)floorf(x0 - 1.5f), iy0 = (int)floorf(y0 - 1.5f);
    int ix1 = (int)ceilf(x0 + rw + 1.5f), iy1 = (int)ceilf(y0 + rh + 1.5f);
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > (int)w) ix1 = (int)w;
    if (iy1 > (int)h) iy1 = (int)h;
    for (int y = iy0; y < iy1; y++) {
        for (int x = ix0; x < ix1; x++) {
            float d = sdf_rrect((float)x + 0.5f, (float)y + 0.5f, cx, cy, hw, hh, r);
            float cov = clampf(0.5f - d, 0.0f, 1.0f);
            if (cov > 0.0f)
                blend_px(buf, w, h, x, y, c, (unsigned)(cov * alpha + 0.5f));
        }
    }
}

static void draw_rrect_glass(uint32_t *buf, uint32_t w, uint32_t h,
                             float x0, float y0, float rw, float rh, float r,
                             struct qnav_rgb top_c, struct qnav_rgb bot_c,
                             float fill_a, struct qnav_rgb rim_c, float rim_a) {
    /* Soft drop shadow first */
    float cx = x0 + rw * 0.5f, cy = y0 + rh * 0.5f;
    float hw = rw * 0.5f, hh = rh * 0.5f;
    int sx0 = (int)floorf(x0 - 8.0f), sy0 = (int)floorf(y0 - 6.0f);
    int sx1 = (int)ceilf(x0 + rw + 8.0f), sy1 = (int)ceilf(y0 + rh + 12.0f);
    if (sx0 < 0) sx0 = 0;
    if (sy0 < 0) sy0 = 0;
    if (sx1 > (int)w) sx1 = (int)w;
    if (sy1 > (int)h) sy1 = (int)h;
    for (int y = sy0; y < sy1; y++) {
        for (int x = sx0; x < sx1; x++) {
            float d = sdf_rrect((float)x + 0.5f, (float)y + 0.5f, cx, cy + 3.0f, hw, hh, r);
            if (d > -1.0f && d < 9.0f) {
                float s = clampf(1.0f - (d + 1.0f) / 10.0f, 0.0f, 1.0f);
                blend_px(buf, w, h, x, y, (struct qnav_rgb){ 0, 0, 0 }, (unsigned)(s * s * 115.0f));
            }
        }
    }

    int ix0 = (int)floorf(x0 - 1.5f), iy0 = (int)floorf(y0 - 1.5f);
    int ix1 = (int)ceilf(x0 + rw + 1.5f), iy1 = (int)ceilf(y0 + rh + 1.5f);
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > (int)w) ix1 = (int)w;
    if (iy1 > (int)h) iy1 = (int)h;
    for (int y = iy0; y < iy1; y++) {
        float t = clampf(((float)y - y0) / rh, 0.0f, 1.0f);
        struct qnav_rgb col = lerp_rgb(top_c, bot_c, t);
        for (int x = ix0; x < ix1; x++) {
            float d = sdf_rrect((float)x + 0.5f, (float)y + 0.5f, cx, cy, hw, hh, r);
            float cov = clampf(0.5f - d, 0.0f, 1.0f);
            if (cov > 0.0f)
                blend_px(buf, w, h, x, y, col, (unsigned)(cov * fill_a + 0.5f));
            /* Crisp 1.3px rim border */
            float bd = fabsf(d + 0.65f);
            float bcov = clampf(0.95f - bd, 0.0f, 1.0f);
            if (bcov > 0.0f) {
                float top_boost = (t < 0.25f) ? 1.35f : 0.85f;
                blend_px(buf, w, h, x, y, rim_c, (unsigned)(bcov * rim_a * top_boost + 0.5f));
            }
        }
    }
}

static void draw_rrect_stroke(uint32_t *buf, uint32_t w, uint32_t h,
                              float x0, float y0, float rw, float rh, float r, float thick,
                              struct qnav_rgb c, float alpha) {
    float cx = x0 + rw * 0.5f, cy = y0 + rh * 0.5f;
    float hw = rw * 0.5f, hh = rh * 0.5f;
    int ix0 = (int)floorf(x0 - thick - 1.5f), iy0 = (int)floorf(y0 - thick - 1.5f);
    int ix1 = (int)ceilf(x0 + rw + thick + 1.5f), iy1 = (int)ceilf(y0 + rh + thick + 1.5f);
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > (int)w) ix1 = (int)w;
    if (iy1 > (int)h) iy1 = (int)h;
    for (int y = iy0; y < iy1; y++) {
        for (int x = ix0; x < ix1; x++) {
            float d = fabsf(sdf_rrect((float)x + 0.5f, (float)y + 0.5f, cx, cy, hw, hh, r) + thick * 0.5f);
            float cov = clampf(thick * 0.5f + 0.5f - d, 0.0f, 1.0f);
            if (cov > 0.0f)
                blend_px(buf, w, h, x, y, c, (unsigned)(cov * alpha + 0.5f));
        }
    }
}

static void draw_circle_fill(uint32_t *buf, uint32_t w, uint32_t h,
                             float cx, float cy, float r, struct qnav_rgb c, float alpha) {
    int ix0 = (int)floorf(cx - r - 1.5f), iy0 = (int)floorf(cy - r - 1.5f);
    int ix1 = (int)ceilf(cx + r + 1.5f), iy1 = (int)ceilf(cy + r + 1.5f);
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > (int)w) ix1 = (int)w;
    if (iy1 > (int)h) iy1 = (int)h;
    for (int y = iy0; y < iy1; y++) {
        for (int x = ix0; x < ix1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy;
            float cov = clampf(r + 0.5f - sqrtf(dx * dx + dy * dy), 0.0f, 1.0f);
            if (cov > 0.0f)
                blend_px(buf, w, h, x, y, c, (unsigned)(cov * alpha + 0.5f));
        }
    }
}

static void draw_line(uint32_t *buf, uint32_t w, uint32_t h,
                      float ax, float ay, float bx, float by, float thick,
                      struct qnav_rgb c, float alpha) {
    float pad = thick + 1.5f;
    int ix0 = (int)floorf(fminf(ax, bx) - pad), iy0 = (int)floorf(fminf(ay, by) - pad);
    int ix1 = (int)ceilf(fmaxf(ax, bx) + pad), iy1 = (int)ceilf(fmaxf(ay, by) + pad);
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > (int)w) ix1 = (int)w;
    if (iy1 > (int)h) iy1 = (int)h;
    for (int y = iy0; y < iy1; y++) {
        for (int x = ix0; x < ix1; x++) {
            float d = sdf_segment((float)x + 0.5f, (float)y + 0.5f, ax, ay, bx, by);
            float cov = clampf(thick * 0.5f + 0.5f - d, 0.0f, 1.0f);
            if (cov > 0.0f)
                blend_px(buf, w, h, x, y, c, (unsigned)(cov * alpha + 0.5f));
        }
    }
}

static void draw_hline(uint32_t *buf, uint32_t w, uint32_t h,
                       int x0, int x1, int y, struct qnav_rgb c, unsigned alpha) {
    if (y < 0 || y >= (int)h) return;
    if (x0 < 0) x0 = 0;
    if (x1 > (int)w) x1 = (int)w;
    for (int x = x0; x < x1; x++)
        blend_px(buf, w, h, x, y, c, alpha);
}

/* Measure UTF-8 ASCII text width using Roboto-Medium. */
static float text_width(const char *s, float px_h) {
    if (!g_font_ready || !s || !s[0]) return 0.0f;
    float scale = stbtt_ScaleForPixelHeight(&g_font, px_h);
    float x = 0.0f;
    int prev = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        int cp = *p;
        if (cp >= 0x80) continue; /* skip non-ASCII */
        if (prev) x += (float)stbtt_GetCodepointKernAdvance(&g_font, prev, cp) * scale;
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&g_font, cp, &adv, &lsb);
        x += (float)adv * scale;
        prev = cp;
    }
    return x;
}

/* Draw ASCII text with baseline centered vertically around cy. Returns pen x end. */
static float draw_text(uint32_t *buf, uint32_t w, uint32_t h,
                       float x, float cy, float px_h, const char *s,
                       struct qnav_rgb c, float alpha) {
    if (!g_font_ready || !s || !s[0] || alpha <= 0.0f) return x;
    float scale = stbtt_ScaleForPixelHeight(&g_font, px_h);
    int ascent = 0, descent = 0, linegap = 0;
    stbtt_GetFontVMetrics(&g_font, &ascent, &descent, &linegap);
    float baseline = cy + ((float)ascent + (float)descent) * 0.5f * scale;
    int prev = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        int cp = *p;
        if (cp >= 0x80) continue;
        if (prev) x += (float)stbtt_GetCodepointKernAdvance(&g_font, prev, cp) * scale;
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&g_font, cp, &adv, &lsb);
        int x0, y0, x1, y1;
        stbtt_GetCodepointBitmapBoxSubpixel(&g_font, scale, scale, x - floorf(x), 0.0f, cp, &x0, &y0, &x1, &y1);
        int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0 && gw <= 128 && gh <= 128) {
            unsigned char gbmp[128 * 128];
            stbtt_MakeCodepointBitmapSubpixel(&g_font, gbmp, gw, gh, gw, scale, scale, x - floorf(x), 0.0f, cp);
            int dx0 = (int)floorf(x) + x0;
            int dy0 = (int)floorf(baseline + 0.5f) + y0;
            for (int gy = 0; gy < gh; gy++) {
                for (int gx = 0; gx < gw; gx++) {
                    unsigned ga = gbmp[gy * gw + gx];
                    if (ga) {
                        blend_px(buf, w, h, dx0 + gx, dy0 + gy, c,
                                 (unsigned)((float)ga * alpha / 255.0f + 0.5f));
                    }
                }
            }
        }
        x += (float)adv * scale;
        prev = cp;
    }
    return x;
}

static void draw_text_centered(uint32_t *buf, uint32_t w, uint32_t h,
                               float cx, float cy, float px_h, const char *s,
                               struct qnav_rgb c, float alpha) {
    float tw = text_width(s, px_h);
    draw_text(buf, w, h, cx - tw * 0.5f, cy, px_h, s, c, alpha);
}

/* Crisp anti-aliased category icons (centered at cx, cy, ~18px span). */
static void draw_tab_icon(uint32_t *buf, uint32_t w, uint32_t h,
                          int tab, float cx, float cy, struct qnav_rgb c, float alpha) {
    switch (tab) {
        case 0: /* Lightning bolt (Quick) */
            draw_line(buf, w, h, cx + 2.0f, cy - 8.5f, cx - 5.0f, cy + 0.8f, 2.5f, c, alpha);
            draw_line(buf, w, h, cx - 5.0f, cy + 0.8f, cx + 1.0f, cy + 0.8f, 2.5f, c, alpha);
            draw_line(buf, w, h, cx + 1.0f, cy + 0.8f, cx - 2.5f, cy + 8.5f, 2.5f, c, alpha);
            draw_line(buf, w, h, cx + 2.0f, cy - 8.5f, cx + 0.5f, cy - 0.5f, 1.8f, c, alpha * 0.85f);
            break;
        case 1: /* Wrench / Car tuning (Auto) */
            draw_line(buf, w, h, cx - 6.0f, cy + 6.0f, cx + 3.0f, cy - 3.0f, 3.0f, c, alpha);
            draw_circle_fill(buf, w, h, cx + 4.5f, cy - 4.5f, 4.4f, c, alpha);
            draw_circle_fill(buf, w, h, cx + 6.2f, cy - 6.2f, 2.3f, COL_BG_TOP, alpha * 0.9f);
            draw_circle_fill(buf, w, h, cx - 6.0f, cy + 6.0f, 2.2f, c, alpha);
            break;
        case 2: /* Shopping bag (Utilities) */
            draw_rrect_stroke(buf, w, h, cx - 6.8f, cy - 2.5f, 13.6f, 11.0f, 2.2f, 2.0f, c, alpha);
            draw_line(buf, w, h, cx - 3.3f, cy - 2.5f, cx - 3.3f, cy - 6.5f, 1.9f, c, alpha);
            draw_line(buf, w, h, cx + 3.3f, cy - 2.5f, cx + 3.3f, cy - 6.5f, 1.9f, c, alpha);
            draw_line(buf, w, h, cx - 3.3f, cy - 6.5f, cx + 3.3f, cy - 6.5f, 1.9f, c, alpha);
            break;
        case 3: /* Compass diamond (Exploration) */
            draw_circle_fill(buf, w, h, cx, cy, 8.2f, c, alpha * 0.22f);
            draw_rrect_stroke(buf, w, h, cx - 7.8f, cy - 7.8f, 15.6f, 15.6f, 7.8f, 1.7f, c, alpha);
            draw_line(buf, w, h, cx - 3.5f, cy + 3.5f, cx + 4.0f, cy - 4.0f, 2.2f, c, alpha);
            draw_circle_fill(buf, w, h, cx, cy, 2.0f, COL_WHITE, alpha);
            break;
        case 4: /* Crosshair / heist target (Robberies) */
            draw_rrect_stroke(buf, w, h, cx - 7.2f, cy - 7.2f, 14.4f, 14.4f, 7.2f, 1.8f, c, alpha);
            draw_line(buf, w, h, cx, cy - 9.0f, cx, cy - 4.0f, 1.8f, c, alpha);
            draw_line(buf, w, h, cx, cy + 4.0f, cx, cy + 9.0f, 1.8f, c, alpha);
            draw_line(buf, w, h, cx - 9.0f, cy, cx - 4.0f, cy, 1.8f, c, alpha);
            draw_line(buf, w, h, cx + 4.0f, cy, cx + 9.0f, cy, 1.8f, c, alpha);
            draw_circle_fill(buf, w, h, cx, cy, 2.2f, c, alpha);
            break;
    }
}

/* Vector PS5 DualSense button glyphs. */
static void draw_glyph_shoulder(uint32_t *buf, uint32_t w, uint32_t h,
                                float x0, float y0, float rw, float rh, const char *lbl,
                                struct qnav_rgb bg, struct qnav_rgb fg) {
    draw_rrect_fill(buf, w, h, x0, y0, rw, rh, 6.0f, bg, 235.0f);
    draw_rrect_stroke(buf, w, h, x0, y0, rw, rh, 6.0f, 1.2f, COL_WHITE, 120.0f);
    draw_text_centered(buf, w, h, x0 + rw * 0.5f, y0 + rh * 0.5f, 15.0f, lbl, fg, 250.0f);
}

static void draw_glyph_cross(uint32_t *buf, uint32_t w, uint32_t h, float cx, float cy, float r) {
    draw_circle_fill(buf, w, h, cx, cy, r, (struct qnav_rgb){ 24, 30, 42 }, 240.0f);
    draw_rrect_stroke(buf, w, h, cx - r, cy - r, r * 2.0f, r * 2.0f, r, 1.5f, COL_PS_CROSS, 215.0f);
    float o = r * 0.44f;
    draw_line(buf, w, h, cx - o, cy - o, cx + o, cy + o, 2.2f, COL_PS_CROSS, 255.0f);
    draw_line(buf, w, h, cx + o, cy - o, cx - o, cy + o, 2.2f, COL_PS_CROSS, 255.0f);
}

static void draw_glyph_touchpad(uint32_t *buf, uint32_t w, uint32_t h, float x0, float y0, float rw, float rh) {
    draw_rrect_fill(buf, w, h, x0, y0, rw, rh, 5.0f, (struct qnav_rgb){ 24, 30, 42 }, 240.0f);
    draw_rrect_stroke(buf, w, h, x0, y0, rw, rh, 5.0f, 1.5f, COL_WHITE, 210.0f);
    /* Subtle PlayStation DualSense touchpad micro-dot grid */
    float cx = x0 + rw * 0.5f, cy = y0 + rh * 0.5f;
    for (int gy = -1; gy <= 1; gy++) {
        for (int gx = -2; gx <= 2; gx++) {
            draw_circle_fill(buf, w, h, cx + (float)gx * 4.5f, cy + (float)gy * 4.0f,
                             0.9f, COL_MUTED, 145.0f);
        }
    }
}

void qnav_hud_draw_bar(uint32_t *buf, uint32_t w, uint32_t h, const struct qnav_hud_state *st) {
    if (!buf || w < 256 || h < 64 || !st) return;
    qnav_hud_init_font();
    memset(buf, 0, (size_t)w * (size_t)h * 4u);

    int preset = st->preset;
    if (preset < 0) preset = 0;
    if (preset > 4) preset = 4;
    float anim_pos = clampf(st->anim_tab_pos, 0.0f, 4.0f);
    int pure_van = (preset == 0 && st->tier_idx == 1);

    /* Smoothly interpolate active accent color across tabs during slide animation. */
    int i0 = (int)floorf(anim_pos);
    int i1 = (i0 < 4) ? i0 + 1 : 4;
    float frac = anim_pos - (float)i0;
    struct qnav_rgb accent = lerp_rgb(TAB_ACCENTS[i0], TAB_ACCENTS[i1], frac);
    if (preset == 0 && st->veh_is_ev && !pure_van)
        accent = lerp_rgb(accent, COL_EV_GREEN, 0.72f);

    /* Main obsidian glass card (1024x128 canvas) */
    const float cx0 = 8.0f, cy0 = 8.0f, cw = (float)w - 16.0f, ch = (float)h - 20.0f;
    draw_rrect_glass(buf, w, h, cx0, cy0, cw, ch, 18.0f,
                     COL_BG_TOP, COL_BG_BOT, 224.0f, COL_WHITE, 46.0f);

    /* Subtle top accent shimmer line */
    draw_hline(buf, w, h, (int)cx0 + 28, (int)(cx0 + cw) - 28, (int)cy0 + 1, accent, 185);
    draw_hline(buf, w, h, (int)cx0 + 52, (int)(cx0 + cw) - 52, (int)cy0 + 2, accent, 80);

    /* Shoulder button badges flanking the 5-tab bar */
    draw_glyph_shoulder(buf, w, h, 22.0f, 26.0f, 44.0f, 28.0f, "L2", COL_PILL_BG, COL_WHITE);
    draw_glyph_shoulder(buf, w, h, (float)w - 66.0f, 26.0f, 44.0f, 28.0f, "R2", COL_PILL_BG, COL_WHITE);

    /* 5 evenly spaced tab slots */
    const float tabs_x0 = 78.0f;
    const float tabs_w  = (float)w - 156.0f; /* 868 px => 173.6 px per tab */
    const float slot_w  = tabs_w / 5.0f;
    const float tab_y0  = 18.0f;
    const float tab_h   = 44.0f;

    /* Sliding active highlight capsule */
    float hx = tabs_x0 + anim_pos * slot_w + 3.0f;
    float hw = slot_w - 6.0f;
    draw_rrect_fill(buf, w, h, hx, tab_y0, hw, tab_h, 12.0f, accent, 48.0f);
    draw_rrect_stroke(buf, w, h, hx, tab_y0, hw, tab_h, 12.0f, 1.5f, accent, 200.0f);
    /* Glowing bottom pill indicator inside active slot */
    draw_rrect_fill(buf, w, h, hx + 26.0f, tab_y0 + tab_h - 4.0f, hw - 52.0f, 3.0f, 1.5f, accent, 240.0f);

    for (int i = 0; i < 5; i++) {
        float sx = tabs_x0 + (float)i * slot_w;
        float dist = fabsf((float)i - anim_pos);
        float sel = clampf(1.0f - dist, 0.0f, 1.0f);
        struct qnav_rgb icon_c = lerp_rgb(COL_DIM, TAB_ACCENTS[i], sel);
        if (i == 0 && st->veh_is_ev && sel > 0.2f && !pure_van)
            icon_c = lerp_rgb(icon_c, COL_EV_GREEN, sel);
        struct qnav_rgb txt_c = lerp_rgb(COL_MUTED, COL_WHITE, sel);
        float alpha = 155.0f + 100.0f * sel;

        const char *lbl = TAB_SHORT[i];
        float tw = text_width(lbl, 17.0f);
        float group_w = 22.0f + 8.0f + tw;
        float gx = sx + (slot_w - group_w) * 0.5f;
        float gcy = tab_y0 + tab_h * 0.5f;
        draw_tab_icon(buf, w, h, i, gx + 10.0f, gcy, icon_c, alpha);
        draw_text(buf, w, h, gx + 28.0f, gcy, 17.0f, lbl, txt_c, alpha);
    }

    /* Subtle divider between Tab Row and Status/Tier Strip */
    draw_hline(buf, w, h, 24, (int)w - 24, 70, COL_WHITE, 26);

    /* Row 2 (y=72..114): Status + live count on left, Tier segmented pill + 360 badge on right */
    const float r2_cy = 93.0f;
    float lx = 26.0f;

    /* Small accent dot */
    draw_circle_fill(buf, w, h, lx + 4.0f, r2_cy, 4.0f, accent, 240.0f);
    lx += 16.0f;
    lx = draw_text(buf, w, h, lx, r2_cy, 20.0f, TAB_FULL[preset], COL_WHITE, 250.0f);
    lx += 14.0f;

    /* Count / status pill */
    char count_buf[32];
    if (pure_van)
        snprintf(count_buf, sizeof count_buf, "Default HUD");
    else
        snprintf(count_buf, sizeof count_buf, "%d markers", st->marker_count);
    float ctw = text_width(count_buf, 15.0f);
    draw_rrect_fill(buf, w, h, lx, r2_cy - 12.0f, ctw + 20.0f, 24.0f, 12.0f, accent, 38.0f);
    draw_rrect_stroke(buf, w, h, lx, r2_cy - 12.0f, ctw + 20.0f, 24.0f, 12.0f, 1.0f, accent, 120.0f);
    draw_text_centered(buf, w, h, lx + (ctw + 20.0f) * 0.5f, r2_cy, 15.0f, count_buf, COL_WHITE, 235.0f);
    lx += ctw + 30.0f;

    /* Smart EV badge when on Quick tab with electric vehicle */
    if (preset == 0 && st->veh_is_ev && !pure_van) {
        float evw = text_width("EV", 14.0f) + 18.0f;
        draw_rrect_fill(buf, w, h, lx, r2_cy - 11.0f, evw, 22.0f, 11.0f, COL_EV_GREEN, 58.0f);
        draw_rrect_stroke(buf, w, h, lx, r2_cy - 11.0f, evw, 22.0f, 11.0f, 1.0f, COL_EV_GREEN, 200.0f);
        draw_text_centered(buf, w, h, lx + evw * 0.5f, r2_cy, 14.0f, "EV", COL_EV_GREEN, 255.0f);
        lx += evw + 10.0f;
    }

    /* Drop-off active badge on Robberies tab when Moses 40-min timer is live */
    if (preset == 4 && st->dropoff_active) {
        const char *dt = "DROP-OFF";
        float dw = text_width(dt, 13.0f) + 18.0f;
        draw_rrect_fill(buf, w, h, lx, r2_cy - 11.0f, dw, 22.0f, 11.0f, TAB_ACCENTS[4], 55.0f);
        draw_rrect_stroke(buf, w, h, lx, r2_cy - 11.0f, dw, 22.0f, 11.0f, 1.0f, TAB_ACCENTS[4], 190.0f);
        draw_text_centered(buf, w, h, lx + dw * 0.5f, r2_cy, 13.0f, dt, COL_WHITE, 245.0f);
    }

    /* Right side: 360 badge + segmented tier selector */
    float rx = (float)w - 26.0f;
    if (!pure_van) {
        const char *e_lbl = st->edge_arrows ? "360 ON" : "360 OFF";
        float ew = text_width(e_lbl, 14.0f) + 22.0f;
        rx -= ew;
        struct qnav_rgb ec = st->edge_arrows ? accent : COL_DIM;
        draw_rrect_fill(buf, w, h, rx, r2_cy - 12.0f, ew, 24.0f, 12.0f, ec, st->edge_arrows ? 44.0f : 26.0f);
        draw_rrect_stroke(buf, w, h, rx, r2_cy - 12.0f, ew, 24.0f, 12.0f, 1.0f, ec, st->edge_arrows ? 185.0f : 80.0f);
        draw_text_centered(buf, w, h, rx + ew * 0.5f, r2_cy, 14.0f, e_lbl,
                           st->edge_arrows ? COL_WHITE : COL_MUTED, 240.0f);
        rx -= 12.0f;
    }

    if (preset == 0) {
        /* Quick | Vanilla segmented toggle */
        const char *seg[2] = { "Quick", "Vanilla" };
        float sw[2] = { 66.0f, 70.0f };
        float tot = sw[0] + sw[1] + 6.0f;
        rx -= tot;
        draw_rrect_fill(buf, w, h, rx, r2_cy - 13.0f, tot, 26.0f, 13.0f, COL_PILL_BG, 210.0f);
        float px = rx + 3.0f;
        for (int s = 0; s < 2; s++) {
            int on = (st->tier_idx == s);
            if (on)
                draw_rrect_fill(buf, w, h, px, r2_cy - 10.0f, sw[s], 20.0f, 10.0f, accent, 80.0f);
            draw_text_centered(buf, w, h, px + sw[s] * 0.5f, r2_cy, 14.0f, seg[s],
                               on ? COL_WHITE : COL_MUTED, on ? 255.0f : 180.0f);
            px += sw[s];
        }
    } else if (preset == 1) {
        char abuf[40];
        snprintf(abuf, sizeof abuf, "Closest + %dm", st->auto_radius_m > 0 ? st->auto_radius_m : 300);
        float aw = text_width(abuf, 14.0f) + 22.0f;
        rx -= aw;
        draw_rrect_fill(buf, w, h, rx, r2_cy - 12.0f, aw, 24.0f, 12.0f, COL_PILL_BG, 210.0f);
        draw_text_centered(buf, w, h, rx + aw * 0.5f, r2_cy, 14.0f, abuf, COL_MUTED, 235.0f);
    } else {
        /* 6 | 10 | 15 segmented pill */
        char tlbl[3][16];
        for (int t = 0; t < 3; t++) {
            int v = st->tier_counts[t] > 0 ? st->tier_counts[t] : (t == 0 ? 6 : t == 1 ? 10 : 15);
            snprintf(tlbl[t], sizeof tlbl[t], "Top %d", v);
        }
        float sw = 62.0f;
        float tot = sw * 3.0f + 6.0f;
        rx -= tot;
        draw_rrect_fill(buf, w, h, rx, r2_cy - 13.0f, tot, 26.0f, 13.0f, COL_PILL_BG, 210.0f);
        for (int t = 0; t < 3; t++) {
            float sx = rx + 3.0f + (float)t * sw;
            int on = (st->tier_idx == t);
            if (on)
                draw_rrect_fill(buf, w, h, sx, r2_cy - 10.0f, sw, 20.0f, 10.0f, accent, 80.0f);
            draw_text_centered(buf, w, h, sx + sw * 0.5f, r2_cy, 14.0f, tlbl[t],
                               on ? COL_WHITE : COL_MUTED, on ? 255.0f : 180.0f);
        }
    }
}

void qnav_hud_draw_prompts(uint32_t *buf, uint32_t w, uint32_t h, const struct qnav_hud_state *st) {
    if (!buf || w < 256 || h < 40 || !st) return;
    qnav_hud_init_font();
    memset(buf, 0, (size_t)w * (size_t)h * 4u);
    if (!st->show_prompts) return;

    int preset = st->preset;
    if (preset < 0) preset = 0;
    if (preset > 4) preset = 4;
    int pure_van = (preset == 0 && st->tier_idx == 1);
    int has_tiers = (preset != 1);

    /* Measure total width dynamically so the glass pill hugs content tightly. */
    char tier_lbl[32];
    if (preset == 0) {
        snprintf(tier_lbl, sizeof tier_lbl, "%s", pure_van ? "Quick Mode" : "Vanilla HUD");
    } else {
        int next_t = (st->tier_idx + 1) % 3;
        int nv = st->tier_counts[next_t] > 0 ? st->tier_counts[next_t] : (next_t == 0 ? 6 : next_t == 1 ? 10 : 15);
        snprintf(tier_lbl, sizeof tier_lbl, "Top %d", nv);
    }
    const char *edge_lbl = st->edge_arrows ? "360 Off" : "360 On";

    float content_w = 0.0f;
    /* Item 1: [L2][R2] Filter */
    content_w += 38.0f + 4.0f + 38.0f + 8.0f + text_width("Filter", 18.0f);
    if (has_tiers)
        content_w += 24.0f + 26.0f + 8.0f + text_width(tier_lbl, 18.0f);
    if (!pure_van)
        content_w += 24.0f + 40.0f + 8.0f + text_width(edge_lbl, 18.0f);

    float pill_w = content_w + 38.0f;
    if (pill_w > (float)w - 16.0f) pill_w = (float)w - 16.0f;
    float pill_h = 46.0f;
    float x0 = 6.0f;
    float y0 = ((float)h - pill_h) * 0.5f;
    float cy = y0 + pill_h * 0.5f;

    draw_rrect_glass(buf, w, h, x0, y0, pill_w, pill_h, 23.0f,
                     COL_BG_TOP, COL_BG_BOT, 220.0f, COL_WHITE, 46.0f);

    float x = x0 + 18.0f;
    /* [L2][R2] Filter */
    draw_glyph_shoulder(buf, w, h, x, cy - 12.0f, 36.0f, 24.0f, "L2", COL_PILL_BG, COL_WHITE);
    x += 40.0f;
    draw_glyph_shoulder(buf, w, h, x, cy - 12.0f, 36.0f, 24.0f, "R2", COL_PILL_BG, COL_WHITE);
    x += 44.0f;
    x = draw_text(buf, w, h, x, cy, 18.0f, "Filter", COL_WHITE, 250.0f);

    /* [X] Tier toggle */
    if (has_tiers) {
        x += 24.0f;
        draw_glyph_cross(buf, w, h, x + 12.0f, cy, 12.0f);
        x += 32.0f;
        x = draw_text(buf, w, h, x, cy, 18.0f, tier_lbl, COL_WHITE, 250.0f);
    }

    /* [Touchpad] 360 arrows */
    if (!pure_van) {
        x += 24.0f;
        draw_glyph_touchpad(buf, w, h, x, cy - 11.0f, 38.0f, 22.0f);
        x += 46.0f;
        draw_text(buf, w, h, x, cy, 18.0f, edge_lbl, COL_WHITE, 250.0f);
    }
}
