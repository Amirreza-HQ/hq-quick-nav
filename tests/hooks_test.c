#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#include "qnav_ctrl.h"
#include "cave_find.h"
#include "pad_hook_cave.h"
#include "qnav_hook_cave.h"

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

static struct mock_blip g_blips[6];
static struct mock_p68  g_p68[5];
static uint32_t g_filter_cats[1] = { 0xFC265F46u }; /* Mission cat */
static struct qnav_filter_set g_orig_filter = { 1, 1, 0ULL, 0, {0} };
static int32_t g_mock_qn_state = 0;

static uint8_t  g_seen_b64[6];
static float    g_seen_f5c[6];
static int32_t  g_seen_i94[6];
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
    return 1;
}

typedef uint8_t (*cb_fn)(void *, void *);
static void mock_orig_foreach(void *mgr, void *ctx, cb_fn cb, uint32_t layer) {
    (void)mgr;
    (void)layer;
    for (int i = 0; i < 6; i++)
        cb(ctx, &g_blips[i]);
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

    g_blips[0].p68 = &g_p68[0]; g_blips[0].i94 = -25;  g_blips[0].cat = 0x52262ADBu; g_blips[0].handle = (993u << 8) | 0u;
    g_blips[1].p68 = &g_p68[1]; g_blips[1].i94 = -100; g_blips[1].cat = 0xFC265F46u; g_blips[1].handle = (15u << 8) | 1u;
    g_blips[2].p68 = NULL;      g_blips[2].i94 = -25;  g_blips[2].cat = 0x11111111u; g_blips[2].handle = (223u << 8) | 2u;
    g_blips[3].p68 = &g_p68[2]; g_blips[3].i94 = -25;  g_blips[3].cat = 0x3DDBBB72u; g_blips[3].handle = (3500u << 8) | 3u;
    g_blips[4].p68 = &g_p68[3]; g_blips[4].i94 = -100; g_blips[4].cat = QNAV_CAT_MARKED_DEST; g_blips[4].handle = (29u << 8) | 4u;
    g_blips[5].p68 = &g_p68[4]; g_blips[5].i94 = -100; g_blips[5].cat = QNAV_CAT_WAYPOINT;    g_blips[5].handle = (40u << 8) | 5u;

    typedef void (*foreach_fn)(void *, void *, cb_fn, uint32_t);
    foreach_fn qh = (foreach_fn)(uintptr_t)qn_cave;
    struct mock_ctx ctx = { {0}, &g_orig_filter };

    /* 3) state == 0 passes straight through untouched */
    ctrl->allowed_bitset[993u >> 3] |= (uint8_t)(1u << (993u & 7u));
    ctrl->edge_arrows = 1;
    ctrl->overlay_vanilla = 0;
    ctrl->filter_active = 1;
    g_mock_qn_state = 0;
    g_cb_calls = 0;
    qh(NULL, &ctx, mock_orig_cb, QNAV_LAYER_QUICKNAV);
    assert(g_cb_calls == 6);
    assert(g_seen_filter == &g_orig_filter);
    assert(g_seen_b64[0] == 16 && g_seen_b64[1] == 0);
    assert(ctrl->shown_calls == 0 && ctrl->hidden_calls == 0);

    /* 4) Exclusive mode (overlay_vanilla == 0): ATM shown (-100), Mission hidden, Marked & Waypoint preserved */
    g_mock_qn_state = 4;
    g_cb_calls = 0;
    qh(NULL, &ctx, mock_orig_cb, QNAV_LAYER_QUICKNAV);
    assert(g_cb_calls == 6);
    assert(g_seen_filter == &ctrl->allow_all_filter);
    assert(ctx.filter_ptr == &g_orig_filter);
    assert(ctrl->saved_filter_ptr == 0);
    assert(g_seen_b64[0] == 0 && g_seen_f5c[0] == 1.0f && g_seen_i94[0] == -100);
    assert(g_seen_b64[1] == 16);
    assert(g_seen_b64[2] == 255);
    assert(g_seen_b64[3] == 16);
    assert(g_seen_b64[4] == 0 && g_seen_i94[4] == -100);
    assert(g_seen_b64[5] == 0 && g_seen_i94[5] == -100);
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

    munmap(mem, map_sz);
    printf("hooks_test: PASS\n");
    return 0;
}
