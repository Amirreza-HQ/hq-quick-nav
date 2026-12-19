#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui/hud_draw.h"

/* Minimal zero-dependency uncompressed RGBA PNG writer for CI visual preview. */
static uint32_t crc32_update(uint32_t crc, const uint8_t *buf, size_t len) {
    for (size_t i = 0; i < len; i++) {
        crc ^= buf[i];
        for (int k = 0; k < 8; k++)
            crc = (crc & 1u) ? (crc >> 1) ^ 0xEDB88320u : (crc >> 1);
    }
    return crc;
}

static uint32_t adler32_buf(const uint8_t *buf, size_t len) {
    uint32_t a = 1u, b = 0u;
    for (size_t i = 0; i < len; i++) {
        a = (a + buf[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

static void write_be32(FILE *f, uint32_t v) {
    uint8_t b[4] = { (uint8_t)(v >> 24), (uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v };
    fwrite(b, 1, 4, f);
}

static void write_chunk(FILE *f, const char tag[4], const uint8_t *data, size_t len) {
    write_be32(f, (uint32_t)len);
    fwrite(tag, 1, 4, f);
    if (len) fwrite(data, 1, len, f);
    uint32_t crc = 0xFFFFFFFFu;
    crc = crc32_update(crc, (const uint8_t *)tag, 4);
    if (len) crc = crc32_update(crc, data, len);
    write_be32(f, crc ^ 0xFFFFFFFFu);
}

static void write_png_rgba(const char *path, const uint32_t *rgba, uint32_t w, uint32_t h) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    fwrite(sig, 1, 8, f);
    uint8_t ihdr[13] = {
        (uint8_t)(w >> 24), (uint8_t)(w >> 16), (uint8_t)(w >> 8), (uint8_t)w,
        (uint8_t)(h >> 24), (uint8_t)(h >> 16), (uint8_t)(h >> 8), (uint8_t)h,
        8, 6, 0, 0, 0
    };
    write_chunk(f, "IHDR", ihdr, 13);

    size_t row_sz = 1u + (size_t)w * 4u;
    size_t raw_sz = row_sz * (size_t)h;
    uint8_t *raw = malloc(raw_sz);
    for (uint32_t y = 0; y < h; y++) {
        uint8_t *dst = raw + (size_t)y * row_sz;
        dst[0] = 0;
        for (uint32_t x = 0; x < w; x++) {
            uint32_t p = rgba[(size_t)y * w + x];
            dst[1u + x * 4u + 0] = (uint8_t)( p        & 0xFFu);
            dst[1u + x * 4u + 1] = (uint8_t)((p >>  8) & 0xFFu);
            dst[1u + x * 4u + 2] = (uint8_t)((p >> 16) & 0xFFu);
            dst[1u + x * 4u + 3] = 255u;
        }
    }

    size_t max_blocks = (raw_sz + 65534u) / 65535u;
    size_t zcap = 2u + max_blocks * 5u + raw_sz + 4u;
    uint8_t *zbuf = malloc(zcap);
    size_t zo = 0;
    zbuf[zo++] = 0x78u;
    zbuf[zo++] = 0x01u;
    size_t rem = raw_sz, off = 0;
    while (rem > 0) {
        size_t blk = rem > 65535u ? 65535u : rem;
        zbuf[zo++] = (blk == rem) ? 1u : 0u;
        zbuf[zo++] = (uint8_t)(blk & 0xFFu);
        zbuf[zo++] = (uint8_t)((blk >> 8) & 0xFFu);
        uint16_t nlen = (uint16_t)~blk;
        zbuf[zo++] = (uint8_t)(nlen & 0xFFu);
        zbuf[zo++] = (uint8_t)((nlen >> 8) & 0xFFu);
        memcpy(zbuf + zo, raw + off, blk);
        zo += blk; off += blk; rem -= blk;
    }
    uint32_t ad = adler32_buf(raw, raw_sz);
    zbuf[zo++] = (uint8_t)(ad >> 24);
    zbuf[zo++] = (uint8_t)(ad >> 16);
    zbuf[zo++] = (uint8_t)(ad >> 8);
    zbuf[zo++] = (uint8_t)ad;
    write_chunk(f, "IDAT", zbuf, zo);
    write_chunk(f, "IEND", NULL, 0);
    free(zbuf);
    free(raw);
    fclose(f);
}

static uint32_t sample_bilinear(const uint32_t *tex, uint32_t tw, uint32_t th, float u, float v) {
    if (u < 0.0f || u >= 1.0f || v < 0.0f || v >= 1.0f) return 0u;
    float fx = u * (float)tw - 0.5f;
    float fy = v * (float)th - 0.5f;
    if (fx < 0.0f) fx = 0.0f;
    if (fy < 0.0f) fy = 0.0f;
    int x0 = (int)fx, y0 = (int)fy;
    int x1 = (x0 + 1 < (int)tw) ? x0 + 1 : x0;
    int y1 = (y0 + 1 < (int)th) ? y0 + 1 : y0;
    float wx = fx - (float)x0, wy = fy - (float)y0;
    uint32_t c00 = tex[(size_t)y0 * tw + (size_t)x0];
    uint32_t c10 = tex[(size_t)y0 * tw + (size_t)x1];
    uint32_t c01 = tex[(size_t)y1 * tw + (size_t)x0];
    uint32_t c11 = tex[(size_t)y1 * tw + (size_t)x1];
    uint32_t out = 0;
    for (int sh = 0; sh < 32; sh += 8) {
        float p00 = (float)((c00 >> sh) & 0xFFu);
        float p10 = (float)((c10 >> sh) & 0xFFu);
        float p01 = (float)((c01 >> sh) & 0xFFu);
        float p11 = (float)((c11 >> sh) & 0xFFu);
        float top = p00 + (p10 - p00) * wx;
        float bot = p01 + (p11 - p01) * wx;
        uint32_t val = (uint32_t)(top + (bot - top) * wy + 0.5f);
        if (val > 255u) val = 255u;
        out |= (val << sh);
    }
    return out;
}

static void draw_quad_sw(uint32_t *dst, uint32_t dw, uint32_t dh,
                         const struct qnav_hud_quad *q,
                         const uint32_t *tex, uint32_t tw, uint32_t th) {
    if (!q->visible || !tex) return;
    /* Invert 2x2 linear part of MVP: [a b; c d] * [u; v] = [xn - tx; yn - ty] */
    float a = q->mvp[0], b = q->mvp[1], tx = q->mvp[3];
    float c = q->mvp[4], d = q->mvp[5], ty = q->mvp[7];
    float det = a * d - b * c;
    if (fabsf(det) < 1e-8f) return;
    float idet = 1.0f / det;

    /* Compute tight screen-space bounding box of [0,1]^2 corners */
    float min_sx = 1.0f, max_sx = 0.0f, min_sy = 1.0f, max_sy = 0.0f;
    for (int k = 0; k < 4; k++) {
        float cu = (float)(k & 1), cv = (float)((k >> 1) & 1);
        float sx = 0.5f * (a * cu + b * cv + tx + 1.0f);
        float sy = 0.5f * (1.0f - (c * cu + d * cv + ty));
        if (sx < min_sx) min_sx = sx;
        if (sx > max_sx) max_sx = sx;
        if (sy < min_sy) min_sy = sy;
        if (sy > max_sy) max_sy = sy;
    }
    int px0 = (int)floorf(min_sx * (float)dw) - 1;
    int px1 = (int)ceilf (max_sx * (float)dw) + 1;
    int py0 = (int)floorf(min_sy * (float)dh) - 1;
    int py1 = (int)ceilf (max_sy * (float)dh) + 1;
    if (px0 < 0) px0 = 0;
    if (py0 < 0) py0 = 0;
    if (px1 >= (int)dw) px1 = (int)dw - 1;
    if (py1 >= (int)dh) py1 = (int)dh - 1;

    for (int y = py0; y <= py1; y++) {
        float yn = 1.0f - 2.0f * (((float)y + 0.5f) / (float)dh);
        for (int x = px0; x <= px1; x++) {
            float xn = 2.0f * (((float)x + 0.5f) / (float)dw) - 1.0f;
            float rx = xn - tx, ry = yn - ty;
            float u = ( d * rx - b * ry) * idet;
            float v = (-c * rx + a * ry) * idet;
            if (u < 0.0f || u >= 1.0f || v < 0.0f || v >= 1.0f) continue;

            float tu = q->uv[0] * u + q->uv[3];
            float tv = q->uv[5] * v + q->uv[7];
            uint32_t s = sample_bilinear(tex, tw, th, tu, tv);
            uint32_t sa_raw = (s >> 24) & 0xFFu;
            if (sa_raw == 0) continue;

            float sr = (float)( s        & 0xFFu) * q->cxform_mul[0];
            float sg = (float)((s >>  8) & 0xFFu) * q->cxform_mul[1];
            float sb = (float)((s >> 16) & 0xFFu) * q->cxform_mul[2];
            float sa = (float)sa_raw * q->cxform_mul[3];
            float ia = (255.0f - sa) / 255.0f;
            if (ia < 0.0f) ia = 0.0f;

            uint32_t dp = dst[(size_t)y * dw + (size_t)x];
            uint32_t nr = (uint32_t)(sr + (float)( dp        & 0xFFu) * ia + 0.5f);
            uint32_t ng = (uint32_t)(sg + (float)((dp >>  8) & 0xFFu) * ia + 0.5f);
            uint32_t nb = (uint32_t)(sb + (float)((dp >> 16) & 0xFFu) * ia + 0.5f);
            if (nr > 255u) nr = 255u;
            if (ng > 255u) ng = 255u;
            if (nb > 255u) nb = 255u;
            dst[(size_t)y * dw + (size_t)x] = nr | (ng << 8) | (nb << 16) | 0xFF000000u;
        }
    }
}

static void fill_gta_backdrop(uint32_t *canvas, uint32_t w, uint32_t h) {
    for (uint32_t y = 0; y < h; y++) {
        float ty = (float)y / (float)h;
        for (uint32_t x = 0; x < w; x++) {
            float tx = (float)x / (float)w;
            /* Dusk Vice City street gradient */
            float r = 42.0f + 78.0f * (1.0f - ty) * tx + 24.0f * ty;
            float g = 50.0f + 46.0f * (1.0f - ty) + 18.0f * ty;
            float b = 78.0f + 55.0f * (1.0f - ty) * (1.0f - tx * 0.4f);
            canvas[(size_t)y * w + (size_t)x] =
                (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | 0xFF000000u;
        }
    }
}

int main(int argc, char **argv) {
    const char *outdir = (argc >= 2) ? argv[1] : "build/preview";
    qnav_hud_init_font();

    uint32_t *wheel = calloc(QNAV_HUD_WHEEL_W * QNAV_HUD_WHEEL_H, 4u);
    uint32_t *atlas = calloc(QNAV_HUD_ATLAS_W * QNAV_HUD_ATLAS_H, 4u);
    uint32_t *hub   = calloc(QNAV_HUD_HUB_W * QNAV_HUD_HUB_H, 4u);
    qnav_hud_draw_wheel_base(wheel, QNAV_HUD_WHEEL_W, QNAV_HUD_WHEEL_H);
    qnav_hud_draw_atlas(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H);

    /* Render zoomed 640x640 close-up of the bottom-left radial wheel for ultra-clear inspection! */
    const uint32_t cw = 640u, ch = 640u;
    uint32_t *canvas = calloc(cw * ch, 4u);

    const struct {
        const char *name;
        int preset;
        float angle;
        float pulse;
        int tier;
        int edge;
        int cnt;
        int ev;
        int drop;
    } shots[] = {
        { "01_wheel_quick_ev",          0, 0.00f, 0.0f, 0, 1,  8, 1, 0 },
        { "02_wheel_auto",              1, 1.00f, 0.5f, 0, 1,  5, 0, 0 },
        { "03_wheel_rotate_mid",        2, 1.45f, 0.8f, 1, 0, 10, 0, 0 },
        { "04_wheel_robberies_dropoff", 4, 4.00f, 0.3f, 0, 1,  8, 0, 1 },
    };

    for (size_t i = 0; i < sizeof(shots) / sizeof(shots[0]); i++) {
        struct qnav_hud_state st = {
            .preset = shots[i].preset,
            .anim_angle = shots[i].angle,
            .tier_idx = shots[i].tier,
            .edge_arrows = shots[i].edge,
            .marker_count = shots[i].cnt,
            .veh_is_ev = shots[i].ev,
            .auto_radius_m = 300,
            .tier_counts = { 6, 10, 15 },
            .show_prompts = 1,
            .dropoff_active = shots[i].drop,
        };
        qnav_hud_draw_hub(hub, QNAV_HUD_HUB_W, QNAV_HUD_HUB_H, &st);
        struct qnav_hud_quad quads[QNAV_HUD_QUAD_COUNT];
        /* Layout centered inside the 640x640 preview window (aspect=1.0, large clear zoom) */
        qnav_hud_layout_wheel(quads, 1ULL, 2ULL, 3ULL, 1.0f, shots[i].angle, shots[i].pulse,
                              shots[i].preset, QNAV_UI_POS_BOTTOM_LEFT);
        /* Re-center cleanly to preview viewport at 82% width for close-up inspection */
        float w_prev = 0.82f;
        float step = (2.0f * QNAV_PI) / 5.0f;
        const float icon_uv[5][2] = {
            {0.50f, 0.00f}, {0.75f, 0.00f}, {0.00f, 0.50f}, {0.25f, 0.50f}, {0.50f, 0.50f}
        };
        qnav_hud_compute_mvp_rot(quads[QNAV_Q_WHEEL_BASE].mvp, 0.5f, 0.5f, w_prev, w_prev, 0.0f, 1.0f);
        qnav_hud_compute_mvp_rot(quads[QNAV_Q_TICK_RING].mvp,  0.5f, 0.5f, w_prev * 0.965f, w_prev * 0.965f, -shots[i].angle * step, 1.0f);
        float orb = w_prev * (179.0f / 512.0f);
        float hsc = 1.0f + 0.16f * shots[i].pulse;
        qnav_hud_compute_mvp_rot(quads[QNAV_Q_TOP_HALO].mvp, 0.5f, 0.5f - orb, w_prev * 0.34f * hsc, w_prev * 0.34f * hsc, 0.0f, 1.0f);
        for (int k = 0; k < 5; k++) {
            float th = -QNAV_PI * 0.5f + ((float)k - shots[i].angle) * step;
            float ctop = 0.5f * (1.0f - sinf(th));
            float prox = ctop * ctop * ctop;
            float isc = 0.78f + 0.42f * prox + ((k == shots[i].preset) ? 0.09f * shots[i].pulse : 0.0f);
            float iw = w_prev * 0.145f * isc;
            qnav_hud_compute_mvp_rot(quads[QNAV_Q_ICON_BASE + k].mvp,
                                     0.5f + orb * cosf(th), 0.5f + orb * sinf(th), iw, iw, 0.0f, 1.0f);
            qnav_hud_set_sub_uv(quads[QNAV_Q_ICON_BASE + k].uv, icon_uv[k][0], icon_uv[k][1], 0.25f, 0.25f);
        }
        qnav_hud_compute_mvp_rot(quads[QNAV_Q_HUB_TEXT].mvp, 0.5f, 0.5f + w_prev * 0.015f,
                                 w_prev * 0.465f, w_prev * 0.465f * 0.5f, 0.0f, 1.0f);

        fill_gta_backdrop(canvas, cw, ch);
        /* Draw order matching render_hook.S: 0..8 (base, tick ring, halo, 5 icons, hub) */
        for (uint32_t idx = 0; idx < QNAV_HUD_QUAD_COUNT; idx++) {
            const uint32_t *t = (quads[idx].tex_ui == 1ULL) ? wheel
                              : (quads[idx].tex_ui == 2ULL) ? atlas : hub;
            uint32_t tw = (quads[idx].tex_ui == 3ULL) ? QNAV_HUD_HUB_W : QNAV_HUD_WHEEL_W;
            uint32_t th = (quads[idx].tex_ui == 3ULL) ? QNAV_HUD_HUB_H : QNAV_HUD_WHEEL_H;
            draw_quad_sw(canvas, cw, ch, &quads[idx], t, tw, th);
        }

        char path[256];
        snprintf(path, sizeof path, "%s/%s.png", outdir, shots[i].name);
        write_png_rgba(path, canvas, cw, ch);
        printf("wrote %s\n", path);
    }

    free(canvas);
    free(wheel);
    free(atlas);
    free(hub);
    return 0;
}
