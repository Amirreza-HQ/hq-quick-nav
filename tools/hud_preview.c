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
    /* Composite over a realistic dark-sunset city backdrop so preview shows glass translucency. */
    for (uint32_t y = 0; y < h; y++) {
        uint8_t *dst = raw + (size_t)y * row_sz;
        dst[0] = 0;
        for (uint32_t x = 0; x < w; x++) {
            float tx = (float)x / (float)w;
            float ty = (float)y / (float)h;
            uint32_t bg_r = (uint32_t)(52.0f + 95.0f * tx + 35.0f * ty);
            uint32_t bg_g = (uint32_t)(64.0f + 42.0f * (1.0f - tx) + 20.0f * ty);
            uint32_t bg_b = (uint32_t)(98.0f + 60.0f * (1.0f - ty));
            uint32_t p = rgba[(size_t)y * w + x];
            uint32_t pr =  p        & 0xFFu;
            uint32_t pg = (p >>  8) & 0xFFu;
            uint32_t pb = (p >> 16) & 0xFFu;
            uint32_t pa = (p >> 24) & 0xFFu;
            uint32_t ia = 255u - pa;
            uint32_t out_r = pr + (bg_r * ia + 127u) / 255u;
            uint32_t out_g = pg + (bg_g * ia + 127u) / 255u;
            uint32_t out_b = pb + (bg_b * ia + 127u) / 255u;
            dst[1u + x * 4u + 0] = (uint8_t)(out_r > 255u ? 255u : out_r);
            dst[1u + x * 4u + 1] = (uint8_t)(out_g > 255u ? 255u : out_g);
            dst[1u + x * 4u + 2] = (uint8_t)(out_b > 255u ? 255u : out_b);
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
        uint8_t last = (blk == rem) ? 1u : 0u;
        zbuf[zo++] = last;
        zbuf[zo++] = (uint8_t)(blk & 0xFFu);
        zbuf[zo++] = (uint8_t)((blk >> 8) & 0xFFu);
        uint16_t nlen = (uint16_t)~blk;
        zbuf[zo++] = (uint8_t)(nlen & 0xFFu);
        zbuf[zo++] = (uint8_t)((nlen >> 8) & 0xFFu);
        memcpy(zbuf + zo, raw + off, blk);
        zo += blk;
        off += blk;
        rem -= blk;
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

int main(int argc, char **argv) {
    const char *outdir = (argc >= 2) ? argv[1] : "build/preview";
    qnav_hud_init_font();

    const uint32_t cw = 1024u;
    const uint32_t ch = 220u; /* bar + gap + prompts stacked nicely for inspection */
    uint32_t *canvas = calloc(cw * ch, 4u);
    uint32_t *bar    = calloc(QNAV_HUD_BAR_W * QNAV_HUD_BAR_H, 4u);
    uint32_t *pr     = calloc(QNAV_HUD_PROMPT_W * QNAV_HUD_PROMPT_H, 4u);

    const struct {
        const char *name;
        int preset;
        float anim;
        int tier;
        int edge;
        int cnt;
        int ev;
        int drop;
    } shots[] = {
        { "01_quick_ev",    0, 0.0f, 0, 1,  8, 1, 0 },
        { "02_auto",        1, 1.0f, 0, 1,  5, 0, 0 },
        { "03_slide_mid",   2, 1.45f,1, 0, 10, 0, 0 },
        { "04_explore",     3, 3.0f, 2, 1, 15, 0, 0 },
        { "05_robberies",   4, 4.0f, 0, 1,  8, 0, 1 },
        { "06_vanilla",     0, 0.0f, 1, 0,  0, 0, 0 },
    };

    for (size_t i = 0; i < sizeof(shots) / sizeof(shots[0]); i++) {
        struct qnav_hud_state st = {
            .preset = shots[i].preset,
            .anim_tab_pos = shots[i].anim,
            .tier_idx = shots[i].tier,
            .edge_arrows = shots[i].edge,
            .marker_count = shots[i].cnt,
            .veh_is_ev = shots[i].ev,
            .auto_radius_m = 300,
            .tier_counts = { 6, 10, 15 },
            .show_prompts = 1,
            .dropoff_active = shots[i].drop,
        };
        qnav_hud_draw_bar(bar, QNAV_HUD_BAR_W, QNAV_HUD_BAR_H, &st);
        qnav_hud_draw_prompts(pr, QNAV_HUD_PROMPT_W, QNAV_HUD_PROMPT_H, &st);
        memset(canvas, 0, cw * ch * 4u);
        memcpy(canvas + 12u * cw, bar, QNAV_HUD_BAR_W * QNAV_HUD_BAR_H * 4u);
        memcpy(canvas + 148u * cw, pr, QNAV_HUD_PROMPT_W * QNAV_HUD_PROMPT_H * 4u);

        char path[256];
        snprintf(path, sizeof path, "%s/%s.png", outdir, shots[i].name);
        write_png_rgba(path, canvas, cw, ch);
        printf("wrote %s\n", path);
    }

    free(canvas);
    free(bar);
    free(pr);
    return 0;
}
