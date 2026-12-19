#pragma once

/*
 * HQ UI — Reusable PS5 GTA VI GPU HUD & Vector Rendering Toolkit
 *
 * Designed to be shared across HQ mods (wheels, expandable menus, HUD cards,
 * badges, and smooth spring-driven GPU quad layouts).
 *
 * All pixel buffers use premultiplied RGBA8 (R in low byte, A in high byte),
 * matching GTA VI's DXGI_FORMAT_R8G8B8A8_UNORM linear Scaleform textures.
 */

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#ifndef HQ_PI
#define HQ_PI 3.14159265358979323846f
#endif

struct hq_rgb {
    uint8_t r, g, b;
};

/* GTA VI / Vice City inspired HUD palette */
static const struct hq_rgb HQ_COL_OBSIDIAN  = {  10,  13,  22 }; /* #0A0D16 */
static const struct hq_rgb HQ_COL_GLASS_TOP = {  26,  34,  52 }; /* subtle inner glass lift */
static const struct hq_rgb HQ_COL_SLATE_RIM = {  42,  52,  71 }; /* #2A3447 */
static const struct hq_rgb HQ_COL_WHITE     = { 255, 255, 255 }; /* #FFFFFF */
static const struct hq_rgb HQ_COL_ICE       = { 216, 226, 240 }; /* #D8E2F0 */
static const struct hq_rgb HQ_COL_MUTED     = { 158, 176, 200 }; /* #9EB0C8 */
static const struct hq_rgb HQ_COL_SHADOW    = {   3,   4,   9 };

/* Category / Accent Neon Palette */
static const struct hq_rgb HQ_COL_VICE_PINK = { 255,  77, 166 }; /* #FF4DA6 */
static const struct hq_rgb HQ_COL_CYAN      = {  47, 228, 255 }; /* #2FE4FF */
static const struct hq_rgb HQ_COL_MINT      = {  59, 232, 155 }; /* #3BE89B */
static const struct hq_rgb HQ_COL_GOLD      = { 255, 184,  77 }; /* #FFB84D */
static const struct hq_rgb HQ_COL_CORAL     = { 255,  77,  94 }; /* #FF4D5E */
static const struct hq_rgb HQ_COL_EV_GREEN  = {  72, 235, 152 };

/* Scalar helpers */
static inline float hq_clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

static inline float hq_smoothstep(float e0, float e1, float x) {
    float t = hq_clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static inline struct hq_rgb hq_lerp_rgb(struct hq_rgb a, struct hq_rgb b, float t) {
    t = hq_clampf(t, 0.0f, 1.0f);
    struct hq_rgb out;
    out.r = (uint8_t)((float)a.r + ((float)b.r - (float)a.r) * t + 0.5f);
    out.g = (uint8_t)((float)a.g + ((float)b.g - (float)a.g) * t + 0.5f);
    out.b = (uint8_t)((float)a.b + ((float)b.b - (float)a.b) * t + 0.5f);
    return out;
}

/* Circular ring helpers & critically-damped spring physics */
static inline float hq_wrap_delta(float cur, float target, float period) {
    float half = period * 0.5f;
    float d = target - cur;
    while (d >  half) d -= period;
    while (d < -half) d += period;
    return d;
}

static inline float hq_wrap_pos(float x, float period) {
    while (x >= period) x -= period;
    while (x <  0.0f)   x += period;
    return x;
}

static inline void hq_spring_step(float *pos, float *vel, float target,
                                  float omega, float dt) {
    float f = omega * omega * (target - *pos) - 2.0f * omega * (*vel);
    *vel += f * dt;
    *pos += (*vel) * dt;
}

/* GPU 2x4 screen-space quad transform & UV matrix helpers */
static inline void hq_quad_mvp_rot(float mvp[8], float cx, float cy,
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

static inline void hq_quad_mvp(float mvp[8], float cx, float cy,
                               float w, float h, float aspect) {
    hq_quad_mvp_rot(mvp, cx, cy, w, h, 0.0f, aspect);
}

static inline void hq_uv_identity(float uv[8]) {
    uv[0] = 1.0f; uv[1] = 0.0f; uv[2] = 0.0f; uv[3] = 0.0f;
    uv[4] = 0.0f; uv[5] = 1.0f; uv[6] = 0.0f; uv[7] = 0.0f;
}

static inline void hq_uv_sub(float uv[8], float u0, float v0, float uw, float vh) {
    uv[0] = uw;   uv[1] = 0.0f; uv[2] = 0.0f; uv[3] = u0;
    uv[4] = 0.0f; uv[5] = vh;   uv[6] = 0.0f; uv[7] = v0;
}

static inline void hq_cxform_tint(float mul[4], float add[4],
                                  float r, float g, float b, float a) {
    mul[0] = r * a;
    mul[1] = g * a;
    mul[2] = b * a;
    mul[3] = a;
    add[0] = 0.0f;
    add[1] = 0.0f;
    add[2] = 0.0f;
    add[3] = 0.0f;
}

/* Premultiplied RGBA8 source-over blend */
void hq_blend_px(uint32_t *buf, uint32_t w, uint32_t h,
                 int x, int y, struct hq_rgb c, float alpha);

/* Analytic SDF functions (negative inside, positive outside) */
float hq_sd_segment(float px, float py, float ax, float ay, float bx, float by);
float hq_sd_round_box(float px, float py, float cx, float cy, float hw, float hh, float r);
float hq_sd_wedge(float px, float py, float cx, float cy,
                  float r_in, float r_out, float ang_center, float half_span, float corner_r);
float hq_sd_triangle(float px, float py,
                     float ax, float ay, float bx, float by, float cx, float cy);

/* Vector drawing primitives (anti-aliased, premultiplied RGBA8) */
void hq_draw_circle(uint32_t *buf, uint32_t w, uint32_t h,
                    float cx, float cy, float r, struct hq_rgb col, float alpha);

void hq_draw_ring(uint32_t *buf, uint32_t w, uint32_t h,
                  float cx, float cy, float r_mid, float thickness,
                  struct hq_rgb col, float alpha);

void hq_draw_thick_line(uint32_t *buf, uint32_t w, uint32_t h,
                        float ax, float ay, float bx, float by, float radius,
                        struct hq_rgb col, float alpha);

void hq_draw_pill(uint32_t *buf, uint32_t w, uint32_t h,
                  float cx, float cy, float pw, float ph,
                  struct hq_rgb fill, float fill_a,
                  struct hq_rgb border, float border_a, float border_w);

void hq_draw_wedge(uint32_t *buf, uint32_t w, uint32_t h,
                   float cx, float cy, float r_in, float r_out,
                   float ang_center, float half_span, float corner_r,
                   struct hq_rgb col_in, float alpha_in,
                   struct hq_rgb col_out, float alpha_out,
                   struct hq_rgb border, float border_a, float border_w);

void hq_draw_chevron(uint32_t *buf, uint32_t w, uint32_t h,
                     float ax, float ay, float bx, float by, float cx, float cy,
                     struct hq_rgb fill, float fill_a,
                     struct hq_rgb border, float border_a);

void hq_draw_radial_glow(uint32_t *buf, uint32_t w, uint32_t h,
                         float cx, float cy, float r_max,
                         struct hq_rgb col, float peak_a);

/* High-DPI typography (embedded Roboto) */
int   hq_font_init(void);
float hq_text_width(const char *s, float px_h);
void  hq_draw_text_centered(uint32_t *buf, uint32_t w, uint32_t h,
                            float cx, float cy, float px_h,
                            const char *s, struct hq_rgb col, float alpha,
                            float shadow_a);
void  hq_draw_text_fit_centered(uint32_t *buf, uint32_t w, uint32_t h,
                                float cx, float cy, float px_h, float max_w,
                                const char *s, struct hq_rgb col, float alpha,
                                float shadow_a);
