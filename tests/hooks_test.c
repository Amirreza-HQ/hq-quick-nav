#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#include "qnav_ctrl.h"
#include "cave_find.h"
#include "pad_hook_cave.h"
#include "qnav_hook_cave.h"
#include "render_hook_cave.h"
#include "own_loader_cave.h"

static uint32_t g_mock_pad_btn = 0;
static uint8_t  g_mock_l2 = 0, g_mock_r2 = 0;
static int mock_orig_pad(int32_t handle, uint8_t *data) {
    (void)handle;
    memcpy(data, &g_mock_pad_btn, 4);
    data[8] = g_mock_l2;
    data[9] = g_mock_r2;
    return 0;
}

struct mock_p68 {
    uint8_t pad00[0x5C];
    float   f5c;
    uint8_t pad60[0x04];
    uint8_t b64;
    uint8_t pad65[0x0B];
};

struct mock_blip {
    uint8_t          pad00[0x68];
    struct mock_p68 *p68;
    uint8_t          pad70[0x24];
    int32_t          i94;
    uint8_t          pad98[0x78];
    uint32_t         cat;
    uint8_t          pad114[0x2C];
    uint32_t         handle;
    uint8_t          pad144[0x0C];
};

_Static_assert(offsetof(struct mock_blip, cat) == 0x110, "mock cat");
_Static_assert(offsetof(struct mock_blip, handle) == 0x140, "mock handle");

struct mock_ctx {
    uint8_t                 pad00[0x30];
    struct qnav_filter_set *filter_ptr;
};

static struct mock_blip g_blips[8];
static struct mock_p68  g_p68[6];
static uint32_t g_filter_cats[1] = { 0xFC265F46u }; /* Mission cat */
static struct qnav_filter_set g_orig_filter = { 1, 1, 0ULL, 0, {0} };
static int32_t g_mock_qn_state = 0;

static uint8_t  g_seen_b64[8];
static float    g_seen_f5c[8];
static int32_t  g_seen_i94[8];
static int      g_cb_calls = 0;
static struct qnav_filter_set *g_seen_filter = NULL;

static uint8_t mock_orig_cb(void *ctx, void *blip) {
    struct mock_ctx *c = (struct mock_ctx *)ctx;
    struct mock_blip *b = (struct mock_blip *)blip;
    uint32_t slot = b->handle & 0xFFu;
    g_seen_filter = c->filter_ptr;
    g_seen_b64[slot] = b->p68 ? b->p68->b64 : 255;
    g_seen_f5c[slot] = b->p68 ? b->p68->f5c : -1.0f;
    g_seen_i94[slot] = b->i94;
    g_cb_calls++;
    return 0; /* real ForEachBlip: 0 = continue, 1 = stop */
}

typedef uint8_t (*cb_fn)(void *, void *);
static void mock_orig_foreach(void *mgr, void *ctx, cb_fn cb, uint32_t layer) {
    (void)mgr;
    (void)layer;
    for (int i = 0; i < 8; i++) {
        if (cb(ctx, &g_blips[i]) == 1)
            break;
    }
}

/* Mock Scaleform HAL & GPU draw callbacks for render_hook.S + texture IPC tests. */
static int g_mock_raw_rc = 0;
static uint8_t g_mock_raw_img[64];
static uint8_t g_mock_tex_obj[32];
static int g_raw_img_calls = 0;
static int g_tm_tex_calls = 0;
static int g_hal_flush_calls = 0;
static int g_hal_flush_before_draw = 0;
static int g_blend_calls = 0;
static int g_raster_calls = 0;
static int g_shader_calls = 0;
static int g_uniform_calls = 0;
static int g_mvp_calls = 0;
static int g_vb_calls = 0;
static int g_draw_calls = 0;
static int g_flush_calls = 0;
static float g_last_mul = -1.0f;

static void *mock_rawimage_create(int fmt, int mips, const uint32_t *wh, int a, int b, int c) {
    (void)a; (void)b; (void)c;
    assert(fmt == 1 && mips == 1);
    assert(wh[0] == 1024 && wh[1] == 128);
    g_raw_img_calls++;
    memset(g_mock_raw_img, 0, sizeof g_mock_raw_img);
    g_mock_raw_rc = 1;
    return g_mock_raw_img;
}

static void *mock_tm_create_tex(void *img, void *tm) {
    assert(img == g_mock_raw_img);
    assert(tm == (void *)0x12345678ULL);
    g_tm_tex_calls++;
    return g_mock_tex_obj;
}

static int mock_pthread_create(uint64_t *tid, void *attr, void *(*fn)(void *), void *arg) {
    (void)attr;
    *tid = 1;
    fn(arg); /* run synchronously in unit test */
    return 0;
}

static void mock_hal_flush(void *hal) {
    (void)hal;
    g_hal_flush_calls++;
    if (g_draw_calls == 0 && g_blend_calls == 0)
        g_hal_flush_before_draw++;
}
static void mock_apply_blend(void *hal, int mode, int premul) { (void)hal; assert(mode == 1 && premul == 1); g_blend_calls++; }
static void mock_apply_raster(void *hal, int mode) { (void)hal; assert(mode == 0); g_raster_calls++; }
static uint8_t mock_set_shader(void *si, int id, void *sm) { (void)si; (void)sm; assert(id == 0x0A); g_shader_calls++; return 1; }
static void mock_set_uniform(void *si, void *buf, int reg, const float *val, int cnt, int a, int b) {
    (void)si; (void)buf; (void)a; (void)b;
    assert(cnt == 4);
    if (reg == 8) g_last_mul = val[0];
    g_uniform_calls++;
}
static void mock_set_mvp_tex(int n, void *texs, void *uv, void *si) { (void)texs; (void)uv; (void)si; assert(n == 1); g_mvp_calls++; }
static void mock_set_quad_vb(void *hal) { (void)hal; g_vb_calls++; }
static void mock_draw_prim(void *hal, int prim) { (void)hal; assert(prim == 6); g_draw_calls++; }
static void mock_cache_flush(void *cache) { (void)cache; g_flush_calls++; }

static void test_hud_and_render_hook(uint8_t *mem) {
    uint8_t *ren_cave = mem + 0x3000;
    uint8_t *qn_cave  = mem + 0x2000;
    struct qnav_ctrl *ctrl = (struct qnav_ctrl *)(mem + 0x8000);
    struct qnav_hud_blk *hud = (struct qnav_hud_blk *)(mem + 0x9000);
    memset(hud, 0, sizeof *hud);

    assert(qnav_patch_cave_multi(ren_cave, RENDER_HOOK_CAVE, RENDER_HOOK_LEN,
                                 RENDER_HOOK_REL_COUNT, RENDER_HOOK_REL_OFFS, RENDER_HOOK_REL_ADDENDS,
                                 (uint64_t)(uintptr_t)ren_cave, (uint64_t)(uintptr_t)hud));

    hud->magic = QNAV_HUD_MAGIC;
    hud->version = QNAV_HUD_ABI_VER;
    hud->fn_rawimage_create = (uint64_t)(uintptr_t)mock_rawimage_create;
    hud->fn_tm_create_tex   = (uint64_t)(uintptr_t)mock_tm_create_tex;
    hud->tex_pthread_create = (uint64_t)(uintptr_t)mock_pthread_create;
    hud->fn_hal_flush       = (uint64_t)(uintptr_t)mock_hal_flush;
    hud->fn_apply_blend     = (uint64_t)(uintptr_t)mock_apply_blend;
    hud->fn_apply_raster    = (uint64_t)(uintptr_t)mock_apply_raster;
    hud->fn_set_shader      = (uint64_t)(uintptr_t)mock_set_shader;
    hud->fn_set_uniform     = (uint64_t)(uintptr_t)mock_set_uniform;
    hud->fn_set_mvp_tex     = (uint64_t)(uintptr_t)mock_set_mvp_tex;
    hud->fn_set_quad_vb     = (uint64_t)(uintptr_t)mock_set_quad_vb;
    hud->fn_draw_prim       = (uint64_t)(uintptr_t)mock_draw_prim;
    hud->fn_cache_flush     = (uint64_t)(uintptr_t)mock_cache_flush;
    ctrl->hud_addr = (uint64_t)(uintptr_t)hud;

    typedef void (*foreach_fn)(void *, void *, cb_fn, uint32_t);
    foreach_fn qh = (foreach_fn)(uintptr_t)qn_cave;
    struct mock_ctx ctx = { {0}, &g_orig_filter };

    /* Texture IPC step 1: request RawImage creation */
    hud->tex_w = 1024; hud->tex_h = 128; hud->tex_req = 1; hud->tex_done = 0;
    qh(NULL, &ctx, mock_orig_cb, 0x12345678u);
    assert(g_raw_img_calls == 1 && hud->tex_done == 1 && hud->tex_req == 0);
    assert(hud->tex_img == (uint64_t)(uintptr_t)g_mock_raw_img);
    uint32_t rc = 0; memcpy(&rc, g_mock_raw_img + 8, 4);
    assert(rc == 1); /* refcount incremented */

    /* Texture IPC step 2: request Texture creation via thread helper */
    hud->tex_tm = 0x12345678ULL; hud->tex_req = 3; hud->tex_done = 0;
    qh(NULL, &ctx, mock_orig_cb, 0x12345678u);
    assert(g_tm_tex_calls == 1 && hud->tex_done == 3 && hud->tex_req == 0);
    assert(hud->tex_ui == (uint64_t)(uintptr_t)g_mock_tex_obj);

    /* Fake HAL -> grc_ctx -> rt -> rt_tex (1920x1080) */
    uint8_t *fake_hal = calloc(1, 0xA000);
    uint8_t *fake_ctx = calloc(1, 0x12600);
    uint8_t *fake_rt  = calloc(1, 0x20);
    uint8_t *fake_tex = calloc(1, 0x40);
    assert(fake_hal && fake_ctx && fake_rt && fake_tex);
    uint16_t rw = 1920, rh = 1080;
    memcpy(fake_tex + 0x38, &rw, 2);
    memcpy(fake_tex + 0x3A, &rh, 2);
    memcpy(fake_rt + 0x08, &fake_tex, 8);
    memcpy(fake_ctx + 0x124D0, &fake_rt, 8);
    memcpy(fake_hal + 0x9BA0, &fake_ctx, 8);
    uint64_t sm = 0xCAFEBABEULL;
    memcpy(fake_hal + 0x9B70, &sm, 8);
    uint32_t hal_state = 6u; /* HS_InScene | HS_InDisplay */
    uint64_t dummy_vb = 0x12345678ULL;
    memcpy(fake_hal + 0x5C, &hal_state, 4);
    memcpy(fake_hal + 0x9DC8, &dummy_vb, 8);

    /* Configure full-screen viewport (0, 0, 1920, 1080) & unclipped scissor (0, 0, 0x3FFF, 0x3FFF) */
    float vp_x = 0.0f, vp_y = 0.0f, vp_w = 1920.0f, vp_h = 1080.0f;
    int32_t sc_l = 0, sc_t = 0, sc_r = 0x3FFF, sc_b = 0x3FFF;
    memcpy(fake_ctx + 0x121E8, &vp_x, 4);
    memcpy(fake_ctx + 0x121EC, &vp_y, 4);
    memcpy(fake_ctx + 0x121F0, &vp_w, 4);
    memcpy(fake_ctx + 0x121F4, &vp_h, 4);
    memcpy(fake_ctx + 0x12200, &sc_l, 4);
    memcpy(fake_ctx + 0x12204, &sc_t, 4);
    memcpy(fake_ctx + 0x12208, &sc_r, 4);
    memcpy(fake_ctx + 0x1220C, &sc_b, 4);

    hud->target_hal = (uint64_t)(uintptr_t)fake_hal;
    hud->ui_enabled = 1;
    for (uint32_t q = 0; q < QNAV_HUD_QUAD_COUNT; q++) {
        hud->quads[q].tex_ui = (uint64_t)(uintptr_t)g_mock_tex_obj;
        hud->quads[q].visible = 1;
        hud->quads[q].cxform_mul[0] = 0.75f;
    }

    typedef void (*render_fn)(void *);
    render_fn rh_fn = (render_fn)(uintptr_t)ren_cave;

    /* Guard 1: HAL+0x5C == 1 (not in scene/display) -> fn_hal_flush runs, NO draw, render_calls == 0 */
    hal_state = 1u;
    memcpy(fake_hal + 0x5C, &hal_state, 4);
    rh_fn(fake_hal);
    assert(g_hal_flush_calls == 1 && g_hal_flush_before_draw == 1);
    assert(hud->quads_drawn == 0 && hud->render_calls == 0 && g_draw_calls == 0);

    /* Guard 2: HAL+0x9DC8 == 0 (null quadVB) -> fn_hal_flush runs, NO draw */
    hal_state = 6u;
    memcpy(fake_hal + 0x5C, &hal_state, 4);
    dummy_vb = 0ULL;
    memcpy(fake_hal + 0x9DC8, &dummy_vb, 8);
    rh_fn(fake_hal);
    assert(g_hal_flush_calls == 2 && hud->quads_drawn == 0 && hud->render_calls == 0 && g_draw_calls == 0);

    /* Guard 3: DRS/sub-viewport (1280x720 on 1920x1080 RT) -> rejected, vp_rejects++ */
    dummy_vb = 0x12345678ULL;
    memcpy(fake_hal + 0x9DC8, &dummy_vb, 8);
    float bad_vp_w = 1280.0f;
    memcpy(fake_ctx + 0x121F0, &bad_vp_w, 4);
    rh_fn(fake_hal);
    assert(hud->vp_rejects == 1 && hud->draw_frames == 0 && g_draw_calls == 0);
    memcpy(fake_ctx + 0x121F0, &vp_w, 4);

    /* Guard 4: Clipped scissor -> rejected, vp_rejects++ */
    int32_t bad_sc_r = 1000;
    memcpy(fake_ctx + 0x12208, &bad_sc_r, 4);
    rh_fn(fake_hal);
    assert(hud->vp_rejects == 2 && hud->draw_frames == 0 && g_draw_calls == 0);
    memcpy(fake_ctx + 0x12208, &sc_r, 4);

    /* Restore full viewport + scissor: draws all 9 quads ONCE (vp_rejects=2 != drawn_frame_id=0) */
    g_hal_flush_calls = 0;
    g_hal_flush_before_draw = 0;
    rh_fn(fake_hal);
    assert(g_hal_flush_calls == 1 && g_hal_flush_before_draw == 1);
    assert(g_draw_calls == 9 && g_blend_calls == 9 && g_raster_calls == 9);
    assert(g_shader_calls == 9 && g_uniform_calls == 18 && g_mvp_calls == 9 && g_vb_calls == 9 && g_flush_calls == 9);
    assert(hud->quads_drawn == 9 && hud->draw_frames == 1 && hud->last_rt_w == 1920 && hud->last_rt_h == 1080);
    assert(g_last_mul == 0.75f);
    assert(fake_hal[0x12A8] == 1); /* init guard ran */

    /* Second full-screen pass with SAME vp_rejects MUST NOT double-draw (prevents 11x alpha stacking!). */
    rh_fn(fake_hal);
    assert(g_hal_flush_calls == 2);
    assert(g_draw_calls == 9 && hud->draw_frames == 1);

    /* Simulate next render frame's DRS/clipped sub-pass advancing vp_rejects -> next valid pass draws ONCE! */
    memcpy(fake_ctx + 0x121F0, &bad_vp_w, 4);
    rh_fn(fake_hal);
    assert(hud->vp_rejects == 3 && g_draw_calls == 9);
    memcpy(fake_ctx + 0x121F0, &vp_w, 4);
    hud->game_frame_id++;
    rh_fn(fake_hal);
    assert(hud->passes_per_frame == 2);
    assert(g_draw_calls == 18 && hud->draw_frames == 2);

    /* Small render target (<1280x720) -> skipped cleanly */
    rw = 512; rh = 512;
    memcpy(fake_tex + 0x38, &rw, 2);
    memcpy(fake_tex + 0x3A, &rh, 2);
    hud->game_frame_id++;
    rh_fn(fake_hal);
    assert(g_draw_calls == 18);

    free(fake_hal);
    free(fake_ctx);
    free(fake_rt);
    free(fake_tex);
}

static int      g_own_fn_calls = 0;
static uint64_t g_own_arg_addr = 0;
static uint32_t g_own_arg_sz = 0, g_own_arg_prot = 0, g_own_arg_flags = 0;
static int64_t  g_own_arg_fd = 0;
static uint64_t g_own_arg_off = 0;
static uint64_t mock_own_fn(uint64_t addr, uint64_t sz, uint64_t prot, uint64_t flags, int64_t fd, uint64_t off) {
    g_own_fn_calls++;
    g_own_arg_addr  = addr;
    g_own_arg_sz    = (uint32_t)sz;
    g_own_arg_prot  = (uint32_t)prot;
    g_own_arg_flags = (uint32_t)flags;
    g_own_arg_fd    = fd;
    g_own_arg_off   = off;
    return addr;
}

static void test_own_loader(unsigned char *mem) {
    unsigned char *loader_dst = mem + 0x2000;
    struct qnav_own_req *req = (struct qnav_own_req *)(mem + 0xA000);
    memset(req, 0, sizeof *req);
    assert(qnav_patch_cave_multi(loader_dst, OWN_LOADER_CAVE, OWN_LOADER_LEN,
                                 OWN_LOADER_REL_COUNT, OWN_LOADER_REL_OFFS, OWN_LOADER_REL_ADDENDS,
                                 (uint64_t)(uintptr_t)loader_dst, (uint64_t)(uintptr_t)req));
    req->orig_pad  = (uint64_t)(uintptr_t)mock_orig_pad;
    req->fn_call   = (uint64_t)(uintptr_t)mock_own_fn;
    req->map_addr  = 0xED00000ULL;
    req->map_res   = 0;
    req->req       = 1u;
    req->prot      = 7u;
    req->map_sz    = QNAV_OWN_SZ;
    req->map_flags = 0x5012u;

    g_own_fn_calls = 0;
    g_mock_pad_btn = QNAV_BTN_L2;
    g_mock_l2 = 200u;
    g_mock_r2 = 0u;
    uint8_t pdata[16];
    memset(pdata, 0, sizeof pdata);
    int (*lf)(int32_t, uint8_t *) = (int (*)(int32_t, uint8_t *))(uintptr_t)loader_dst;

    /* First call runs fn_call once with exact mmap args and tail-jumps to orig_pad transparently. */
    assert(lf(3, pdata) == 0);
    assert(g_own_fn_calls == 1);
    assert(g_own_arg_addr == 0xED00000ULL);
    assert(g_own_arg_sz == QNAV_OWN_SZ);
    assert(g_own_arg_prot == 7u);
    assert(g_own_arg_flags == 0x5012u);
    assert(g_own_arg_fd == -1);
    assert(g_own_arg_off == 0u);
    assert(req->req == 2u);
    assert(req->map_res == 0xED00000ULL);
    uint32_t got_btn = 0;
    memcpy(&got_btn, pdata, 4);
    assert(got_btn == QNAV_BTN_L2 && pdata[8] == 200u);

    /* Second call skips fn_call completely and still passes through to orig_pad. */
    g_mock_pad_btn = QNAV_BTN_R2;
    g_mock_l2 = 0u;
    g_mock_r2 = 180u;
    assert(lf(3, pdata) == 0);
    assert(g_own_fn_calls == 1);
    memcpy(&got_btn, pdata, 4);
    assert(got_btn == QNAV_BTN_R2 && pdata[9] == 180u);
}

int main(void) {
    g_orig_filter.ptr = (uint64_t)(uintptr_t)g_filter_cats;

    size_t map_sz = 65536;
    uint8_t *mem = mmap(NULL, map_sz, PROT_READ | PROT_WRITE | PROT_EXEC,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(mem != MAP_FAILED);
    memset(mem, 0, map_sz);

    uint8_t *pad_cave = mem + 0x1000;
    uint8_t *qn_cave  = mem + 0x2000;
    struct qnav_ctrl *ctrl = (struct qnav_ctrl *)(mem + 0x8000);

    assert(qnav_patch_cave_multi(pad_cave, PAD_HOOK_CAVE, PAD_HOOK_LEN,
                                 PAD_HOOK_REL_COUNT, PAD_HOOK_REL_OFFS, PAD_HOOK_REL_ADDENDS,
                                 (uint64_t)(uintptr_t)pad_cave, (uint64_t)(uintptr_t)ctrl));
    assert(qnav_patch_cave_multi(qn_cave, QNAV_HOOK_CAVE, QNAV_HOOK_LEN,
                                 QNAV_HOOK_REL_COUNT, QNAV_HOOK_REL_OFFS, QNAV_HOOK_REL_ADDENDS,
                                 (uint64_t)(uintptr_t)qn_cave, (uint64_t)(uintptr_t)ctrl));

    ctrl->magic = QNAV_CTRL_MAGIC;
    ctrl->version = QNAV_CTRL_ABI_VER;
    ctrl->orig_pad = (uint64_t)(uintptr_t)mock_orig_pad;
    ctrl->orig_foreach = (uint64_t)(uintptr_t)mock_orig_foreach;
    ctrl->orig_cb = (uint64_t)(uintptr_t)mock_orig_cb;
    ctrl->pad_active = 1;
    ctrl->mask_buttons = QNAV_BTN_MASK_IDLE;
    ctrl->primary_handle = -1;
    ctrl->qn_state_addr = (uint64_t)(uintptr_t)&g_mock_qn_state;
    ctrl->allow_all_filter.is_blacklist = 1;

    /* 1) Pad hook test */
    typedef int (*pad_fn)(int32_t, uint8_t *);
    pad_fn ph = (pad_fn)(uintptr_t)pad_cave;
    uint8_t pdata[32];
    memset(pdata, 0, sizeof pdata);
    g_mock_pad_btn = QNAV_BTN_R2 | QNAV_BTN_CROSS | QNAV_BTN_TOUCHPAD | QNAV_BTN_TRIANGLE | 0x00000800u;
    g_mock_l2 = 12;
    g_mock_r2 = 220;
    assert(ph(1, pdata) == 0);
    assert(ctrl->pad_calls == 1);
    assert(ctrl->raw_buttons == g_mock_pad_btn);
    assert(ctrl->raw_r2 == 220);
    uint32_t out_btn = 0;
    memcpy(&out_btn, pdata, 4);
    assert(out_btn == (QNAV_BTN_TRIANGLE | 0x00000800u)); /* Triangle left FREE & unmasked! */
    assert(pdata[8] == 0 && pdata[9] == 0);

    /* 2) Mock blips */
    memset(g_blips, 0, sizeof g_blips);
    memset(g_p68, 0, sizeof g_p68);
    g_p68[0].f5c = 0.0f; g_p68[0].b64 = 16; /* hidden ATM idx=993 */
    g_p68[1].f5c = 0.7f; g_p68[1].b64 = 0;  /* visible Mission idx=15 (in vanilla whitelist) */
    g_p68[2].f5c = 0.2f; g_p68[2].b64 = 16; /* OOB idx=3500 (not in whitelist) */
    g_p68[3].f5c = 1.0f; g_p68[3].b64 = 0;  /* Marked Destination idx=29 */
    g_p68[4].f5c = 1.0f; g_p68[4].b64 = 0;  /* Waypoint idx=40 */
    g_p68[5].f5c = 1.0f; g_p68[5].b64 = 0;  /* Player blip (with non-null p68) idx=1 */

    g_blips[0].p68 = &g_p68[0]; g_blips[0].i94 = -25;  g_blips[0].cat = 0x52262ADBu; g_blips[0].handle = (993u << 8) | 0u;
    g_blips[1].p68 = &g_p68[1]; g_blips[1].i94 = -100; g_blips[1].cat = 0xFC265F46u; g_blips[1].handle = (15u << 8) | 1u;
    g_blips[2].p68 = NULL;      g_blips[2].i94 = -25;  g_blips[2].cat = 0x11111111u; g_blips[2].handle = (223u << 8) | 2u;
    g_blips[3].p68 = &g_p68[2]; g_blips[3].i94 = -25;  g_blips[3].cat = 0x3DDBBB72u; g_blips[3].handle = (3500u << 8) | 3u;
    g_blips[4].p68 = &g_p68[3]; g_blips[4].i94 = -100; g_blips[4].cat = QNAV_CAT_MARKED_DEST; g_blips[4].handle = (29u << 8) | 4u;
    g_blips[5].p68 = &g_p68[4]; g_blips[5].i94 = -100; g_blips[5].cat = QNAV_CAT_WAYPOINT;    g_blips[5].handle = (40u << 8) | 5u;
    g_blips[6].p68 = NULL;      g_blips[6].i94 = -100; g_blips[6].cat = QNAV_CAT_PLAYER;      g_blips[6].handle = (0u << 8) | 6u;
    g_blips[7].p68 = &g_p68[5]; g_blips[7].i94 = -100; g_blips[7].cat = QNAV_CAT_PLAYER;      g_blips[7].handle = (1u << 8) | 7u;

    typedef void (*foreach_fn)(void *, void *, cb_fn, uint32_t);
    foreach_fn qh = (foreach_fn)(uintptr_t)qn_cave;
    struct mock_ctx ctx = { {0}, &g_orig_filter };

    /* 3) state == 0 passes straight through untouched */
    ctrl->allowed_bitset[993u >> 3] |= (uint8_t)(1u << (993u & 7u));
    ctrl->allowed_bitset[1u >> 3]   |= (uint8_t)(1u << (1u & 7u)); /* even if allowed, Player MUST be skipped! */
    ctrl->edge_arrows = 1;
    ctrl->overlay_vanilla = 0;
    ctrl->filter_active = 1;
    g_mock_qn_state = 0;
    g_cb_calls = 0;
    qh(NULL, &ctx, mock_orig_cb, QNAV_LAYER_QUICKNAV);
    assert(g_cb_calls == 8);
    assert(g_seen_filter == &g_orig_filter);
    assert(g_seen_b64[0] == 16 && g_seen_b64[1] == 0);
    assert(ctrl->shown_calls == 0 && ctrl->hidden_calls == 0);

    /* 4) Exclusive mode (overlay_vanilla == 0): ATM shown (-100), Mission hidden, Marked & Waypoint preserved,
     *    p68==NULL (slot 2) and Player blips (slots 6, 7) completely SKIPPED without calling orig_cb! */
    memset(g_seen_b64, 0xAA, sizeof g_seen_b64);
    g_mock_qn_state = 4;
    g_cb_calls = 0;
    qh(NULL, &ctx, mock_orig_cb, QNAV_LAYER_QUICKNAV);
    assert(g_cb_calls == 5);
    assert(g_seen_filter == &ctrl->allow_all_filter);
    assert(ctx.filter_ptr == &g_orig_filter);
    assert(ctrl->saved_filter_ptr == 0);
    assert(g_seen_b64[0] == 0 && g_seen_f5c[0] == 1.0f && g_seen_i94[0] == -100);
    assert(g_seen_b64[1] == 16);
    assert(g_seen_b64[2] == 0xAA); /* p68 == NULL skipped */
    assert(g_seen_b64[3] == 16);
    assert(g_seen_b64[4] == 0 && g_seen_i94[4] == -100);
    assert(g_seen_b64[5] == 0 && g_seen_i94[5] == -100);
    assert(g_seen_b64[6] == 0xAA); /* Player blip (p68 == NULL) skipped */
    assert(g_seen_b64[7] == 0xAA); /* Player blip (non-null p68) skipped even when in bitset */
    assert(ctrl->shown_calls == 1 && ctrl->hidden_calls == 2);

    /* 5) Overlay mode with WHITELIST (is_blacklist == 0, contains Mission 0xFC265F46):
     *    ATM forced visible (b64=0, f5c=1.0), Mission passes UNTOUCHED (b64=0, f5c=0.7), OOB food hidden (b64=16)! */
    ctrl->overlay_vanilla = 1;
    ctrl->shown_calls = 0;
    ctrl->hidden_calls = 0;
    g_orig_filter.is_blacklist = 0;
    qh(NULL, &ctx, mock_orig_cb, QNAV_LAYER_QUICKNAV);
    assert(ctx.filter_ptr == &g_orig_filter);
    assert(ctrl->saved_filter_ptr == 0);
    assert(g_seen_b64[0] == 0 && g_seen_f5c[0] == 1.0f && g_seen_i94[0] == -100);
    assert(g_seen_b64[1] == 0 && g_seen_f5c[1] == 0.7f && g_seen_i94[1] == -100); /* untouched! */
    assert(g_seen_b64[3] == 16); /* not in bitset, not in whitelist -> hidden */
    assert(ctrl->shown_calls == 1 && ctrl->hidden_calls == 1);

    /* 6) Overlay mode with BLACKLIST (is_blacklist == 1, blocks Mission 0xFC265F46):
     *    ATM forced visible, Mission hidden, OOB food passes UNTOUCHED (b64=16, f5c=0.2)! */
    ctrl->shown_calls = 0;
    ctrl->hidden_calls = 0;
    g_orig_filter.is_blacklist = 1;
    qh(NULL, &ctx, mock_orig_cb, QNAV_LAYER_QUICKNAV);
    assert(ctx.filter_ptr == &g_orig_filter);
    assert(ctrl->saved_filter_ptr == 0);
    assert(g_seen_b64[0] == 0 && g_seen_f5c[0] == 1.0f);
    assert(g_seen_b64[1] == 16); /* blacklisted -> hidden */
    assert(g_seen_b64[3] == 16 && g_seen_f5c[3] == 0.2f); /* untouched vanilla pass! */
    assert(ctrl->shown_calls == 1 && ctrl->hidden_calls == 1);

    /* Originals 100% restored */
    assert(g_p68[0].b64 == 16 && g_p68[0].f5c == 0.0f && g_blips[0].i94 == -25);
    assert(g_p68[1].b64 == 0  && g_p68[1].f5c == 0.7f && g_blips[1].i94 == -100);

    /* edge_arrows == 0 -> ATM uses -25 */
    ctrl->edge_arrows = 0;
    qh(NULL, &ctx, mock_orig_cb, QNAV_LAYER_QUICKNAV);
    assert(g_seen_i94[0] == -25);

    test_hud_and_render_hook(mem);
    test_own_loader(mem);

    munmap(mem, map_sz);
    printf("hooks_test: PASS\n");
    return 0;
}
