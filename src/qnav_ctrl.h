#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define QNAV_GAME_BASE          0x400000ULL
#define QNAV_PAD_GOT_RVA        0xA3EA780ULL

/* Dedicated 64 KiB RWX own memory block mapped after eboot.bin (0 bytes in .text / .bss!).
 * eboot.bin ends at 0xE7C8000; VI-Patch uses 0xE800000..0xE840000; 0xE900000..0xE910000 is
 * dedicated to HQ Quick Nav and sits well within x86-64 rel32 reach (+/-2 GiB). */
/* v1.1.0 static layout: all data in the reserved eboot .bss tail (verified zero gap),
 * code in permanent .text padding caves. No runtime mmap, no temporary GOT trampolines. */
#define QNAV_BSS_GXT_RVA        0xE7C7600ULL  /* 0x600..0x700 : GXT2 "Markers" buffer (256 B) */
#define QNAV_BSS_CTRL_RVA       0xE7C7800ULL  /* 0x800..0xAA0 : struct qnav_ctrl (+ allowed bitset @ +0x100) */
#define QNAV_BSS_BITSET_RVA     0xE7C7900ULL
#define QNAV_BSS_HUD_RVA        0xE7C7AC0ULL  /* 0xAC0..0xF90 : struct qnav_hud_blk (0x4D0) */
#define QNAV_OWN_RVA            0xE900000ULL  /* legacy (unused) */
#define QNAV_OWN_SZ             0x10000u   /* 64 KiB (4 x 16 KiB PS5 pages) */
#define QNAV_OWN_PAD_OFF        0x0000ULL  /* 512 B: pad_hook */
#define QNAV_OWN_QN_OFF         0x0200ULL  /* 1536 B: qnav_hook */
#define QNAV_OWN_RENDER_OFF     0x0800ULL  /* 2048 B: render_hook */
#define QNAV_OWN_CTRL_OFF       0x1000ULL  /* struct qnav_ctrl */
#define QNAV_OWN_BITSET_OFF     0x1100ULL
#define QNAV_OWN_HUD_OFF        0x1400ULL  /* struct qnav_hud_blk */
#define QNAV_OWN_GXT_OFF        0x1C00ULL  /* GXT2 "Markers" buffer */
#define QNAV_OWN_EXEC_OFF       0xF000ULL  /* temporary 6-byte exec test stub */

#define QNAV_OWN_PAD_RVA        (QNAV_OWN_RVA + QNAV_OWN_PAD_OFF)
#define QNAV_OWN_QN_RVA         (QNAV_OWN_RVA + QNAV_OWN_QN_OFF)
#define QNAV_OWN_RENDER_RVA     (QNAV_OWN_RVA + QNAV_OWN_RENDER_OFF)
#define QNAV_CTRL_RVA           (QNAV_OWN_RVA + QNAV_OWN_CTRL_OFF)
#define QNAV_BITSET_RVA         (QNAV_OWN_RVA + QNAV_OWN_BITSET_OFF)
#define QNAV_BITSET_BYTES       416u
#define QNAV_HUD_RVA            (QNAV_OWN_RVA + QNAV_OWN_HUD_OFF)
#define QNAV_HUD_MAX_BYTES      0x540u
#define QNAV_GXT_BUF_MARKERS_RVA (QNAV_OWN_RVA + QNAV_OWN_GXT_OFF)
#define QNAV_OWN_EXEC_TEST_RVA  (QNAV_OWN_RVA + QNAV_OWN_EXEC_OFF)
#define QNAV_PROMPT_CAP         256u

/* Temporary .bss range for one-shot own_loader.S request block (cleared after ~16 ms). */
#define QNAV_TMP_BSS_LO         0xE7C5520ULL
#define QNAV_TMP_BSS_HI         0xE7C5800ULL
#define QNAV_TMP_BSS_PREF       0xE7C5780ULL
#define QNAV_TMP_BSS_WIDE_LO    0xE7C54F0ULL
#define QNAV_TMP_BSS_WIDE_HI    0xE7C7FD0ULL

/* Legacy v0.10.x .bss tail addresses (checked ONLY for one-time migration cleanup). */
#define QNAV_LEGACY_GXT_RVA     0xE7C7600ULL
#define QNAV_LEGACY_CTRL_RVA    0xE7C7800ULL
#define QNAV_LEGACY_HUD_RVA     0xE7C7AC0ULL
#define QNAV_LEGACY_END_RVA     0xE7C7F90ULL

#define QNAV_CTRL_MAGIC         0x56414E51u /* "QNAV" */
#define QNAV_CTRL_ABI_VER       4u
#define QNAV_HUD_MAGIC          0x44554851u /* "QHUD" */
#define QNAV_HUD_ABI_VER        5u

#define QNAV_HUD_QUAD_COUNT     9u
#define QNAV_HUD_TEX_COUNT      3u
#define QNAV_HUD_WHEEL_W        1024u
#define QNAV_HUD_WHEEL_H        1024u
#define QNAV_HUD_ATLAS_W        1024u
#define QNAV_HUD_ATLAS_H        1024u
#define QNAV_HUD_HUB_W          512u
#define QNAV_HUD_HUB_H          512u

/* Verified GTA VI PPSA38500 01.002.001 Scaleform HAL & GPU draw addresses */
#define QNAV_HAL_A_RVA          0xAF8D9F0ULL
#define QNAV_HAL_B_RVA          0xAF8D9F8ULL
#define QNAV_HAL_VT_RVA         0xA3E60E0ULL
#define QNAV_TM_VT_RVA          0xA3E59A8ULL
#define QNAV_TEX_VT_RVA         0xA3E5C50ULL

#define QNAV_FLUSH_CALL_ADDR    0x00913490ULL
#define QNAV_FLUSH_CALL_RVA     (QNAV_FLUSH_CALL_ADDR - QNAV_GAME_BASE)
#define QNAV_FN_HAL_FLUSH       0x009126D0ULL
#define QNAV_GRC_FMT_LINEAR_RGBA8 0x1C010001u /* DXGI_FORMAT_R8G8B8A8_UNORM (0x1C) linear */
#define QNAV_FN_RAWIMAGE_CREATE 0x092E1900ULL
#define QNAV_FN_TM_CREATE_TEX   0x092F1290ULL
#define QNAV_FN_APPLY_BLEND     0x090F7DA0ULL
#define QNAV_FN_APPLY_RASTER    0x090F7DF0ULL
#define QNAV_FN_SET_SHADER      0x01E238B0ULL
#define QNAV_FN_SET_UNIFORM     0x01E1F600ULL
#define QNAV_FN_SET_MVP_TEX     0x091086D0ULL
#define QNAV_FN_SET_QUAD_VB     0x090F7E40ULL
#define QNAV_FN_DRAW_PRIM       0x01E1F3F0ULL
#define QNAV_FN_CACHE_FLUSH     0x01E1F4E0ULL

#define QNAV_CAT_MARKED_DEST    0xE2C1401Bu
#define QNAV_CAT_WAYPOINT       0xD7CB96B5u
#define QNAV_CAT_PLAYER         0x9671E988u

#define QNAV_LAYER_QUICKNAV     0xC06E0B70u
#define QNAV_MAX_BLIPS          3300u
#define QNAV_BLIP_STRIDE        0x150u

#define QNAV_GLOBAL_QN_CTRL     0x0B3AB5C0ULL
#define QNAV_POI_MGR_ADDR       0x0B3940A0ULL
#define QNAV_BLIP_MGR_PTR       0x0EB6F508ULL
#define QNAV_BLIP_POOL_PTR      0x0EB69488ULL

/* Live player vehicle detection (static eboot.bin .bss globals on 01.002.001) */
#define QNAV_RADIO_OBJ_RVA      0xDCEC6C0ULL
#define QNAV_RADIO_CUR_VEH_OFF  0xF98ULL
#define QNAV_RADIO_LAST_VEH_OFF 0xFA0ULL
#define QNAV_VEH_ECS_NCOMP_ADDR 0x0E0DBC74ULL
#define QNAV_VEH_ECS_MAP_ADDR   0x0E0DBC80ULL
#define QNAV_VEH_ECS_POOL_ADDR  0x0E0DBC90ULL
#define QNAV_VEH_TYPE_MASK      0x003E0000u
#define QNAV_VEH_TYPE_VAL       0x00040000u
#define QNAV_VEH_COMP_MODEL     0x17u
#define QNAV_VEH_MODEL_HASH_OFF 0x18ULL
#define QNAV_VEH_POS_PTR_OFF    0xF0ULL /* CVehicle+0xF0 -> ptr to world float[3] */

#define QNAV_FOREACH_CALL_ADDR  0x090DB83DULL
#define QNAV_FOREACH_CALL_RVA   (QNAV_FOREACH_CALL_ADDR - QNAV_GAME_BASE)
#define QNAV_ORIG_FOREACH_ADDR  0x09068D30ULL
#define QNAV_ORIG_CB_ADDR       0x090DB860ULL

#define QNAV_GXT_BANK_BASE      0x80616400000ULL
#define QNAV_GXT_BANK_VTABLE    0xA64E430ULL
#define QNAV_GXT_TXT_CLASS      0xA7B7D20ULL
#define QNAV_GXT_OBJ_CYCLE      0x8061676AAB0ULL
#define QNAV_GXT_BUF_CAP         256u

/* Verified GTA VI 01.002.001 GXT2 prompt objects for Quick Nav "Markers" ([L1][R1]) row. */
#define QNAV_GXT_MARKERS_COUNT   2u
static const uint64_t QNAV_GXT_MARKERS_OBJS[QNAV_GXT_MARKERS_COUNT] = {
    0x80616762670ULL, /* "Markers" */
    0x8061677f690ULL, /* "Markers" */
};

/* DualSense button masks in scePadReadState */
#define QNAV_BTN_DOWN           0x00000040u
#define QNAV_BTN_L2             0x00000100u
#define QNAV_BTN_R2             0x00000200u
#define QNAV_BTN_TRIANGLE       0x00001000u
#define QNAV_BTN_CROSS          0x00004000u
#define QNAV_BTN_TOUCHPAD       0x00100000u /* SCE_PAD_BUTTON_TOUCH_PAD */
#define QNAV_BTN_MASK_IDLE      (QNAV_BTN_L2 | QNAV_BTN_R2 | QNAV_BTN_CROSS | QNAV_BTN_TOUCHPAD)
#define QNAV_TRIGGER_THRESH     96u   /* Press threshold (~38% pull — ignores accidental brushes) */
#define QNAV_TRIGGER_RELEASE    64u   /* Release threshold (~25% pull — fast double-tap re-arm) */

struct qnav_filter_set {
    uint32_t cap;
    uint32_t cnt;
    uint64_t ptr;
    uint8_t  is_blacklist;
    uint8_t  pad[7];
};

/* One-shot request block used by src/cave/own_loader.S during startup only. */
struct qnav_own_req {
    uint64_t orig_pad;   /* +0x00 */
    uint64_t fn_call;    /* +0x08 */
    uint64_t map_addr;   /* +0x10 */
    uint64_t map_res;    /* +0x18 */
    uint32_t req;        /* +0x20: 1=asked, 3=running, 2=done */
    uint32_t prot;       /* +0x24 */
    uint32_t map_sz;     /* +0x28 */
    uint32_t map_flags;  /* +0x2C */
};

_Static_assert(sizeof(struct qnav_own_req) == 0x30, "qnav_own_req size");
_Static_assert(offsetof(struct qnav_own_req, orig_pad)  == 0x00, "own.orig_pad");
_Static_assert(offsetof(struct qnav_own_req, fn_call)   == 0x08, "own.fn_call");
_Static_assert(offsetof(struct qnav_own_req, map_addr)  == 0x10, "own.map_addr");
_Static_assert(offsetof(struct qnav_own_req, map_res)   == 0x18, "own.map_res");
_Static_assert(offsetof(struct qnav_own_req, req)       == 0x20, "own.req");
_Static_assert(offsetof(struct qnav_own_req, prot)      == 0x24, "own.prot");
_Static_assert(offsetof(struct qnav_own_req, map_sz)    == 0x28, "own.map_sz");
_Static_assert(offsetof(struct qnav_own_req, map_flags) == 0x2C, "own.map_flags");

/* Shared control block inside dedicated own block (QNAV_CTRL_RVA). */
struct qnav_ctrl {
    uint32_t magic;            /* +0x00 */
    uint32_t version;          /* +0x04 */
    uint32_t filter_active;    /* +0x08 */
    uint32_t edge_arrows;      /* +0x0C */
    uint64_t orig_foreach;     /* +0x10 */
    uint64_t orig_cb;          /* +0x18 */
    uint64_t orig_pad;         /* +0x20 */
    uint64_t pad_cave_rva;     /* +0x28 */
    uint64_t qn_cave_rva;      /* +0x30 */
    uint32_t pad_active;       /* +0x38 */
    uint32_t mask_buttons;     /* +0x3C */
    uint64_t foreach_calls;    /* +0x40 */
    uint32_t shown_calls;      /* +0x48 */
    uint32_t hidden_calls;     /* +0x4C */
    uint32_t raw_buttons;      /* +0x50 */
    uint32_t raw_seq;          /* +0x54 */
    uint8_t  raw_l2;           /* +0x58 */
    uint8_t  raw_r2;           /* +0x59 */
    uint8_t  pad5a[2];         /* +0x5A */
    int32_t  primary_handle;   /* +0x5C */
    uint64_t pad_calls;        /* +0x60 */
    uint64_t qn_state_addr;    /* +0x68: pointer to *(0x0B3AB5C0) + 0x10 */
    uint32_t overlay_vanilla;  /* +0x70: 1 = overlay allowed_bitset on top of vanilla Quick Nav */
    uint32_t pad74;            /* +0x74 */
    uint64_t saved_filter_ptr; /* +0x78: original ctx->filter_ptr saved during ForEachBlip */
    struct qnav_filter_set allow_all_filter; /* +0x80..0x97 */
    uint64_t hud_addr;         /* +0x98: pointer to struct qnav_hud_blk (0 = disabled) */
    uint32_t l2_edges;         /* +0xA0: monotonic rising-edge counter for L2 (from pad_hook.S) */
    uint32_t r2_edges;         /* +0xA4: monotonic rising-edge counter for R2 (from pad_hook.S) */
    uint8_t  l2_state;         /* +0xA8: latched L2 hysteresis state (0/1) */
    uint8_t  r2_state;         /* +0xA9: latched R2 hysteresis state (0/1) */
    uint8_t  padAA[2];         /* +0xAA..0xAB */
    uint8_t  reservedAC[0x54]; /* +0xAC..0xFF */
    uint8_t  allowed_bitset[QNAV_BITSET_BYTES]; /* +0x100..0x29F */
};

_Static_assert(offsetof(struct qnav_ctrl, magic)            == 0x00, "magic");
_Static_assert(offsetof(struct qnav_ctrl, version)          == 0x04, "version");
_Static_assert(offsetof(struct qnav_ctrl, filter_active)    == 0x08, "filter_active");
_Static_assert(offsetof(struct qnav_ctrl, edge_arrows)      == 0x0C, "edge_arrows");
_Static_assert(offsetof(struct qnav_ctrl, orig_foreach)     == 0x10, "orig_foreach");
_Static_assert(offsetof(struct qnav_ctrl, orig_cb)          == 0x18, "orig_cb");
_Static_assert(offsetof(struct qnav_ctrl, orig_pad)         == 0x20, "orig_pad");
_Static_assert(offsetof(struct qnav_ctrl, pad_cave_rva)     == 0x28, "pad_cave_rva");
_Static_assert(offsetof(struct qnav_ctrl, qn_cave_rva)      == 0x30, "qn_cave_rva");
_Static_assert(offsetof(struct qnav_ctrl, pad_active)       == 0x38, "pad_active");
_Static_assert(offsetof(struct qnav_ctrl, mask_buttons)     == 0x3C, "mask_buttons");
_Static_assert(offsetof(struct qnav_ctrl, foreach_calls)    == 0x40, "foreach_calls");
_Static_assert(offsetof(struct qnav_ctrl, shown_calls)      == 0x48, "shown_calls");
_Static_assert(offsetof(struct qnav_ctrl, hidden_calls)     == 0x4C, "hidden_calls");
_Static_assert(offsetof(struct qnav_ctrl, raw_buttons)      == 0x50, "raw_buttons");
_Static_assert(offsetof(struct qnav_ctrl, raw_seq)          == 0x54, "raw_seq");
_Static_assert(offsetof(struct qnav_ctrl, raw_l2)           == 0x58, "raw_l2");
_Static_assert(offsetof(struct qnav_ctrl, raw_r2)           == 0x59, "raw_r2");
_Static_assert(offsetof(struct qnav_ctrl, primary_handle)   == 0x5C, "primary_handle");
_Static_assert(offsetof(struct qnav_ctrl, pad_calls)        == 0x60, "pad_calls");
_Static_assert(offsetof(struct qnav_ctrl, qn_state_addr)    == 0x68, "qn_state_addr");
_Static_assert(offsetof(struct qnav_ctrl, overlay_vanilla)  == 0x70, "overlay_vanilla");
_Static_assert(offsetof(struct qnav_ctrl, saved_filter_ptr) == 0x78, "saved_filter_ptr");
_Static_assert(offsetof(struct qnav_ctrl, allow_all_filter) == 0x80, "allow_all_filter");
_Static_assert(offsetof(struct qnav_ctrl, hud_addr)         == 0x98, "hud_addr");
_Static_assert(offsetof(struct qnav_ctrl, l2_edges)         == 0xA0, "l2_edges");
_Static_assert(offsetof(struct qnav_ctrl, r2_edges)         == 0xA4, "r2_edges");
_Static_assert(offsetof(struct qnav_ctrl, l2_state)         == 0xA8, "l2_state");
_Static_assert(offsetof(struct qnav_ctrl, r2_state)         == 0xA9, "r2_state");
_Static_assert(offsetof(struct qnav_ctrl, allowed_bitset)   == 0x100, "allowed_bitset");
_Static_assert(offsetof(struct qnav_filter_set, is_blacklist) == 0x10, "is_blacklist");

/* Compact 16-byte aligned GPU quad (0x70 bytes each; 9 quads = 0x3F0 bytes). */
struct qnav_hud_quad {
    float    mvp[8];        /* +0x00: [a, b, 0, tx, c, d, 0, ty] */
    float    uv[8];         /* +0x20: [su, 0, 0, u0, 0, sv, 0, v0] */
    float    cxform_mul[4]; /* +0x40: premultiplied [r, g, b, a] */
    float    cxform_add[4]; /* +0x50: [0, 0, 0, 0] */
    uint64_t tex_ui;        /* +0x60: Scaleform UI texture ptr */
    uint32_t visible;       /* +0x68 */
    uint32_t pad;           /* +0x6C */
};

/* Shared HUD render & texture-creation IPC block inside dedicated own block (QNAV_HUD_RVA). */
struct qnav_hud_blk {
    uint32_t magic;              /* +0x00 */
    uint32_t version;            /* +0x04 */
    uint32_t ui_enabled;         /* +0x08 */
    uint32_t tex_req;            /* +0x0C: 1=create RawImage, 3=create Texture */
    uint32_t tex_done;           /* +0x10: 1=img ready, 3=tex ready, 4=err */
    uint32_t tex_w;              /* +0x14 */
    uint32_t tex_h;              /* +0x18 */
    uint32_t pad0;               /* +0x1C */
    uint64_t tex_img;            /* +0x20 */
    uint64_t tex_tm;             /* +0x28 */
    uint64_t tex_pthread_create; /* +0x30 */
    uint64_t tex_ui;             /* +0x38 */
    uint64_t render_cave_rva;    /* +0x40 */
    uint64_t target_hal;         /* +0x48: 0 = any HAL */

    /* Callable engine pointers (mockable in host hooks_test.c) */
    uint64_t fn_rawimage_create; /* +0x50 */
    uint64_t fn_tm_create_tex;   /* +0x58 */
    uint64_t fn_hal_flush;       /* +0x60 */
    uint64_t fn_apply_blend;     /* +0x68 */
    uint64_t fn_apply_raster;    /* +0x70 */
    uint64_t fn_set_shader;      /* +0x78 */
    uint64_t fn_set_uniform;     /* +0x80 */
    uint64_t fn_set_mvp_tex;     /* +0x88 */
    uint64_t fn_set_quad_vb;     /* +0x90 */
    uint64_t fn_draw_prim;       /* +0x98 */
    uint64_t fn_cache_flush;     /* +0xA0 */

    /* Frame dedupe & diagnostics */
    uint32_t game_frame_id;      /* +0xA8 */
    uint32_t drawn_frame_id;     /* +0xAC */
    uint32_t passes_frame_id;    /* +0xB0 */
    uint32_t passes_this_frame;  /* +0xB4 */
    uint32_t passes_per_frame;   /* +0xB8 */
    uint32_t render_calls;       /* +0xBC */
    uint32_t quads_drawn;        /* +0xC0 */
    uint32_t last_rt_w;          /* +0xC4 */
    uint32_t last_rt_h;          /* +0xC8 */
    uint32_t pad_cc;             /* +0xCC */
    uint64_t last_hal;           /* +0xD0 */
    uint32_t vp_rejects;         /* +0xD8: passes rejected by viewport/scissor gate */
    uint32_t draw_frames;        /* +0xDC: full-screen frames that drew wheel quads */

    struct qnav_hud_quad quads[QNAV_HUD_QUAD_COUNT]; /* +0xE0..0x4CF */
};

_Static_assert(sizeof(struct qnav_hud_quad) == 0x70, "qnav_hud_quad size");
_Static_assert(offsetof(struct qnav_hud_quad, mvp)        == 0x00, "quad.mvp");
_Static_assert(offsetof(struct qnav_hud_quad, uv)         == 0x20, "quad.uv");
_Static_assert(offsetof(struct qnav_hud_quad, cxform_mul) == 0x40, "quad.cxform_mul");
_Static_assert(offsetof(struct qnav_hud_quad, cxform_add) == 0x50, "quad.cxform_add");
_Static_assert(offsetof(struct qnav_hud_quad, tex_ui)     == 0x60, "quad.tex_ui");
_Static_assert(offsetof(struct qnav_hud_quad, visible)    == 0x68, "quad.visible");

_Static_assert(offsetof(struct qnav_hud_blk, magic)              == 0x00, "hud.magic");
_Static_assert(offsetof(struct qnav_hud_blk, ui_enabled)         == 0x08, "hud.ui_enabled");
_Static_assert(offsetof(struct qnav_hud_blk, tex_req)            == 0x0C, "hud.tex_req");
_Static_assert(offsetof(struct qnav_hud_blk, tex_done)           == 0x10, "hud.tex_done");
_Static_assert(offsetof(struct qnav_hud_blk, tex_w)              == 0x14, "hud.tex_w");
_Static_assert(offsetof(struct qnav_hud_blk, tex_h)              == 0x18, "hud.tex_h");
_Static_assert(offsetof(struct qnav_hud_blk, tex_img)            == 0x20, "hud.tex_img");
_Static_assert(offsetof(struct qnav_hud_blk, tex_tm)             == 0x28, "hud.tex_tm");
_Static_assert(offsetof(struct qnav_hud_blk, tex_pthread_create) == 0x30, "hud.tex_pthread_create");
_Static_assert(offsetof(struct qnav_hud_blk, tex_ui)             == 0x38, "hud.tex_ui");
_Static_assert(offsetof(struct qnav_hud_blk, render_cave_rva)    == 0x40, "hud.render_cave_rva");
_Static_assert(offsetof(struct qnav_hud_blk, target_hal)         == 0x48, "hud.target_hal");
_Static_assert(offsetof(struct qnav_hud_blk, fn_rawimage_create) == 0x50, "hud.fn_rawimage_create");
_Static_assert(offsetof(struct qnav_hud_blk, fn_tm_create_tex)   == 0x58, "hud.fn_tm_create_tex");
_Static_assert(offsetof(struct qnav_hud_blk, fn_hal_flush)       == 0x60, "hud.fn_hal_flush");
_Static_assert(offsetof(struct qnav_hud_blk, fn_apply_blend)     == 0x68, "hud.fn_apply_blend");
_Static_assert(offsetof(struct qnav_hud_blk, fn_apply_raster)    == 0x70, "hud.fn_apply_raster");
_Static_assert(offsetof(struct qnav_hud_blk, fn_set_shader)      == 0x78, "hud.fn_set_shader");
_Static_assert(offsetof(struct qnav_hud_blk, fn_set_uniform)     == 0x80, "hud.fn_set_uniform");
_Static_assert(offsetof(struct qnav_hud_blk, fn_set_mvp_tex)     == 0x88, "hud.fn_set_mvp_tex");
_Static_assert(offsetof(struct qnav_hud_blk, fn_set_quad_vb)     == 0x90, "hud.fn_set_quad_vb");
_Static_assert(offsetof(struct qnav_hud_blk, fn_draw_prim)       == 0x98, "hud.fn_draw_prim");
_Static_assert(offsetof(struct qnav_hud_blk, fn_cache_flush)     == 0xA0, "hud.fn_cache_flush");
_Static_assert(offsetof(struct qnav_hud_blk, game_frame_id)      == 0xA8, "hud.game_frame_id");
_Static_assert(offsetof(struct qnav_hud_blk, drawn_frame_id)     == 0xAC, "hud.drawn_frame_id");
_Static_assert(offsetof(struct qnav_hud_blk, passes_frame_id)    == 0xB0, "hud.passes_frame_id");
_Static_assert(offsetof(struct qnav_hud_blk, passes_this_frame)  == 0xB4, "hud.passes_this_frame");
_Static_assert(offsetof(struct qnav_hud_blk, passes_per_frame)   == 0xB8, "hud.passes_per_frame");
_Static_assert(offsetof(struct qnav_hud_blk, render_calls)       == 0xBC, "hud.render_calls");
_Static_assert(offsetof(struct qnav_hud_blk, quads_drawn)        == 0xC0, "hud.quads_drawn");
_Static_assert(offsetof(struct qnav_hud_blk, last_rt_w)          == 0xC4, "hud.last_rt_w");
_Static_assert(offsetof(struct qnav_hud_blk, last_rt_h)          == 0xC8, "hud.last_rt_h");
_Static_assert(offsetof(struct qnav_hud_blk, last_hal)           == 0xD0, "hud.last_hal");
_Static_assert(offsetof(struct qnav_hud_blk, vp_rejects)         == 0xD8, "hud.vp_rejects");
_Static_assert(offsetof(struct qnav_hud_blk, draw_frames)        == 0xDC, "hud.draw_frames");
_Static_assert(offsetof(struct qnav_hud_blk, quads)              == 0xE0, "hud.quads");
_Static_assert(sizeof(struct qnav_hud_blk) == 0x4D0, "hud block exact size");
_Static_assert(sizeof(struct qnav_hud_blk) <= QNAV_HUD_MAX_BYTES, "hud block fits in .bss tail");

/* Config rule tokens (used inside /data/hq_quick_nav/config.txt). */
#define QNAV_MAX_RULES          24
#define QNAV_MAX_MODEL_OVR      32
#define QNAV_CONFIG_VER         7

enum qnav_ui_pos {
    QNAV_UI_POS_BOTTOM_LEFT  = 0,
    QNAV_UI_POS_TOP_LEFT     = 1,
    QNAV_UI_POS_TOP_RIGHT    = 2,
    QNAV_UI_POS_BOTTOM_RIGHT = 3
};

static inline const char *qnav_ui_pos_name(int pos) {
    switch (pos) {
        case QNAV_UI_POS_TOP_LEFT:     return "top_left";
        case QNAV_UI_POS_TOP_RIGHT:    return "top_right";
        case QNAV_UI_POS_BOTTOM_RIGHT: return "bottom_right";
        default:                       return "bottom_left";
    }
}

enum qnav_rule_kind {
    QNAV_RULE_GROUP = 0,
    QNAV_RULE_CAT,
    QNAV_RULE_STYLE,
    QNAV_RULE_TAG
};

enum qnav_group_id {
    QNAV_GRP_NONE = 0,
    QNAV_GRP_GAS,
    QNAV_GRP_EV,
    QNAV_GRP_ATM,
    QNAV_GRP_GYM,
    QNAV_GRP_PAY_N_SPRAY,
    QNAV_GRP_MOD_SHOP,
    QNAV_GRP_SPECIALTY_MOD,
    QNAV_GRP_CAR_WASH,
    QNAV_GRP_TRANSIT,
    QNAV_GRP_RENTAL,
    QNAV_GRP_FOOD,
    QNAV_GRP_STYLE,
    QNAV_GRP_GUNS,
    QNAV_GRP_EXPLORATION,
    QNAV_GRP_ACTIVITIES,
    QNAV_GRP_PAWN,
    QNAV_GRP_JEWELRY,
    QNAV_GRP_SMASH_GRAB,
    QNAV_GRP_ILLEGAL_OPS,
    QNAV_GRP_ROB_PURPLE,
    QNAV_GRP_ROB_PURPLE_VEH,
    QNAV_GRP_STICKUPS,
    QNAV_GRP_GOODS_FENCE,
    QNAV_GRP_VEH_DROPOFF,
    QNAV_GRP_MAIN_ICONS,
    QNAV_GRP_MAP_MARKERS,
    QNAV_GRP_LAST_VEH,
    QNAV_GRP_PERSONAL_CARS,
    QNAV_GRP_COUNT
};

struct qnav_rule {
    uint8_t  kind;
    uint32_t val;
};

struct qnav_rule_list {
    int              cnt;
    struct qnav_rule items[QNAV_MAX_RULES];
};

struct qnav_cfg {
    int32_t config_version;
    int32_t default_tab;
    int32_t always_reset_tab;
    int32_t tier_counts[3];
    int32_t auto_nearby_radius_m;
    int32_t veh_dropoff_window_min;
    int32_t show_prompts;
    int32_t hud_enabled;
    int32_t ui_pos;
    int32_t toast;

    struct qnav_rule_list quick_main_inc;
    struct qnav_rule_list quick_inc;
    struct qnav_rule_list quick_exc;

    struct qnav_rule_list auto_closest_inc;
    struct qnav_rule_list auto_nearby_inc;
    struct qnav_rule_list auto_cars_inc;
    struct qnav_rule_list auto_exc;

    struct qnav_rule_list util_inc;
    struct qnav_rule_list util_exc;

    struct qnav_rule_list expl_inc;
    struct qnav_rule_list expl_exc;

    struct qnav_rule_list rob_tier_a;
    struct qnav_rule_list rob_tier_b;
    struct qnav_rule_list rob_tier_c;
    struct qnav_rule_list rob_tier_d;
    struct qnav_rule_list rob_always;
    struct qnav_rule_list rob_veh_dropoff;
    struct qnav_rule_list rob_exc;

    uint32_t ev_models[QNAV_MAX_MODEL_OVR];
    int      ev_model_cnt;
    uint32_t gas_models[QNAV_MAX_MODEL_OVR];
    int      gas_model_cnt;
};

static inline int32_t qnav_clamp_i32(int32_t v, int32_t lo, int32_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline const char *qnav_group_name(uint32_t gid) {
    switch (gid) {
        case QNAV_GRP_GAS:            return "gas";
        case QNAV_GRP_EV:             return "ev";
        case QNAV_GRP_ATM:            return "atm";
        case QNAV_GRP_GYM:            return "gym";
        case QNAV_GRP_PAY_N_SPRAY:    return "pay_n_spray";
        case QNAV_GRP_MOD_SHOP:       return "mod_shop";
        case QNAV_GRP_SPECIALTY_MOD:  return "specialty_mod";
        case QNAV_GRP_CAR_WASH:       return "car_wash";
        case QNAV_GRP_TRANSIT:        return "transit";
        case QNAV_GRP_RENTAL:         return "rental";
        case QNAV_GRP_FOOD:           return "food";
        case QNAV_GRP_STYLE:          return "style";
        case QNAV_GRP_GUNS:           return "guns";
        case QNAV_GRP_EXPLORATION:    return "exploration";
        case QNAV_GRP_ACTIVITIES:     return "activities";
        case QNAV_GRP_PAWN:           return "pawn";
        case QNAV_GRP_JEWELRY:        return "jewelry";
        case QNAV_GRP_SMASH_GRAB:     return "smash_grab";
        case QNAV_GRP_ILLEGAL_OPS:    return "illegal_ops";
        case QNAV_GRP_ROB_PURPLE:     return "rob_purple";
        case QNAV_GRP_ROB_PURPLE_VEH: return "rob_purple_veh";
        case QNAV_GRP_STICKUPS:       return "stickups";
        case QNAV_GRP_GOODS_FENCE:    return "goods_fence";
        case QNAV_GRP_VEH_DROPOFF:    return "veh_dropoff";
        case QNAV_GRP_MAIN_ICONS:     return "main_icons";
        case QNAV_GRP_MAP_MARKERS:    return "map_markers";
        case QNAV_GRP_LAST_VEH:       return "last_veh";
        case QNAV_GRP_PERSONAL_CARS:  return "personal_cars";
        default:                      return "";
    }
}

static inline uint32_t qnav_group_from_name(const char *s) {
    if (!s || !s[0]) return QNAV_GRP_NONE;
    for (uint32_t g = 1; g < QNAV_GRP_COUNT; g++) {
        if (strcmp(s, qnav_group_name(g)) == 0) return g;
    }
    return QNAV_GRP_NONE;
}

static inline void qnav_rule_list_clear(struct qnav_rule_list *rl) {
    rl->cnt = 0;
}

static inline void qnav_rule_list_add_group(struct qnav_rule_list *rl, uint32_t gid) {
    if (gid == QNAV_GRP_NONE || rl->cnt >= QNAV_MAX_RULES) return;
    rl->items[rl->cnt].kind = QNAV_RULE_GROUP;
    rl->items[rl->cnt].val  = gid;
    rl->cnt++;
}

static inline void qnav_rule_list_parse(struct qnav_rule_list *rl, const char *val) {
    qnav_rule_list_clear(rl);
    if (!val) return;
    const char *p = val;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == ',' || *p == '\r') p++;
        if (!*p) break;
        const char *start = p;
        while (*p && *p != ',' && *p != '\r' && *p != '\n' && *p != '#') p++;
        const char *end = p;
        while (end > start && (end[-1] == ' ' || end[-1] == '\t')) end--;
        size_t len = (size_t)(end - start);
        if (len == 0 || len >= 48) {
            if (*p == '#') break;
            continue;
        }
        char tok[48];
        memcpy(tok, start, len);
        tok[len] = 0;
        if (strcmp(tok, "none") == 0) {
            if (*p == '#') break;
            continue;
        }
        if (rl->cnt < QNAV_MAX_RULES) {
            if (strncmp(tok, "cat:", 4) == 0) {
                uint32_t v = (uint32_t)strtoul(tok + 4, NULL, 0);
                rl->items[rl->cnt++] = (struct qnav_rule){ QNAV_RULE_CAT, v };
            } else if (strncmp(tok, "style:", 6) == 0) {
                uint32_t v = (uint32_t)strtoul(tok + 6, NULL, 0);
                rl->items[rl->cnt++] = (struct qnav_rule){ QNAV_RULE_STYLE, v };
            } else if (strncmp(tok, "tag:", 4) == 0) {
                uint32_t v = (uint32_t)strtoul(tok + 4, NULL, 0);
                rl->items[rl->cnt++] = (struct qnav_rule){ QNAV_RULE_TAG, v };
            } else {
                uint32_t gid = qnav_group_from_name(tok);
                if (gid != QNAV_GRP_NONE)
                    rl->items[rl->cnt++] = (struct qnav_rule){ QNAV_RULE_GROUP, gid };
            }
        }
        if (*p == '#') break;
    }
}

static inline int qnav_rule_list_format(const struct qnav_rule_list *rl, char *out, size_t cap) {
    if (!out || !cap) return 0;
    if (!rl || rl->cnt == 0) return snprintf(out, cap, "none");
    size_t pos = 0;
    out[0] = 0;
    for (int i = 0; i < rl->cnt; i++) {
        if (pos >= cap - 1) break;
        const char *sep = (i == 0) ? "" : ",";
        const struct qnav_rule *r = &rl->items[i];
        int w = 0;
        if (r->kind == QNAV_RULE_GROUP)
            w = snprintf(out + pos, cap - pos, "%s%s", sep, qnav_group_name(r->val));
        else if (r->kind == QNAV_RULE_CAT)
            w = snprintf(out + pos, cap - pos, "%scat:0x%08X", sep, (unsigned)r->val);
        else if (r->kind == QNAV_RULE_STYLE)
            w = snprintf(out + pos, cap - pos, "%sstyle:0x%08X", sep, (unsigned)r->val);
        else if (r->kind == QNAV_RULE_TAG)
            w = snprintf(out + pos, cap - pos, "%stag:0x%08X", sep, (unsigned)r->val);
        if (w > 0) pos += (size_t)w < (cap - pos) ? (size_t)w : (cap - pos - 1);
    }
    return (int)pos;
}

static inline void qnav_u32_list_parse(uint32_t *arr, int *cnt_out, int max_cnt, const char *val) {
    *cnt_out = 0;
    if (!val) return;
    const char *p = val;
    while (*p && *cnt_out < max_cnt) {
        while (*p == ' ' || *p == '\t' || *p == ',' || *p == '\r') p++;
        if (!*p || *p == '#') break;
        if (strncmp(p, "none", 4) == 0) {
            p += 4;
            continue;
        }
        char *endp = NULL;
        unsigned long v = strtoul(p, &endp, 0);
        if (endp == p) {
            while (*p && *p != ',' && *p != '\n' && *p != '#') p++;
            continue;
        }
        if (v != 0) arr[(*cnt_out)++] = (uint32_t)v;
        p = endp;
    }
}

static inline int qnav_u32_list_format(const uint32_t *arr, int cnt, char *out, size_t cap) {
    if (!out || !cap) return 0;
    if (cnt <= 0) return snprintf(out, cap, "none");
    size_t pos = 0;
    out[0] = 0;
    for (int i = 0; i < cnt; i++) {
        if (pos >= cap - 1) break;
        int w = snprintf(out + pos, cap - pos, "%s0x%08X", i ? "," : "", (unsigned)arr[i]);
        if (w > 0) pos += (size_t)w < (cap - pos) ? (size_t)w : (cap - pos - 1);
    }
    return (int)pos;
}

static inline void qnav_cfg_defaults(struct qnav_cfg *c) {
    if (!c) return;
    memset(c, 0, sizeof *c);
    c->config_version         = QNAV_CONFIG_VER;
    c->default_tab            = 0; /* Quick + Vanilla */
    c->always_reset_tab       = 1;
    c->tier_counts[0]         = 6;
    c->tier_counts[1]         = 10;
    c->tier_counts[2]         = 15;
    c->auto_nearby_radius_m   = 300;
    c->veh_dropoff_window_min = 40;
    c->show_prompts           = 1;
    c->hud_enabled            = 1;
    c->ui_pos                 = QNAV_UI_POS_BOTTOM_LEFT;
    c->toast                  = 0;

    qnav_rule_list_add_group(&c->quick_main_inc, QNAV_GRP_MAIN_ICONS);
    qnav_rule_list_add_group(&c->quick_main_inc, QNAV_GRP_LAST_VEH);
    qnav_rule_list_add_group(&c->quick_inc, QNAV_GRP_GAS);
    qnav_rule_list_add_group(&c->quick_inc, QNAV_GRP_EV);
    qnav_rule_list_add_group(&c->quick_inc, QNAV_GRP_ATM);
    qnav_rule_list_add_group(&c->quick_inc, QNAV_GRP_GYM);

    qnav_rule_list_add_group(&c->auto_closest_inc, QNAV_GRP_PAY_N_SPRAY);
    qnav_rule_list_add_group(&c->auto_closest_inc, QNAV_GRP_MOD_SHOP);
    qnav_rule_list_add_group(&c->auto_closest_inc, QNAV_GRP_SPECIALTY_MOD);
    qnav_rule_list_add_group(&c->auto_nearby_inc, QNAV_GRP_CAR_WASH);
    qnav_rule_list_add_group(&c->auto_nearby_inc, QNAV_GRP_TRANSIT);
    qnav_rule_list_add_group(&c->auto_nearby_inc, QNAV_GRP_RENTAL);
    qnav_rule_list_add_group(&c->auto_cars_inc, QNAV_GRP_PERSONAL_CARS);

    qnav_rule_list_add_group(&c->util_inc, QNAV_GRP_FOOD);
    qnav_rule_list_add_group(&c->util_inc, QNAV_GRP_STYLE);
    qnav_rule_list_add_group(&c->util_inc, QNAV_GRP_GUNS);
    qnav_rule_list_add_group(&c->util_exc, QNAV_GRP_GAS);
    qnav_rule_list_add_group(&c->util_exc, QNAV_GRP_CAR_WASH);
    qnav_rule_list_add_group(&c->util_exc, QNAV_GRP_RENTAL);

    qnav_rule_list_add_group(&c->expl_inc, QNAV_GRP_EXPLORATION);
    qnav_rule_list_add_group(&c->expl_inc, QNAV_GRP_ACTIVITIES);
    qnav_rule_list_add_group(&c->expl_exc, QNAV_GRP_PAWN);
    qnav_rule_list_add_group(&c->expl_exc, QNAV_GRP_ATM);
    qnav_rule_list_add_group(&c->expl_exc, QNAV_GRP_EV);

    qnav_rule_list_add_group(&c->rob_tier_a, QNAV_GRP_ROB_PURPLE);
    qnav_rule_list_add_group(&c->rob_tier_b, QNAV_GRP_ILLEGAL_OPS);
    qnav_rule_list_add_group(&c->rob_tier_c, QNAV_GRP_SMASH_GRAB);
    qnav_rule_list_add_group(&c->rob_tier_d, QNAV_GRP_STICKUPS);
    qnav_rule_list_add_group(&c->rob_always, QNAV_GRP_GOODS_FENCE);
    qnav_rule_list_add_group(&c->rob_veh_dropoff, QNAV_GRP_VEH_DROPOFF);
}

static inline void qnav_cfg_parse(struct qnav_cfg *c, const char *text) {
    if (!c) return;
    qnav_cfg_defaults(c);
    if (!text) return;

    const char *p = text;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        char line[384];
        if (len >= sizeof line) len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;

        char *eq = strchr(line, '=');
        if (eq) {
            *eq = 0;
            char *k = line;
            while (*k == ' ' || *k == '\t' || *k == '\r') k++;
            char *ke = k + strlen(k);
            while (ke > k && (ke[-1] == ' ' || ke[-1] == '\t' || ke[-1] == '\r')) *--ke = 0;
            char *val = eq + 1;
            while (*val == ' ' || *val == '\t') val++;

            if (k[0] && k[0] != '#') {
                if (strcmp(k, "config_version") == 0) {
                    c->config_version = (int32_t)strtol(val, NULL, 10);
                } else if (strcmp(k, "default_tab") == 0) {
                    c->default_tab = qnav_clamp_i32((int32_t)strtol(val, NULL, 10), 0, 4);
                } else if (strcmp(k, "always_reset_tab") == 0) {
                    c->always_reset_tab = strtol(val, NULL, 10) ? 1 : 0;
                } else if (strcmp(k, "tier_counts") == 0) {
                    int t[3] = { c->tier_counts[0], c->tier_counts[1], c->tier_counts[2] };
                    int idx = 0;
                    const char *vp = val;
                    while (*vp && idx < 3) {
                        while (*vp == ' ' || *vp == '\t' || *vp == ',') vp++;
                        if (!*vp || *vp == '#') break;
                        char *ep = NULL;
                        long n = strtol(vp, &ep, 10);
                        if (ep == vp) break;
                        t[idx++] = (int)qnav_clamp_i32((int32_t)n, 1, 64);
                        vp = ep;
                    }
                    if (idx == 1) { t[1] = t[0]; t[2] = t[0]; }
                    else if (idx == 2) { t[2] = t[1]; }
                    c->tier_counts[0] = t[0];
                    c->tier_counts[1] = t[1];
                    c->tier_counts[2] = t[2];
                } else if (strcmp(k, "auto_nearby_radius_m") == 0) {
                    c->auto_nearby_radius_m = qnav_clamp_i32((int32_t)strtol(val, NULL, 10), 25, 5000);
                } else if (strcmp(k, "veh_dropoff_window_min") == 0) {
                    c->veh_dropoff_window_min = qnav_clamp_i32((int32_t)strtol(val, NULL, 10), 1, 240);
                } else if (strcmp(k, "show_prompts") == 0) {
                    c->show_prompts = strtol(val, NULL, 10) ? 1 : 0;
                } else if (strcmp(k, "hud") == 0) {
                    c->hud_enabled = strtol(val, NULL, 10) ? 1 : 0;
                } else if (strcmp(k, "ui_pos") == 0) {
                    if (strncmp(val, "top_left", 8) == 0)
                        c->ui_pos = QNAV_UI_POS_TOP_LEFT;
                    else if (strncmp(val, "top_right", 9) == 0)
                        c->ui_pos = QNAV_UI_POS_TOP_RIGHT;
                    else if (strncmp(val, "bottom_right", 12) == 0)
                        c->ui_pos = QNAV_UI_POS_BOTTOM_RIGHT;
                    else
                        c->ui_pos = QNAV_UI_POS_BOTTOM_LEFT;
                } else if (strcmp(k, "toast") == 0) {
                    c->toast = strtol(val, NULL, 10) ? 1 : 0;
                } else if (strcmp(k, "quick_main_inc") == 0) {
                    qnav_rule_list_parse(&c->quick_main_inc, val);
                } else if (strcmp(k, "quick_inc") == 0) {
                    qnav_rule_list_parse(&c->quick_inc, val);
                } else if (strcmp(k, "quick_exc") == 0) {
                    qnav_rule_list_parse(&c->quick_exc, val);
                } else if (strcmp(k, "auto_closest_inc") == 0) {
                    qnav_rule_list_parse(&c->auto_closest_inc, val);
                } else if (strcmp(k, "auto_nearby_inc") == 0) {
                    qnav_rule_list_parse(&c->auto_nearby_inc, val);
                } else if (strcmp(k, "auto_cars_inc") == 0) {
                    qnav_rule_list_parse(&c->auto_cars_inc, val);
                } else if (strcmp(k, "auto_exc") == 0) {
                    qnav_rule_list_parse(&c->auto_exc, val);
                } else if (strcmp(k, "util_inc") == 0) {
                    qnav_rule_list_parse(&c->util_inc, val);
                } else if (strcmp(k, "util_exc") == 0) {
                    qnav_rule_list_parse(&c->util_exc, val);
                } else if (strcmp(k, "expl_inc") == 0) {
                    qnav_rule_list_parse(&c->expl_inc, val);
                } else if (strcmp(k, "expl_exc") == 0) {
                    qnav_rule_list_parse(&c->expl_exc, val);
                } else if (strcmp(k, "rob_tier_a") == 0) {
                    qnav_rule_list_parse(&c->rob_tier_a, val);
                } else if (strcmp(k, "rob_tier_b") == 0) {
                    qnav_rule_list_parse(&c->rob_tier_b, val);
                } else if (strcmp(k, "rob_tier_c") == 0) {
                    qnav_rule_list_parse(&c->rob_tier_c, val);
                } else if (strcmp(k, "rob_tier_d") == 0) {
                    qnav_rule_list_parse(&c->rob_tier_d, val);
                } else if (strcmp(k, "rob_always") == 0) {
                    qnav_rule_list_parse(&c->rob_always, val);
                } else if (strcmp(k, "rob_veh_dropoff") == 0) {
                    qnav_rule_list_parse(&c->rob_veh_dropoff, val);
                } else if (strcmp(k, "rob_exc") == 0) {
                    qnav_rule_list_parse(&c->rob_exc, val);
                } else if (strcmp(k, "ev_models") == 0) {
                    qnav_u32_list_parse(c->ev_models, &c->ev_model_cnt, QNAV_MAX_MODEL_OVR, val);
                } else if (strcmp(k, "gas_models") == 0) {
                    qnav_u32_list_parse(c->gas_models, &c->gas_model_cnt, QNAV_MAX_MODEL_OVR, val);
                }
            }
        }
        p = nl ? (nl + 1) : (p + len);
    }
}

static inline int qnav_cfg_format(char *out, size_t cap, const struct qnav_cfg *c) {
    if (!out || !cap || !c) return 0;
    char q_main[256], q_inc[256], q_exc[256], a_cl[256], a_nb[256], a_cars[256], a_exc[256];
    char u_inc[256], u_exc[256], e_inc[256], e_exc[256];
    char r_a[256], r_b[256], r_c[256], r_d[256], r_al[256], r_vd[256], r_exc[256];
    char ev_m[256], gas_m[256];

    qnav_rule_list_format(&c->quick_main_inc,   q_main, sizeof q_main);
    qnav_rule_list_format(&c->quick_inc,        q_inc,  sizeof q_inc);
    qnav_rule_list_format(&c->quick_exc,        q_exc, sizeof q_exc);
    qnav_rule_list_format(&c->auto_closest_inc, a_cl,  sizeof a_cl);
    qnav_rule_list_format(&c->auto_nearby_inc,  a_nb,   sizeof a_nb);
    qnav_rule_list_format(&c->auto_cars_inc,    a_cars, sizeof a_cars);
    qnav_rule_list_format(&c->auto_exc,         a_exc,  sizeof a_exc);
    qnav_rule_list_format(&c->util_inc,         u_inc, sizeof u_inc);
    qnav_rule_list_format(&c->util_exc,         u_exc, sizeof u_exc);
    qnav_rule_list_format(&c->expl_inc,         e_inc, sizeof e_inc);
    qnav_rule_list_format(&c->expl_exc,         e_exc, sizeof e_exc);
    qnav_rule_list_format(&c->rob_tier_a,       r_a,   sizeof r_a);
    qnav_rule_list_format(&c->rob_tier_b,       r_b,   sizeof r_b);
    qnav_rule_list_format(&c->rob_tier_c,       r_c,   sizeof r_c);
    qnav_rule_list_format(&c->rob_tier_d,       r_d,   sizeof r_d);
    qnav_rule_list_format(&c->rob_always,       r_al,  sizeof r_al);
    qnav_rule_list_format(&c->rob_veh_dropoff,  r_vd,  sizeof r_vd);
    qnav_rule_list_format(&c->rob_exc,          r_exc, sizeof r_exc);
    qnav_u32_list_format(c->ev_models,  c->ev_model_cnt,  ev_m,  sizeof ev_m);
    qnav_u32_list_format(c->gas_models, c->gas_model_cnt, gas_m, sizeof gas_m);

    return snprintf(out, cap,
        "# HQ Quick Nav v1.0.0 configuration (auto-reloads on save)\n"
        "# Rule tokens: main_icons,map_markers,last_veh,personal_cars,gas,ev,atm,gym,pay_n_spray,mod_shop,\n"
        "#   specialty_mod,car_wash,transit,rental,food,style,guns,exploration,\n"
        "#   activities,pawn,jewelry,smash_grab,illegal_ops,rob_purple,rob_purple_veh,\n"
        "#   stickups,goods_fence,veh_dropoff  OR raw hex: cat:0x..., style:0x..., tag:0x...\n"
        "config_version=%d\n"
        "default_tab=%d\n"
        "always_reset_tab=%d\n"
        "tier_counts=%d,%d,%d\n"
        "auto_nearby_radius_m=%d\n"
        "veh_dropoff_window_min=%d\n"
        "show_prompts=%d\n"
        "hud=%d\n"
        "ui_pos=%s\n"
        "toast=%d\n"
        "\n"
        "# Tab 0: Quick (X toggles Enhanced <-> Game Default)\n"
        "quick_main_inc=%s\n"
        "quick_inc=%s\n"
        "quick_exc=%s\n"
        "\n"
        "# Tab 1: Auto & Transit (1 closest each + nearby within auto_nearby_radius_m; X toggles personal cars)\n"
        "auto_closest_inc=%s\n"
        "auto_nearby_inc=%s\n"
        "auto_cars_inc=%s\n"
        "auto_exc=%s\n"
        "\n"
        "# Tab 2: Stores (Food, Style & Guns — Top N closest)\n"
        "util_inc=%s\n"
        "util_exc=%s\n"
        "\n"
        "# Tab 3: Explore (Exploration & Activities — Top N closest)\n"
        "expl_inc=%s\n"
        "expl_exc=%s\n"
        "\n"
        "# Tab 4: Robberies (Tier A/B/C >=1 each, fill A+B+C, Tier D fallback, always fences)\n"
        "rob_tier_a=%s\n"
        "rob_tier_b=%s\n"
        "rob_tier_c=%s\n"
        "rob_tier_d=%s\n"
        "rob_always=%s\n"
        "rob_veh_dropoff=%s\n"
        "rob_exc=%s\n"
        "\n"
        "# Optional vehicle model hash overrides (comma-separated 0xXXXXXXXX)\n"
        "ev_models=%s\n"
        "gas_models=%s\n",
        (int)c->config_version,
        (int)c->default_tab,
        (int)c->always_reset_tab,
        (int)c->tier_counts[0], (int)c->tier_counts[1], (int)c->tier_counts[2],
        (int)c->auto_nearby_radius_m,
        (int)c->veh_dropoff_window_min,
        (int)c->show_prompts,
        (int)c->hud_enabled,
        qnav_ui_pos_name(c->ui_pos),
        (int)c->toast,
        q_main, q_inc, q_exc,
        a_cl, a_nb, a_cars, a_exc,
        u_inc, u_exc,
        e_inc, e_exc,
        r_a, r_b, r_c, r_d, r_al, r_vd, r_exc,
        ev_m, gas_m);
}
