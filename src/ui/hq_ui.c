#include "hq_ui.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../third_party/stb_truetype.h"
#include "roboto_ttf.h"

static stbtt_fontinfo g_hq_font;
static int g_hq_font_ready = 0;

int hq_font_init(void) {
    if (g_hq_font_ready) return 1;
    if (stbtt_InitFont(&g_hq_font, QNAV_ROBOTO_TTF,
                       stbtt_GetFontOffsetForIndex(QNAV_ROBOTO_TTF, 0))) {
        g_hq_font_ready = 1;
        return 1;
    }
    return 0;
}

void hq_blend_px(uint32_t *buf, uint32_t w, uint32_t h,
                 int x, int y, struct hq_rgb c, float alpha) {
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

    uint32_t oa  = sa + (da * ia + 127u) / 255u;
    uint32_t or_ = sr + (dr * ia + 127u) / 255u;
    uint32_t og  = sg + (dg * ia + 127u) / 255u;
    uint32_t ob  = sb + (db * ia + 127u) / 255u;
    if (oa > 255u) oa = 255u;
    if (or_ > oa) or_ = oa;
    if (og > oa) og = oa;
    if (ob > oa) ob = oa;

    buf[(size_t)y * w + (size_t)x] = or_ | (og << 8) | (ob << 16) | (oa << 24);
}

float hq_sd_segment(float px, float py, float ax, float ay, float bx, float by) {
    float pax = px - ax, pay = py - ay;
    float bax = bx - ax, bay = by - ay;
    float denom = bax * bax + bay * bay;
    float t = (denom > 1e-6f) ? hq_clampf((pax * bax + pay * bay) / denom, 0.0f, 1.0f) : 0.0f;
    float dx = pax - bax * t;
    float dy = pay - bay * t;
    return sqrtf(dx * dx + dy * dy);
}

float hq_sd_round_box(float px, float py, float cx, float cy,
                      float hw, float hh, float r) {
    float dx = fabsf(px - cx) - (hw - r);
    float dy = fabsf(py - cy) - (hh - r);
    float ox = dx > 0.0f ? dx : 0.0f;
    float oy = dy > 0.0f ? dy : 0.0f;
    float outside = sqrtf(ox * ox + oy * oy);
    float inside = (dx > dy ? dx : dy);
    if (inside > 0.0f) inside = 0.0f;
    return outside + inside - r;
}

/* Analytic SDF for a curved annular wedge with crisp rounded corners.
 * Exact angular/radial distance scaled accurately so AA edges are uniform everywhere. */
float hq_sd_wedge(float px, float py, float cx, float cy,
                  float r_in, float r_out, float ang_center,
                  float half_span, float corner_r) {
    float dx = px - cx;
    float dy = py - cy;
    float r = sqrtf(dx * dx + dy * dy);
    float r_mid = 0.5f * (r_in + r_out);
    float half_t = 0.5f * (r_out - r_in);

    float d_rad = fabsf(r - r_mid) - (half_t - corner_r);

    /* Rotate point so ang_center maps to +X axis (angle 0) */
    float ca = cosf(ang_center);
    float sa = sinf(ang_center);
    float lx =  dx * ca + dy * sa;
    float ly = fabsf(-dx * sa + dy * ca); /* mirror vertically across wedge midline */

    /* Signed distance to the wedge's angular boundary line at +half_span */
    float cs = cosf(half_span);
    float ss = sinf(half_span);
    /* Outward unit normal to ray (cs, ss) in upper half-plane is (-ss, cs) */
    float d_ang = (lx * (-ss) + ly * cs) + corner_r;

    /* Combine radial and angular slab distances cleanly (like rounded box in polar coords) */
    float ox = d_rad > 0.0f ? d_rad : 0.0f;
    float oy = d_ang > 0.0f ? d_ang : 0.0f;
    float outside = sqrtf(ox * ox + oy * oy);
    float inside = (d_rad > d_ang ? d_rad : d_ang);
    if (inside > 0.0f) inside = 0.0f;

    /* Also exclude the half-plane behind the wedge when half_span < pi/2 */
    if (half_span < HQ_PI * 0.5f && lx < 0.0f) {
        return r_out + 10.0f;
    }
    return outside + inside - corner_r;
}

static inline float edge_sign(float px, float py, float ax, float ay, float bx, float by) {
    return (px - bx) * (ay - by) - (ax - bx) * (py - by);
}

float hq_sd_triangle(float px, float py,
                     float ax, float ay, float bx, float by, float cx, float cy) {
    float d0 = hq_sd_segment(px, py, ax, ay, bx, by);
    float d1 = hq_sd_segment(px, py, bx, by, cx, cy);
    float d2 = hq_sd_segment(px, py, cx, cy, ax, ay);
    float d = d0 < d1 ? d0 : d1;
    if (d2 < d) d = d2;

    float s0 = edge_sign(px, py, ax, ay, bx, by);
    float s1 = edge_sign(px, py, bx, by, cx, cy);
    float s2 = edge_sign(px, py, cx, cy, ax, ay);
    int has_neg = (s0 < 0.0f) || (s1 < 0.0f) || (s2 < 0.0f);
    int has_pos = (s0 > 0.0f) || (s1 > 0.0f) || (s2 > 0.0f);
    int inside = !(has_neg && has_pos);
    return inside ? -d : d;
}

void hq_draw_circle(uint32_t *buf, uint32_t w, uint32_t h,
                    float cx, float cy, float r, struct hq_rgb col, float alpha) {
    int x0 = (int)floorf(cx - r - 2.0f);
    int x1 = (int)ceilf (cx + r + 2.0f);
    int y0 = (int)floorf(cy - r - 2.0f);
    int y1 = (int)ceilf (cy + r + 2.0f);
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx;
            float dy = (float)y + 0.5f - cy;
            float d = sqrtf(dx * dx + dy * dy) - r;
            if (d < 1.2f) {
                float cov = hq_clampf(0.5f - d, 0.0f, 1.0f);
                hq_blend_px(buf, w, h, x, y, col, alpha * cov);
            }
        }
    }
}

void hq_draw_ring(uint32_t *buf, uint32_t w, uint32_t h,
                  float cx, float cy, float r_mid, float thickness,
                  struct hq_rgb col, float alpha) {
    float ht = thickness * 0.5f;
    float rm = r_mid + ht + 2.0f;
    int x0 = (int)floorf(cx - rm);
    int x1 = (int)ceilf (cx + rm);
    int y0 = (int)floorf(cy - rm);
    int y1 = (int)ceilf (cy + rm);
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx;
            float dy = (float)y + 0.5f - cy;
            float d = fabsf(sqrtf(dx * dx + dy * dy) - r_mid) - ht;
            if (d < 1.2f) {
                float cov = hq_clampf(0.5f - d, 0.0f, 1.0f);
                hq_blend_px(buf, w, h, x, y, col, alpha * cov);
            }
        }
    }
}

void hq_draw_thick_line(uint32_t *buf, uint32_t w, uint32_t h,
                        float ax, float ay, float bx, float by, float radius,
                        struct hq_rgb col, float alpha) {
    float minx = ax < bx ? ax : bx;
    float maxx = ax > bx ? ax : bx;
    float miny = ay < by ? ay : by;
    float maxy = ay > by ? ay : by;
    int x0 = (int)floorf(minx - radius - 2.0f);
    int x1 = (int)ceilf (maxx + radius + 2.0f);
    int y0 = (int)floorf(miny - radius - 2.0f);
    int y1 = (int)ceilf (maxy + radius + 2.0f);
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float d = hq_sd_segment((float)x + 0.5f, (float)y + 0.5f, ax, ay, bx, by) - radius;
            if (d < 1.2f) {
                float cov = hq_clampf(0.5f - d, 0.0f, 1.0f);
                hq_blend_px(buf, w, h, x, y, col, alpha * cov);
            }
        }
    }
}

void hq_draw_pill(uint32_t *buf, uint32_t w, uint32_t h,
                  float cx, float cy, float pw, float ph,
                  struct hq_rgb fill, float fill_a,
                  struct hq_rgb border, float border_a, float border_w) {
    float r = ph * 0.5f;
    float hw = pw * 0.5f;
    float hh = ph * 0.5f;
    float pad = border_w + 2.5f;
    int x0 = (int)floorf(cx - hw - pad);
    int x1 = (int)ceilf (cx + hw + pad);
    int y0 = (int)floorf(cy - hh - pad);
    int y1 = (int)ceilf (cy + hh + pad);
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float d = hq_sd_round_box((float)x + 0.5f, (float)y + 0.5f, cx, cy, hw, hh, r);
            if (d < 1.2f && fill_a > 0.001f) {
                float cov = hq_clampf(0.5f - d, 0.0f, 1.0f);
                hq_blend_px(buf, w, h, x, y, fill, fill_a * cov);
            }
            if (border_a > 0.001f && border_w > 0.1f) {
                float bd = fabsf(d + border_w * 0.5f) - border_w * 0.5f;
                if (bd < 1.2f) {
                    float bcov = hq_clampf(0.5f - bd, 0.0f, 1.0f);
                    hq_blend_px(buf, w, h, x, y, border, border_a * bcov);
                }
            }
        }
    }
}

void hq_draw_wedge(uint32_t *buf, uint32_t w, uint32_t h,
                   float cx, float cy, float r_in, float r_out,
                   float ang_center, float half_span, float corner_r,
                   struct hq_rgb col_in, float alpha_in,
                   struct hq_rgb col_out, float alpha_out,
                   struct hq_rgb border, float border_a, float border_w) {
    float pad = r_out + border_w + 3.0f;
    int x0 = (int)floorf(cx - pad);
    int x1 = (int)ceilf (cx + pad);
    int y0 = (int)floorf(cy - pad);
    int y1 = (int)ceilf (cy + pad);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= (int)w) x1 = (int)w - 1;
    if (y1 >= (int)h) y1 = (int)h - 1;
    float r_span = (r_out - r_in) > 1e-4f ? (r_out - r_in) : 1.0f;

    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float px = (float)x + 0.5f;
            float py = (float)y + 0.5f;
            float d = hq_sd_wedge(px, py, cx, cy, r_in, r_out, ang_center, half_span, corner_r);
            if (d >= 1.5f) continue;

            float cov = hq_clampf(0.5f - d, 0.0f, 1.0f);
            if (cov > 0.001f) {
                float r = sqrtf((px - cx) * (px - cx) + (py - cy) * (py - cy));
                float rt = hq_clampf((r - r_in) / r_span, 0.0f, 1.0f);
                struct hq_rgb fc = hq_lerp_rgb(col_in, col_out, rt);
                float fa = alpha_in + (alpha_out - alpha_in) * rt;
                if (fa > 0.001f)
                    hq_blend_px(buf, w, h, x, y, fc, fa * cov);
            }
            if (border_a > 0.001f && border_w > 0.1f) {
                float bd = fabsf(d + border_w * 0.5f) - border_w * 0.5f;
                if (bd < 1.2f) {
                    float bcov = hq_clampf(0.5f - bd, 0.0f, 1.0f);
                    hq_blend_px(buf, w, h, x, y, border, border_a * bcov);
                }
            }
        }
    }
}

void hq_draw_chevron(uint32_t *buf, uint32_t w, uint32_t h,
                     float ax, float ay, float bx, float by, float cx, float cy,
                     struct hq_rgb fill, float fill_a,
                     struct hq_rgb border, float border_a) {
    float minx = ax < bx ? ax : bx; if (cx < minx) minx = cx;
    float maxx = ax > bx ? ax : bx; if (cx > maxx) maxx = cx;
    float miny = ay < by ? ay : by; if (cy < miny) miny = cy;
    float maxy = ay > by ? ay : by; if (cy > maxy) maxy = cy;
    int x0 = (int)floorf(minx - 3.0f);
    int x1 = (int)ceilf (maxx + 3.0f);
    int y0 = (int)floorf(miny - 3.0f);
    int y1 = (int)ceilf (maxy + 3.0f);
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float d = hq_sd_triangle((float)x + 0.5f, (float)y + 0.5f, ax, ay, bx, by, cx, cy);
            if (d < 1.2f) {
                float cov = hq_clampf(0.5f - d, 0.0f, 1.0f);
                hq_blend_px(buf, w, h, x, y, fill, fill_a * cov);
                if (border_a > 0.001f) {
                    float bd = fabsf(d + 0.8f) - 0.8f;
                    if (bd < 1.2f)
                        hq_blend_px(buf, w, h, x, y, border, border_a * hq_clampf(0.5f - bd, 0.0f, 1.0f));
                }
            }
        }
    }
}

void hq_draw_radial_glow(uint32_t *buf, uint32_t w, uint32_t h,
                         float cx, float cy, float r_max,
                         struct hq_rgb col, float peak_a) {
    int x0 = (int)floorf(cx - r_max);
    int x1 = (int)ceilf (cx + r_max);
    int y0 = (int)floorf(cy - r_max);
    int y1 = (int)ceilf (cy + r_max);
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx;
            float dy = (float)y + 0.5f - cy;
            float t = sqrtf(dx * dx + dy * dy) / r_max;
            if (t >= 1.0f) continue;
            float g = 1.0f - hq_smoothstep(0.0f, 1.0f, t);
            hq_blend_px(buf, w, h, x, y, col, peak_a * g * g);
        }
    }
}

static uint32_t utf8_next(const char **pp) {
    const unsigned char *s = (const unsigned char *)(*pp);
    if (!*s) return 0;
    uint32_t cp = *s++;
    if (cp >= 0xC2 && cp <= 0xDF && (s[0] & 0xC0) == 0x80) {
        cp = ((cp & 0x1Fu) << 6) | (s[0] & 0x3Fu);
        s += 1;
    } else if (cp >= 0xE0 && cp <= 0xEF && (s[0] & 0xC0) == 0x80 && (s[1] & 0xC0) == 0x80) {
        cp = ((cp & 0x0Fu) << 12) | ((s[0] & 0x3Fu) << 6) | (s[1] & 0x3Fu);
        s += 2;
    } else if (cp >= 0xF0 && cp <= 0xF4 && (s[0] & 0xC0) == 0x80 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        cp = ((cp & 0x07u) << 18) | ((s[0] & 0x3Fu) << 12) | ((s[1] & 0x3Fu) << 6) | (s[2] & 0x3Fu);
        s += 3;
    }
    *pp = (const char *)s;
    return cp;
}

float hq_text_width(const char *s, float px_h) {
    if (!s || !hq_font_init()) return 0.0f;
    float sc = stbtt_ScaleForPixelHeight(&g_hq_font, px_h);
    float total = 0.0f;
    const char *p = s;
    int prev = 0;
    while (*p) {
        uint32_t cp = utf8_next(&p);
        if (prev)
            total += (float)stbtt_GetCodepointKernAdvance(&g_hq_font, prev, (int)cp) * sc;
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&g_hq_font, (int)cp, &adv, &lsb);
        total += (float)adv * sc;
        prev = (int)cp;
    }
    return total;
}

static void draw_text_pass(uint32_t *buf, uint32_t w, uint32_t h,
                           float x_left, float baseline, float px_h,
                           const char *s, struct hq_rgb col, float alpha) {
    float sc = stbtt_ScaleForPixelHeight(&g_hq_font, px_h);
    float pen = x_left;
    const char *p = s;
    int prev = 0;
    while (*p) {
        uint32_t cp = utf8_next(&p);
        if (prev)
            pen += (float)stbtt_GetCodepointKernAdvance(&g_hq_font, prev, (int)cp) * sc;

        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&g_hq_font, (int)cp, &adv, &lsb);

        int gw = 0, gh = 0, xoff = 0, yoff = 0;
        unsigned char *bm = stbtt_GetCodepointBitmapSubpixel(
            &g_hq_font, sc, sc, pen - floorf(pen), 0.0f, (int)cp, &gw, &gh, &xoff, &yoff);
        if (bm) {
            int gx0 = (int)floorf(pen) + xoff;
            int gy0 = (int)floorf(baseline + 0.5f) + yoff;
            for (int row = 0; row < gh; row++) {
                for (int col_i = 0; col_i < gw; col_i++) {
                    uint8_t cov = bm[row * gw + col_i];
                    if (cov) {
                        hq_blend_px(buf, w, h, gx0 + col_i, gy0 + row,
                                    col, alpha * ((float)cov / 255.0f));
                    }
                }
            }
            stbtt_FreeBitmap(bm, NULL);
        }
        pen += (float)adv * sc;
        prev = (int)cp;
    }
}

void hq_draw_text_centered(uint32_t *buf, uint32_t w, uint32_t h,
                           float cx, float cy, float px_h,
                           const char *s, struct hq_rgb col, float alpha,
                           float shadow_a) {
    if (!s || !s[0] || !hq_font_init()) return;
    float sc = stbtt_ScaleForPixelHeight(&g_hq_font, px_h);
    int asc = 0, desc = 0, gap = 0;
    stbtt_GetFontVMetrics(&g_hq_font, &asc, &desc, &gap);
    float tw = hq_text_width(s, px_h);
    float x_left = cx - tw * 0.5f;
    /* Visually center cap height around cy */
    float baseline = cy + ((float)asc * 0.72f) * sc * 0.5f;

    if (shadow_a > 0.001f) {
        float off = px_h * 0.045f;
        if (off < 1.5f) off = 1.5f;
        draw_text_pass(buf, w, h, x_left,       baseline + off * 1.35f, px_h, s, HQ_COL_SHADOW, shadow_a * 0.85f);
        draw_text_pass(buf, w, h, x_left + off, baseline + off,         px_h, s, HQ_COL_SHADOW, shadow_a * 0.60f);
        draw_text_pass(buf, w, h, x_left - off * 0.5f, baseline + off * 0.7f, px_h, s, HQ_COL_SHADOW, shadow_a * 0.45f);
    }
    draw_text_pass(buf, w, h, x_left, baseline, px_h, s, col, alpha);
}

void hq_draw_text_fit_centered(uint32_t *buf, uint32_t w, uint32_t h,
                               float cx, float cy, float px_h, float max_w,
                               const char *s, struct hq_rgb col, float alpha,
                               float shadow_a) {
    if (!s || !s[0] || !hq_font_init()) return;
    float tw = hq_text_width(s, px_h);
    float use_h = px_h;
    if (tw > max_w && tw > 1.0f)
        use_h = px_h * (max_w / tw);
    hq_draw_text_centered(buf, w, h, cx, cy, use_h, s, col, alpha, shadow_a);
}
