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
    float a = q->mvp[0], b = q->mvp[1], tx = q->mvp[3];
    float c = q->mvp[4], d = q->mvp[5], ty = q->mvp[7];
    float det = a * d - b * c;
    if (fabsf(det) < 1e-8f) return;
    float idet = 1.0f / det;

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

/* Simulates GTA VI blurred Quick Nav night-time Vice City street + player silhouette + pink blips */
static void fill_gta_1080p_backdrop(uint32_t *canvas, uint32_t w, uint32_t h) {
    for (uint32_t y = 0; y < h; y++) {
        float ty = (float)y / (float)h;
        for (uint32_t x = 0; x < w; x++) {
            float tx = (float)x / (float)w;
            /* Blurry dark night street gradient */
            float r = 22.0f + 46.0f * (1.0f - fabsf(ty - 0.55f)) * 0.7f;
            float g = 24.0f + 42.0f * (1.0f - fabsf(ty - 0.58f)) * 0.65f;
            float b = 32.0f + 48.0f * (1.0f - ty * 0.5f) * 0.7f;
            /* Warm headlight glow + cyan neon bokeh */
            float d1 = (tx - 0.25f) * (tx - 0.25f) + (ty - 0.50f) * (ty - 0.50f);
            float d2 = (tx - 0.72f) * (tx - 0.72f) + (ty - 0.36f) * (ty - 0.36f);
            float d3 = (tx - 0.45f) * (tx - 0.45f) + (ty - 0.65f) * (ty - 0.65f);
            r += 95.0f * expf(-d1 * 32.0f) + 60.0f * expf(-d3 * 18.0f);
            g += 88.0f * expf(-d1 * 32.0f) + 80.0f * expf(-d2 * 40.0f);
            b += 60.0f * expf(-d1 * 32.0f) + 95.0f * expf(-d2 * 40.0f);
            if (r > 255.0f) r = 255.0f;
            if (g > 255.0f) g = 255.0f;
            if (b > 255.0f) b = 255.0f;
            canvas[(size_t)y * w + (size_t)x] =
                (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | 0xFF000000u;
        }
    }
    /* Simulated player silhouette in center */
    hq_draw_circle(canvas, w, h, w * 0.44f, h * 0.35f, 44.0f, (struct hq_rgb){14, 15, 19}, 0.72f);
    hq_draw_pill(canvas, w, h, w * 0.44f, h * 0.62f, 155.0f, 380.0f,
                 (struct hq_rgb){14, 15, 19}, 0.70f, (struct hq_rgb){14, 15, 19}, 0.0f, 0.0f);
    /* Simulated pink GTA VI mission icons on left above the wheel */
    hq_draw_pill(canvas, w, h, w * 0.048f, h * 0.545f, 34.0f, 34.0f,
                 HQ_COL_VICE_PINK, 0.95f, HQ_COL_WHITE, 0.85f, 2.0f);
    hq_draw_pill(canvas, w, h, w * 0.062f, h * 0.570f, 34.0f, 34.0f,
                 HQ_COL_VICE_PINK, 0.95f, HQ_COL_WHITE, 0.85f, 2.0f);
}

/* Mock bottom-right native GTA VI Quick Nav prompt stack for realistic visual balance check */
static void draw_mock_native_prompts(uint32_t *canvas, uint32_t w, uint32_t h, const char *row2) {
    float rx = (float)w - 58.0f;
    float y3 = (float)h - 68.0f;
    float y2 = y3 - 48.0f;
    float y1 = y2 - 48.0f;

    /* Subtle dark corner vignette so white text pops realistically */
    hq_draw_radial_glow(canvas, w, h, rx - 160.0f, y2, 460.0f, HQ_COL_SHADOW, 0.38f);

    float tw1 = hq_text_width("CINEMATIC  [R3]", 22.0f);
    float tw2 = hq_text_width(row2, 22.0f);
    float tw3 = hq_text_width("CAMERA 1 / 2 / 3  [O]", 22.0f);

    hq_draw_text_centered(canvas, w, h, rx - tw1 * 0.5f, y1, 22.0f, "CINEMATIC  [R3]", HQ_COL_WHITE, 0.92f, 0.7f);
    hq_draw_text_centered(canvas, w, h, rx - tw2 * 0.5f, y2, 22.0f, row2, HQ_COL_WHITE, 0.96f, 0.7f);
    hq_draw_text_centered(canvas, w, h, rx - tw3 * 0.5f, y3, 22.0f, "CAMERA 1 / 2 / 3  [O]", HQ_COL_WHITE, 0.92f, 0.7f);
}

int main(int argc, char **argv) {
    const char *outdir = (argc >= 2) ? argv[1] : "build/preview";
    qnav_hud_init_font();

    uint32_t *wheel = calloc(QNAV_HUD_WHEEL_W * QNAV_HUD_WHEEL_H, 4u);
    uint32_t *atlas = calloc(QNAV_HUD_ATLAS_W * QNAV_HUD_ATLAS_H, 4u);
    uint32_t *hub   = calloc(QNAV_HUD_HUB_W * QNAV_HUD_HUB_H, 4u);
    qnav_hud_draw_wheel_base(wheel, QNAV_HUD_WHEEL_W, QNAV_HUD_WHEEL_H);
    qnav_hud_draw_atlas(atlas, QNAV_HUD_ATLAS_W, QNAV_HUD_ATLAS_H);

    /* Full 1920x1080 composite TV preview using EXACT production qnav_hud_layout_wheel()! */
    const uint32_t cw = 1920u, ch = 1080u;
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
        const char *mock_prompt;
    } shots[] = {
        { "01_tv_1080p_quick_ev",          0, 0.00f, 0.2f, 0, 1,  8, 1, 0,
          "360° [TP]  |  Mode [X]  |  Filter [L2][R2]  |  MARKERS  [L1] [R1]" },
        { "02_tv_1080p_auto",              1, 1.00f, 0.6f, 0, 1,  5, 0, 0,
          "360° [TP]  |  Filter [L2][R2]  |  MARKERS  [L1] [R1]" },
        { "03_tv_1080p_robberies_dropoff", 4, 4.00f, 0.3f, 0, 1,  8, 0, 1,
          "360° [TP]  |  Top 6 [X]  |  Filter [L2][R2]  |  MARKERS  [L1] [R1]" },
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
        qnav_hud_layout_wheel(quads, 1ULL, 2ULL, 3ULL, 1.0f, shots[i].angle, shots[i].pulse,
                              shots[i].preset, QNAV_UI_POS_BOTTOM_LEFT);

        fill_gta_1080p_backdrop(canvas, cw, ch);
        for (uint32_t idx = 0; idx < QNAV_HUD_QUAD_COUNT; idx++) {
            const uint32_t *t = (quads[idx].tex_ui == 1ULL) ? wheel
                              : (quads[idx].tex_ui == 2ULL) ? atlas : hub;
            uint32_t tw = (quads[idx].tex_ui == 3ULL) ? QNAV_HUD_HUB_W : QNAV_HUD_WHEEL_W;
            uint32_t th = (quads[idx].tex_ui == 3ULL) ? QNAV_HUD_HUB_H : QNAV_HUD_WHEEL_H;
            draw_quad_sw(canvas, cw, ch, &quads[idx], t, tw, th);
        }
        draw_mock_native_prompts(canvas, cw, ch, shots[i].mock_prompt);

        char path[256];
        snprintf(path, sizeof path, "%s/%s.png", outdir, shots[i].name);
        write_png_rgba(path, canvas, cw, ch);
        printf("wrote %s\n", path);

        /* Also write a crisp 560x560 close-up crop of the bottom-left wheel on shot 0! */
        if (i == 0) {
            const uint32_t zsz = 560u;
            uint32_t *crop = calloc(zsz * zsz, 4u);
            for (uint32_t y = 0; y < zsz; y++) {
                uint32_t sy = ch - zsz + y;
                memcpy(crop + (size_t)y * zsz, canvas + (size_t)sy * cw, (size_t)zsz * 4u);
            }
            snprintf(path, sizeof path, "%s/04_closeup_560_quick.png", outdir);
            write_png_rgba(path, crop, zsz, zsz);
            free(crop);
            printf("wrote %s\n", path);
        }
    }

    free(canvas);
    free(wheel);
    free(atlas);
    free(hub);
    return 0;
}
