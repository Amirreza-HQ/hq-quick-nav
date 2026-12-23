#include <arpa/inet.h>
#include <errno.h>
#include <math.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/user.h>
#include <time.h>
#include <unistd.h>

#include "version.h"
#include "qnav_ctrl.h"
#include "cave_find.h"
#include "filters.h"
#include "klock.h"
#include "pad_hook_cave.h"
#include "qnav_hook_cave.h"
#include "render_hook_cave.h"
#include "own_loader_cave.h"
#include "ui/hud_draw.h"

int sceKernelSendNotificationRequest(int device, void *req, size_t size, int blocking);

static FILE *g_log = NULL;
static pthread_mutex_t g_log_mx = PTHREAD_MUTEX_INITIALIZER;
static int g_lock_sock = -1;
static volatile int g_http_srv = -1;
static pid_t g_pid = -1;
static int g_mvfg_loader = 0;
static int g_mvfg_auto = 0;
static int g_fgng = 0;
static int g_own_ready = 0;
static uint64_t g_own_rva = QNAV_OWN_RVA;

static inline uint64_t own_pad_rva(void)    { return g_own_rva + QNAV_OWN_PAD_OFF; }
static inline uint64_t own_qn_rva(void)     { return g_own_rva + QNAV_OWN_QN_OFF; }
static inline uint64_t own_render_rva(void) { return g_own_rva + QNAV_OWN_RENDER_OFF; }
static inline uint64_t own_ctrl_rva(void)   { return g_own_rva + QNAV_OWN_CTRL_OFF; }
static inline uint64_t own_bitset_rva(void) { return g_own_rva + QNAV_OWN_BITSET_OFF; }
static inline uint64_t own_hud_rva(void)    { return g_own_rva + QNAV_OWN_HUD_OFF; }
static inline uint64_t own_gxt_rva(void)    { return g_own_rva + QNAV_OWN_GXT_OFF; }
static inline uint64_t own_exec_rva(void)   { return g_own_rva + QNAV_OWN_EXEC_OFF; }

/* Live vehicle & purple vehicle robbery session state */
static uint32_t g_last_model_hash = 0;
static int      g_have_veh_pos = 0;
static float    g_last_veh_pos[3] = { 0.0f, 0.0f, 0.0f };
static uint32_t g_prev_style[QNAV_MAX_BLIPS];
static uint32_t g_prev_cat[QNAV_MAX_BLIPS];
static uint64_t g_last_purple_veh_mark_ms = 0;

struct live_status {
    int      pid;
    int      qn_state;
    int      preset;
    int      tier_idx;
    int      edge_arrows;
    int      selected_cnt;
    int      mvfg_loader;
    int      mvfg_auto;
    int      fgng;
    uint32_t veh_hash;
    uint8_t  veh_class;
    uint8_t  veh_is_ev;
    uint8_t  dropoff_active;
    uint64_t pad_calls;
    uint64_t foreach_calls;
    uint32_t shown_calls;
    uint32_t hidden_calls;
    int      hud_ready;
    uint32_t render_calls;
    uint32_t quads_drawn;
    uint32_t rt_w;
    uint32_t rt_h;
    uint32_t passes_pf;
    uint32_t vp_rejects;
    uint32_t draw_frames;
    uint32_t grc_fmt;
    char     note[128];
};

static struct live_status g_stat;
static pthread_mutex_t g_stat_mx = PTHREAD_MUTEX_INITIALIZER;

static void update_status(int pid, int qn_state, int preset, int tier_idx, int edge_arrows,
                          int selected_cnt, uint32_t veh_hash, const struct qnav_eval_ctx *ctx,
                          uint64_t pad_calls, uint64_t foreach_calls,
                          uint32_t shown, uint32_t hidden,
                          int hud_ready, const struct qnav_hud_blk *hud, uint32_t grc_fmt,
                          const char *note) {
    pthread_mutex_lock(&g_stat_mx);
    g_stat.pid            = pid;
    g_stat.qn_state       = qn_state;
    g_stat.preset         = preset;
    g_stat.tier_idx       = tier_idx;
    g_stat.edge_arrows    = edge_arrows;
    g_stat.selected_cnt   = selected_cnt;
    g_stat.mvfg_loader    = g_mvfg_loader;
    g_stat.mvfg_auto      = g_mvfg_auto;
    g_stat.fgng           = g_fgng;
    g_stat.veh_hash       = veh_hash;
    g_stat.veh_class      = ctx ? ctx->veh_class : 0;
    g_stat.veh_is_ev      = ctx ? ctx->veh_is_ev : 0;
    g_stat.dropoff_active = ctx ? ctx->veh_dropoff_active : 0;
    g_stat.pad_calls      = pad_calls;
    g_stat.foreach_calls  = foreach_calls;
    g_stat.shown_calls    = shown;
    g_stat.hidden_calls   = hidden;
    g_stat.hud_ready      = hud_ready;
    g_stat.render_calls   = hud ? hud->render_calls : 0u;
    g_stat.quads_drawn    = hud ? hud->quads_drawn : 0u;
    g_stat.rt_w           = hud ? hud->last_rt_w : 0u;
    g_stat.rt_h           = hud ? hud->last_rt_h : 0u;
    g_stat.passes_pf      = hud ? hud->passes_per_frame : 0u;
    g_stat.vp_rejects     = hud ? hud->vp_rejects : 0u;
    g_stat.draw_frames    = hud ? hud->draw_frames : 0u;
    g_stat.grc_fmt        = grc_fmt;
    if (note)
        snprintf(g_stat.note, sizeof g_stat.note, "%s", note);
    pthread_mutex_unlock(&g_stat_mx);
}

static void L(const char *fmt, ...) {
    char msg[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    pthread_mutex_lock(&g_log_mx);
    if (g_log) {
        fprintf(g_log, "%ld %s\n", (long)time(NULL), msg);
        fflush(g_log);
    }
    pthread_mutex_unlock(&g_log_mx);
}

static uint64_t now_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000ULL + (uint64_t)(tv.tv_usec / 1000);
}

static void ps5_notice(const char *head, const char *second) {
    struct {
        char pad[45];
        char message[3075];
    } req;
    memset(&req, 0, sizeof req);
    snprintf(req.message, sizeof req.message, second && second[0] ? "%s\n%s" : "%s%s",
             head ? head : "", second ? second : "");
    sceKernelSendNotificationRequest(0, &req, sizeof req, 0);
}

static void log_rotate_open(void) {
    struct stat st;
    if (stat(QNAV_LOG, &st) == 0 && st.st_size > 0) {
        (void)unlink(QNAV_PREV_LOG);
        (void)rename(QNAV_LOG, QNAV_PREV_LOG);
    }
    g_log = fopen(QNAV_LOG, "w");
}

static void *http_thread(void *arg) {
    (void)arg;
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) return NULL;
    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    struct sockaddr_in sa;
    memset(&sa, 0, sizeof sa);
    sa.sin_family      = AF_INET;
    sa.sin_port        = htons(QNAV_HTTP_PORT);
    sa.sin_addr.s_addr = htonl(INADDR_ANY);
    int bound = 0;
    for (int i = 0; i < 20; i++) {
        if (bind(srv, (struct sockaddr *)&sa, sizeof sa) == 0 && listen(srv, 4) == 0) {
            bound = 1;
            break;
        }
        usleep(150000);
    }
    if (!bound) {
        close(srv);
        return NULL;
    }
    g_http_srv = srv;

    static char body[36u * 1024u];
    static char reqbuf[1024];
    for (;;) {
        if (g_http_srv < 0) break;
        int cli = accept(srv, NULL, NULL);
        if (cli < 0) {
            usleep(100000);
            continue;
        }
        (void)recv(cli, reqbuf, sizeof reqbuf - 1, 0);

        struct live_status st;
        pthread_mutex_lock(&g_stat_mx);
        st = g_stat;
        pthread_mutex_unlock(&g_stat_mx);

        const char *pname = (st.preset >= 0 && st.preset < QNAV_PRESET_COUNT)
                          ? QNAV_PRESETS[st.preset].name : "Quick";
        const char *note = st.note[0] ? st.note : "ok";
        int off = snprintf(body, sizeof body,
            "HTTP/1.0 200 OK\r\n"
            "Content-Type: text/plain; charset=utf-8\r\n"
            "Connection: close\r\n\r\n"
            "version=%s pid=%d own_rva=0x%llx qn_state=%d preset=%d (%s) tier=%d edge=%d selected=%d "
            "veh_hash=0x%x veh_class=%s ev=%d dropoff=%d "
            "mvfg_ldr=%d mvfg_auto=%d fgng=%d pad_calls=%llu foreach_calls=%llu shown=%u hidden=%u "
            "hud_ready=%d grc_fmt=0x%x render_calls=%u quads=%u rt=%ux%u passes=%u vp_rej=%u draws=%u note=%s\n---\n",
            QNAV_VERSION, st.pid,
            (unsigned long long)(g_own_ready ? g_own_rva : 0ULL),
            st.qn_state, st.preset, pname, st.tier_idx, st.edge_arrows,
            st.selected_cnt,
            (unsigned)st.veh_hash, qnav_veh_class_name(st.veh_class),
            (int)st.veh_is_ev, (int)st.dropoff_active,
            st.mvfg_loader, st.mvfg_auto, st.fgng,
            (unsigned long long)st.pad_calls, (unsigned long long)st.foreach_calls,
            (unsigned)st.shown_calls, (unsigned)st.hidden_calls,
            st.hud_ready, (unsigned)st.grc_fmt, (unsigned)st.render_calls, (unsigned)st.quads_drawn,
            (unsigned)st.rt_w, (unsigned)st.rt_h, (unsigned)st.passes_pf,
            (unsigned)st.vp_rejects, (unsigned)st.draw_frames, note);
        if (off < 0) off = 0;

        pthread_mutex_lock(&g_log_mx);
        FILE *f = fopen(QNAV_LOG, "r");
        if (f && (size_t)off < sizeof body - 1) {
            size_t avail = (sizeof body - 1) - (size_t)off;
            if (avail > 32768u) avail = 32768u;
            size_t n = fread(body + off, 1, avail, f);
            off += (int)n;
        }
        if (f) fclose(f);
        pthread_mutex_unlock(&g_log_mx);

        size_t sent = 0;
        while (sent < (size_t)off) {
            ssize_t w = send(cli, body + sent, (size_t)off - sent, 0);
            if (w <= 0) break;
            sent += (size_t)w;
        }
        close(cli);
    }
    return NULL;
}

static int acquire_single_instance(void) {
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family      = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port        = htons(QNAV_LOCK_PORT);

    g_lock_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (g_lock_sock < 0) return 0;

    for (int i = 0; i < 40; i++) {
        if (bind(g_lock_sock, (struct sockaddr *)&a, sizeof a) == 0)
            return 1;
        int c = socket(AF_INET, SOCK_DGRAM, 0);
        if (c >= 0) {
            (void)sendto(c, "stop", 4, 0, (struct sockaddr *)&a, sizeof a);
            close(c);
        }
        usleep(100000);
    }
    close(g_lock_sock);
    g_lock_sock = -1;
    return 0;
}

static int poll_stop_request(void) {
    if (g_lock_sock < 0) return 0;
    char buf[32];
    ssize_t n = recvfrom(g_lock_sock, buf, sizeof buf - 1, MSG_DONTWAIT, NULL, NULL);
    if (n <= 0) return 0;
    buf[n] = 0;
    return strncmp(buf, "stop", 4) == 0;
}

static int rd(uint64_t addr, void *out, size_t len) {
    return g_pid > 0 && (kx_mdbg_copyout(g_pid, (intptr_t)addr, out, len) == 0 ||
                         kx_proc_copyout(g_pid, (intptr_t)addr, out, len) == 0);
}

static int wr(uint64_t addr, const void *in, size_t len) {
    return g_pid > 0 && (kx_mdbg_copyin(g_pid, in, (intptr_t)addr, len) == 0 ||
                         kx_proc_copyin(g_pid, in, (intptr_t)addr, len) == 0);
}

static int wr_gpu(uint64_t addr, const void *in, size_t len) {
    if (g_pid <= 0 || !in || len == 0) return 0;
    const uint8_t *p = (const uint8_t *)in;
    for (size_t off = 0; off < len; off += 16384u) {
        size_t chunk = (len - off < 16384u) ? (len - off) : 16384u;
        if (kx_proc_copyin(g_pid, p + off, (intptr_t)(addr + off), chunk) != 0)
            return 0;
    }
    return 1;
}

static int wr_prot(uint64_t addr, const void *in, size_t len) {
    uint64_t start = addr & ~0x3FFFULL;
    uint64_t end   = (addr + len + 0x3FFFULL) & ~0x3FFFULL;
    int cur = kx_get_vmem_protection(g_pid, (intptr_t)start, end - start);
    if (cur < 0) cur = PROT_READ | PROT_EXEC;
    if (!(cur & PROT_WRITE)) {
        int rc = kx_mprotect(g_pid, (intptr_t)start, end - start, cur | PROT_WRITE);
        if (rc != 0) {
            L("mem: page 0x%llx mprotect failed (cur=%x, rc=%d)", (unsigned long long)start, cur, rc);
            return 0;
        }
    }
    int ok = wr(addr, in, len);
    if (!(cur & PROT_WRITE))
        (void)kx_mprotect(g_pid, (intptr_t)start, end - start, cur);
    return ok;
}

static pid_t find_game_pid(int *mvfg_loader_out, int *mvfg_auto_out, int *fgng_out) {
    int mib[3] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC };
    size_t size = 0;
    if (mvfg_loader_out) *mvfg_loader_out = 0;
    if (mvfg_auto_out)   *mvfg_auto_out   = 0;
    if (fgng_out)        *fgng_out        = 0;
    if (sysctl(mib, 3, NULL, &size, NULL, 0) != 0 || size == 0) return -1;
    size += size / 4;
    unsigned char *buf = malloc(size);
    if (!buf) return -1;
    pid_t pid = -1;
    if (sysctl(mib, 3, buf, &size, NULL, 0) == 0) {
        size_t stride = (size_t)((const struct kinfo_proc *)buf)->ki_structsize;
        for (size_t at = 0; stride && at + stride <= size; at += stride) {
            const struct kinfo_proc *p = (const struct kinfo_proc *)(buf + at);
            if (pid < 0 && strncmp(p->ki_comm, "eboot.bin", COMMLEN) == 0)
                pid = p->ki_pid;
            if (mvfg_auto_out && strstr(p->ki_comm, "auto-ps5-mvfg") != NULL)
                *mvfg_auto_out = 1;
            else if (mvfg_loader_out && strstr(p->ki_comm, "ps5-mvfg") != NULL)
                *mvfg_loader_out = 1;
            if (fgng_out && (strstr(p->ki_comm, "fg-ng") != NULL || strstr(p->ki_comm, "ps5-fg") != NULL))
                *fgng_out = 1;
        }
    }
    free(buf);
    return pid;
}

struct qnav_persisted_state {
    int tier[QNAV_PRESET_COUNT];
    int edge[QNAV_PRESET_COUNT];
};

static void state_defaults(struct qnav_persisted_state *ps) {
    for (int i = 0; i < QNAV_PRESET_COUNT; i++) {
        ps->tier[i] = 0;
        ps->edge[i] = (int)QNAV_PRESETS[i].def_edge;
    }
}

static void parse_int_csv(const char *val, int *out, int n, int lo, int hi) {
    const char *p = val;
    for (int i = 0; i < n && *p; i++) {
        while (*p == ' ' || *p == '\t' || *p == ',') p++;
        if (!*p || *p == '\r' || *p == '\n' || *p == '#') break;
        char *ep = NULL;
        long v = strtol(p, &ep, 10);
        if (ep == p) break;
        if (hi > lo) out[i] = (int)qnav_clamp_i32((int32_t)v, lo, hi);
        else out[i] = lo;
        p = ep;
    }
}

static void load_state(struct qnav_persisted_state *ps) {
    state_defaults(ps);
    FILE *f = fopen(QNAV_STATE_FILE, "r");
    if (!f) {
        L("state: no %s yet; using defaults", QNAV_STATE_FILE);
        return;
    }
    char buf[512];
    memset(buf, 0, sizeof buf);
    (void)fread(buf, 1, sizeof buf - 1, f);
    fclose(f);

    const char *p = buf;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        char line[128];
        if (len >= sizeof line) len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;
        if (strncmp(line, "tier=", 5) == 0) {
            parse_int_csv(line + 5, ps->tier, QNAV_PRESET_COUNT, 0, 2);
        } else if (strncmp(line, "edge=", 5) == 0) {
            parse_int_csv(line + 5, ps->edge, QNAV_PRESET_COUNT, 0, 1);
        }
        p = nl ? (nl + 1) : (p + len);
    }
    for (int i = 0; i < QNAV_PRESET_COUNT; i++) {
        int tc = (int)QNAV_PRESETS[i].tier_count;
        if (tc <= 0) ps->tier[i] = 0;
        else if (ps->tier[i] >= tc) ps->tier[i] = 0;
        ps->edge[i] = ps->edge[i] ? 1 : 0;
    }
    L("state: loaded tier=%d,%d,%d,%d,%d edge=%d,%d,%d,%d,%d",
      ps->tier[0], ps->tier[1], ps->tier[2], ps->tier[3], ps->tier[4],
      ps->edge[0], ps->edge[1], ps->edge[2], ps->edge[3], ps->edge[4]);
}

static void save_state(const struct qnav_persisted_state *ps) {
    mkdir("/data/hq_quick_nav", 0777);
    FILE *f = fopen(QNAV_STATE_FILE, "w");
    if (!f) return;
    fprintf(f, "tier=%d,%d,%d,%d,%d\nedge=%d,%d,%d,%d,%d\n",
            ps->tier[0], ps->tier[1], ps->tier[2], ps->tier[3], ps->tier[4],
            ps->edge[0], ps->edge[1], ps->edge[2], ps->edge[3], ps->edge[4]);
    fclose(f);
    chmod(QNAV_STATE_FILE, 0666);
}

static int write_default_cfg(struct qnav_cfg *cfg, time_t *seen_mtime) {
    mkdir("/data/hq_quick_nav", 0777);
    qnav_cfg_defaults(cfg);
    char text[4096];
    int n = qnav_cfg_format(text, sizeof text, cfg);
    FILE *f = fopen(QNAV_CONF, "w");
    if (f && n > 0) {
        fwrite(text, 1, (size_t)n, f);
        fclose(f);
        chmod(QNAV_CONF, 0666);
    } else if (f) {
        fclose(f);
    }
    struct stat st;
    *seen_mtime = (stat(QNAV_CONF, &st) == 0) ? st.st_mtime : 0;
    return 1;
}

static int load_or_create_cfg(struct qnav_cfg *cfg, time_t *seen_mtime, int force_log) {
    struct stat st;
    if (stat(QNAV_CONF, &st) != 0) {
        write_default_cfg(cfg, seen_mtime);
        L("cfg: created default v%d %s", QNAV_CONFIG_VER, QNAV_CONF);
        return 1;
    }

    if (!force_log && st.st_mtime == *seen_mtime) return 0;
    *seen_mtime = st.st_mtime;

    char buf[4096];
    memset(buf, 0, sizeof buf);
    FILE *f = fopen(QNAV_CONF, "r");
    if (f) {
        size_t r = fread(buf, 1, sizeof buf - 1, f);
        buf[r] = 0;
        fclose(f);
    }

    qnav_cfg_parse(cfg, buf);
    if (cfg->config_version < QNAV_CONFIG_VER) {
        char bak[96];
        snprintf(bak, sizeof bak, "/data/hq_quick_nav/config.v%d.bak", (int)cfg->config_version);
        (void)unlink(bak);
        (void)rename(QNAV_CONF, bak);
        write_default_cfg(cfg, seen_mtime);
        L("cfg: migrated old config to %s and wrote v%d defaults", bak, QNAV_CONFIG_VER);
        return 1;
    }
    L("cfg: ver=%d def_tab=%d reset_tab=%d tiers=%d,%d,%d auto_r=%dm dropoff=%dmin prompts=%d hud=%d ui_pos=%s toast=%d ev_ovr=%d gas_ovr=%d",
      (int)cfg->config_version, (int)cfg->default_tab, (int)cfg->always_reset_tab,
      (int)cfg->tier_counts[0], (int)cfg->tier_counts[1], (int)cfg->tier_counts[2],
      (int)cfg->auto_nearby_radius_m, (int)cfg->veh_dropoff_window_min,
      (int)cfg->show_prompts, (int)cfg->hud_enabled,
      qnav_ui_pos_name(cfg->ui_pos),
      (int)cfg->toast,
      cfg->ev_model_cnt, cfg->gas_model_cnt);
    return 1;
}

/* Returns 1 only when scePadReadState GOT holds a resolved .sprx pointer (>=4 GiB),
 * an existing .text cave hook, or an own-block hook (0xE800000..0x10000000).
 * Rejects 0 and unresolved PLT lazy-binding stubs (e.g. 0x9367396)! */
static int is_pad_got_resolved(uint64_t got) {
    if (got >= 0x100000000ULL)
        return 1;
    if (got >= QNAV_GAME_BASE + QNAV_CA_LO && got < QNAV_GAME_BASE + QNAV_CA_HI)
        return 1;
    if (got >= QNAV_GAME_BASE + 0xE800000ULL && got < QNAV_GAME_BASE + 0x10000000ULL)
        return 1;
    return 0;
}

static uint64_t g_active_pad_cave_rva = 0;

/* One-time migration cleanup for legacy v0.10.x installs that lived in eboot.bin .bss.
 * Strictly gated on QNAV_CTRL_MAGIC so VI-Patch / other mods in 0xE7C7xxx are never touched. */
static void cleanup_legacy_v010(void) {
    struct qnav_ctrl old_ctrl;
    memset(&old_ctrl, 0, sizeof old_ctrl);
    if (!rd(QNAV_GAME_BASE + QNAV_LEGACY_CTRL_RVA, &old_ctrl, sizeof old_ctrl))
        return;
    if (old_ctrl.magic != QNAV_CTRL_MAGIC || old_ctrl.version < 1u || old_ctrl.version > QNAV_CTRL_ABI_VER)
        return;

    L("migrate: detected legacy v0.10.x ctrl (ver=%u) in .bss; restoring hooks...",
      (unsigned)old_ctrl.version);

    const uint64_t got_addr   = QNAV_GAME_BASE + QNAV_PAD_GOT_RVA;
    const uint64_t qn_call    = QNAV_FOREACH_CALL_ADDR;
    const uint64_t flush_call = QNAV_FLUSH_CALL_ADDR;
    const unsigned char vanilla_qn[5]    = { 0xE8u, 0xEEu, 0xD4u, 0xF8u, 0xFFu };
    const unsigned char vanilla_flush[5] = { 0xE8u, 0x3Bu, 0xF2u, 0xFFu, 0xFFu };

    int restored_pad = 0, restored_qn = 0, restored_ren = 0;

    uint64_t cur_got = 0;
    if (old_ctrl.pad_cave_rva >= QNAV_CA_LO && old_ctrl.pad_cave_rva < QNAV_CA_HI &&
        old_ctrl.orig_pad != 0 &&
        rd(got_addr, &cur_got, 8) && cur_got == QNAV_GAME_BASE + old_ctrl.pad_cave_rva) {
        if (wr_prot(got_addr, &old_ctrl.orig_pad, 8)) {
            restored_pad = 1;
            L("migrate: restored scePadReadState GOT -> 0x%llx", (unsigned long long)old_ctrl.orig_pad);
        }
    }

    unsigned char cbuf[5];
    uint64_t target = 0;
    if (old_ctrl.qn_cave_rva >= QNAV_CA_LO && old_ctrl.qn_cave_rva < QNAV_CA_HI &&
        rd(qn_call, cbuf, 5) && qnav_decode_call_rel32(cbuf, qn_call, &target) &&
        target == QNAV_GAME_BASE + old_ctrl.qn_cave_rva) {
        if (wr_prot(qn_call, vanilla_qn, 5)) {
            restored_qn = 1;
            L("migrate: restored ForEachBlip call -> vanilla");
        }
    }

    struct qnav_hud_blk old_hud;
    memset(&old_hud, 0, sizeof old_hud);
    if (rd(QNAV_GAME_BASE + QNAV_LEGACY_HUD_RVA, &old_hud, sizeof old_hud) &&
        old_hud.magic == QNAV_HUD_MAGIC &&
        old_hud.render_cave_rva >= QNAV_CA_LO && old_hud.render_cave_rva < QNAV_CA_HI &&
        rd(flush_call, cbuf, 5) && qnav_decode_call_rel32(cbuf, flush_call, &target) &&
        target == QNAV_GAME_BASE + old_hud.render_cave_rva) {
        if (wr_prot(flush_call, vanilla_flush, 5)) {
            restored_ren = 1;
            L("migrate: restored HAL::Flush call -> vanilla");
        }
    }

    usleep(100000);

    /* Zero legacy .bss tail region (0xE7C7600..0xE7C7F90) */
    uint8_t zbuf[0x400];
    memset(zbuf, 0, sizeof zbuf);
    uint64_t zcur = QNAV_GAME_BASE + QNAV_LEGACY_GXT_RVA;
    uint64_t zend = QNAV_GAME_BASE + QNAV_LEGACY_END_RVA;
    while (zcur < zend) {
        size_t chunk = (size_t)((zend - zcur < sizeof zbuf) ? (zend - zcur) : sizeof zbuf);
        (void)wr(zcur, zbuf, chunk);
        zcur += chunk;
    }

    /* Zero restored legacy .text caves so padding is completely clean */
    if (restored_pad && PAD_HOOK_LEN <= sizeof zbuf)
        (void)wr_prot(QNAV_GAME_BASE + old_ctrl.pad_cave_rva, zbuf, PAD_HOOK_LEN);
    if (restored_qn && QNAV_HOOK_LEN <= sizeof zbuf)
        (void)wr_prot(QNAV_GAME_BASE + old_ctrl.qn_cave_rva, zbuf, QNAV_HOOK_LEN);
    if (restored_ren && RENDER_HOOK_LEN <= sizeof zbuf)
        (void)wr_prot(QNAV_GAME_BASE + old_hud.render_cave_rva, zbuf, RENDER_HOOK_LEN);

    L("migrate: legacy cleanup complete (pad=%d qn=%d ren=%d)", restored_pad, restored_qn, restored_ren);
}

/* Uses kx_mdbg_copyout + kx_get_vmem_protection (NEVER kernel_proc_copyout, which
 * can silently succeed on unmapped PS5 addresses!). */
static int own_is_mapped_at(uint64_t rva) {
    uint64_t blk = QNAV_GAME_BASE + rva;
    for (uint32_t off = 0; off < QNAV_OWN_SZ; off += 0x4000u) {
        uint8_t b = 0;
        if (kx_mdbg_copyout(g_pid, (intptr_t)(blk + off), &b, 1) != 0)
            return 0;
        if (kx_get_vmem_protection(g_pid, (intptr_t)(blk + off), 0x4000u) < 0)
            return 0;
    }
    return 1;
}

static uint64_t find_zero_bss_range(uint64_t lo, uint64_t hi, uint64_t pref, size_t need) {
    if (hi <= lo || (hi - lo) < need) return 0;
    size_t span = (size_t)(hi - lo);
    uint8_t *buf = (uint8_t *)malloc(span);
    if (!buf) return 0;
    uint64_t found = 0;
    if (rd(QNAV_GAME_BASE + lo, buf, span)) {
        if (pref >= lo && pref + need <= hi) {
            size_t p = (size_t)(pref - lo);
            int ok = 1;
            for (size_t i = 0; i < need; i++) {
                if (buf[p + i] != 0) { ok = 0; break; }
            }
            if (ok) found = pref;
        }
        if (!found) {
            for (size_t off = 0; off + need <= span; off += 16u) {
                int ok = 1;
                for (size_t i = 0; i < need; i++) {
                    if (buf[off + i] != 0) { ok = 0; break; }
                }
                if (ok) { found = lo + (uint64_t)off; break; }
            }
        }
    }
    free(buf);
    return found;
}

static uint64_t find_free_tmp_bss(size_t need) {
    uint64_t r = find_zero_bss_range(QNAV_TMP_BSS_LO, QNAV_TMP_BSS_HI, QNAV_TMP_BSS_PREF, need);
    if (r) return r;
    return find_zero_bss_range(QNAV_TMP_BSS_WIDE_LO, QNAV_TMP_BSS_WIDE_HI, 0, need);
}

/* Returns 1 when `got` is a temporary .text padding cave (e.g. a sibling mod's one-shot
 * own_loader trampoline in 0x9369300..0x936C000) rather than a permanent hook target. */
static int is_tmp_pad_cave(uint64_t got) {
    /* v1.1.2: Cash Control >= 1.1.8 uses a PERMANENT pad cave in this same .text padding, so a
     * GOT value in this range is a normal sibling hook, never a temporary loader. */
    (void)got;
    return 0;
}

/* Executes fn(map_addr, map_sz, prot, map_flags, -1, 0) once on GTA VI's pad thread
 * via a tiny temporary trampoline chained onto scePadReadState GOT. */
static int own_call_on_pad_thread(uint64_t target_rva, uint64_t fn, uint32_t prot, uint64_t *res_out) {
    const uint64_t got_addr = QNAV_GAME_BASE + QNAV_PAD_GOT_RVA;
    uint64_t orig_pad = 0;
    uint64_t wait_t0 = now_ms();
    for (;;) {
        if (!rd(got_addr, &orig_pad, 8) || !is_pad_got_resolved(orig_pad)) {
            L("own: scePadReadState GOT not resolved (0x%llx)", (unsigned long long)orig_pad);
            return 0;
        }
        if (!is_tmp_pad_cave(orig_pad) || (now_ms() - wait_t0 >= 5000ULL))
            break;
        usleep(50000);
    }
    if (is_tmp_pad_cave(orig_pad)) {
        L("own: GOT stuck in temporary .text cave 0x%llx; aborting to avoid chaining on loader",
          (unsigned long long)orig_pad);
        return 0;
    }

    uint64_t req_rva = find_free_tmp_bss(sizeof(struct qnav_own_req));
    if (!req_rva) {
        L("own: no free 48-byte temporary .bss slot in 0x%llx..0x%llx",
          (unsigned long long)QNAV_TMP_BSS_WIDE_LO, (unsigned long long)QNAV_TMP_BSS_WIDE_HI);
        return 0;
    }

    unsigned char area[QNAV_CA_SPAN];
    if (!rd(QNAV_GAME_BASE + QNAV_CA_LO, area, sizeof area)) {
        L("own: .text padding unreadable");
        return 0;
    }
    uint64_t loader_rva = qnav_find_free_cave(area, OWN_LOADER_LEN, 0, 16);
    if (!loader_rva) loader_rva = qnav_find_free_cave(area, OWN_LOADER_LEN, 0, 8);
    if (!loader_rva) {
        L("own: no free .text slot for own_loader (%u bytes)", (unsigned)OWN_LOADER_LEN);
        return 0;
    }

    uint64_t req_addr    = QNAV_GAME_BASE + req_rva;
    uint64_t loader_addr = QNAV_GAME_BASE + loader_rva;
    unsigned char patched[256], verify[256];
    if (OWN_LOADER_LEN > sizeof patched ||
        !qnav_patch_cave_multi(patched, OWN_LOADER_CAVE, OWN_LOADER_LEN,
                               OWN_LOADER_REL_COUNT, OWN_LOADER_REL_OFFS, OWN_LOADER_REL_ADDENDS,
                               loader_addr, req_addr) ||
        !wr_prot(loader_addr, patched, OWN_LOADER_LEN) ||
        !rd(loader_addr, verify, OWN_LOADER_LEN) ||
        memcmp(patched, verify, OWN_LOADER_LEN) != 0) {
        L("own: loader cave write/verify failed @ 0x%llx", (unsigned long long)loader_addr);
        return 0;
    }

    struct qnav_own_req req;
    memset(&req, 0, sizeof req);
    req.orig_pad  = orig_pad;
    req.fn_call   = fn;
    req.map_addr  = QNAV_GAME_BASE + target_rva;
    req.map_res   = 0;
    req.req       = 1u;
    req.prot      = prot;
    req.map_sz    = QNAV_OWN_SZ;
    req.map_flags = 0x5012u; /* MAP_PRIVATE | MAP_FIXED | MAP_ANON | MAP_EXCL */
    if (!wr(req_addr, &req, sizeof req)) {
        L("own: temp req write failed @ 0x%llx", (unsigned long long)req_addr);
        return 0;
    }

    if (!wr_prot(got_addr, &loader_addr, 8)) {
        L("own: failed to chain temporary own_loader onto GOT");
        uint8_t z[256];
        memset(z, 0, sizeof z);
        (void)wr(req_addr, z, sizeof req);
        (void)wr_prot(loader_addr, z, OWN_LOADER_LEN);
        return 0;
    }

    uint64_t t0 = now_ms();
    uint32_t state = 0;
    while (now_ms() - t0 < 5000ULL) {
        if (poll_stop_request()) break;
        if (rd(req_addr + offsetof(struct qnav_own_req, req), &state, 4) && state == 2u)
            break;
        usleep(5000);
    }

    uint64_t map_res = 0;
    (void)rd(req_addr + offsetof(struct qnav_own_req, map_res), &map_res, 8);

    /* Restore GOT ONLY if nobody else chained onto loader_addr during the ~16 ms window. */
    uint64_t cur_got = 0;
    if (rd(got_addr, &cur_got, 8) && cur_got == loader_addr) {
        (void)wr_prot(got_addr, &orig_pad, 8);
        usleep(100000);
        uint8_t z[256];
        memset(z, 0, sizeof z);
        (void)wr_prot(loader_addr, z, OWN_LOADER_LEN);
        (void)wr(req_addr, z, sizeof req);
    } else {
        L("own: another mod chained onto loader_addr=0x%llx; keeping passthrough intact",
          (unsigned long long)loader_addr);
    }

    L("own: pad thread fn=0x%llx target=0x%llx prot=%u -> state=%u res=0x%llx (%llu ms)",
      (unsigned long long)fn, (unsigned long long)(QNAV_GAME_BASE + target_rva),
      (unsigned)prot, (unsigned)state, (unsigned long long)map_res,
      (unsigned long long)(now_ms() - t0));

    if (state != 2u) return 0;
    if (res_out) *res_out = map_res;
    return 1;
}

static int own_ensure(void) {
    static const uint64_t OWN_CANDIDATES[] = {
        0xE900000ULL, 0xE940000ULL, 0xE980000ULL, 0xE9C0000ULL, 0xEA00000ULL,
        0xEB00000ULL, 0xEC00000ULL, 0xED00000ULL, 0xEE00000ULL, 0xEF00000ULL
    };
    const size_t n_cands = sizeof(OWN_CANDIDATES) / sizeof(OWN_CANDIDATES[0]);
    g_own_ready = 0;

    /* Pass 1: reattach to any already-mapped candidate carrying our QNAV control block. */
    for (size_t i = 0; i < n_cands; i++) {
        uint64_t rva = OWN_CANDIDATES[i];
        if (!own_is_mapped_at(rva)) continue;
        uint32_t magic = 0;
        if (kx_mdbg_copyout(g_pid, (intptr_t)(QNAV_GAME_BASE + rva + QNAV_OWN_CTRL_OFF), &magic, 4) == 0 &&
            magic == QNAV_CTRL_MAGIC) {
            uint64_t blk = QNAV_GAME_BASE + rva;
            int mp = kx_mprotect(g_pid, (intptr_t)blk, QNAV_OWN_SZ, PROT_READ | PROT_WRITE | PROT_EXEC);
            g_own_rva = rva;
            g_own_ready = 1;
            L("own: reattached 64 KiB RWX block @ 0x%llx (RVA 0x%llx, mprotect=%d)",
              (unsigned long long)blk, (unsigned long long)rva, mp);
            return 1;
        }
    }

    uint64_t mm = 0;
    static const char *const libs[] = { "libkernel.sprx", "libkernel_web.sprx", "libkernel_sys.sprx" };
    uint32_t lh = 0;
    for (int i = 0; i < 3 && !mm; i++) {
        if (!kx_dynlib_handle(g_pid, libs[i], &lh) && lh)
            mm = (uint64_t)kx_dynlib_dlsym(g_pid, lh, "mmap");
    }
    if (!mm || (int64_t)mm < 0) {
        L("own: libkernel mmap not found yet; will retry");
        return 0;
    }

    /* Pass 2: allocate the first free unmapped 64 KiB candidate slot. */
    static uint8_t zpage[0x4000];
    memset(zpage, 0, sizeof zpage);
    static const uint8_t stub[6] = { 0xB8u, 0x51u, 0x4Eu, 0x41u, 0x56u, 0xC3u };

    for (size_t i = 0; i < n_cands; i++) {
        uint64_t rva = OWN_CANDIDATES[i];
        uint64_t blk = QNAV_GAME_BASE + rva;
        if (own_is_mapped_at(rva)) {
            L("own: candidate RVA 0x%llx already mapped by another mod; skipping", (unsigned long long)rva);
            continue;
        }

        uint64_t r = (uint64_t)-1;
        if (!own_call_on_pad_thread(rva, mm, PROT_READ | PROT_WRITE | PROT_EXEC, &r) || r != blk) {
            r = (uint64_t)-1;
            if (!own_call_on_pad_thread(rva, mm, PROT_READ | PROT_WRITE, &r) || r != blk) {
                L("own: candidate RVA 0x%llx mmap failed (res=0x%llx); trying next",
                  (unsigned long long)rva, (unsigned long long)r);
                continue;
            }
        }

        int mp = kx_mprotect(g_pid, (intptr_t)blk, QNAV_OWN_SZ, PROT_READ | PROT_WRITE | PROT_EXEC);
        if (mp != 0) {
            L("own: candidate RVA 0x%llx mprotect RWX failed (rc=%d)", (unsigned long long)rva, mp);
            return 0;
        }

        int zero_ok = 1;
        for (uint32_t off = 0; off < QNAV_OWN_SZ; off += 0x4000u) {
            if (kx_proc_copyin(g_pid, zpage, (intptr_t)(blk + off), sizeof zpage) != 0) {
                L("own: page zero failed at RVA 0x%llx off=0x%x", (unsigned long long)rva, (unsigned)off);
                zero_ok = 0;
                break;
            }
        }
        if (!zero_ok) continue;

        uint32_t head = 1u, tail = 1u;
        if (kx_mdbg_copyout(g_pid, (intptr_t)blk, &head, 4) != 0 ||
            kx_mdbg_copyout(g_pid, (intptr_t)(blk + QNAV_OWN_SZ - 4u), &tail, 4) != 0 ||
            head != 0u || tail != 0u) {
            L("own: head/tail verify failed at RVA 0x%llx (head=0x%x tail=0x%x)",
              (unsigned long long)rva, (unsigned)head, (unsigned)tail);
            continue;
        }

        uint64_t exec_addr = blk + QNAV_OWN_EXEC_OFF;
        if (!wr(exec_addr, stub, sizeof stub)) {
            L("own: exec test stub write failed at RVA 0x%llx", (unsigned long long)rva);
            continue;
        }
        uint64_t tr = 0;
        int eok = own_call_on_pad_thread(rva, exec_addr, 0u, &tr);
        uint8_t sz6[6] = { 0 };
        (void)wr(exec_addr, sz6, sizeof sz6);
        if (!eok || (uint32_t)tr != QNAV_CTRL_MAGIC) {
            L("own: exec test FAILED at RVA 0x%llx (ok=%d res=0x%llx)",
              (unsigned long long)rva, eok, (unsigned long long)tr);
            return 0;
        }

        g_own_rva = rva;
        g_own_ready = 1;
        L("own: 64 KiB RWX block ready @ 0x%llx (RVA 0x%llx, exec test PASS)",
          (unsigned long long)blk, (unsigned long long)rva);
        return 1;
    }

    L("own: all %zu candidate own-block slots exhausted", n_cands);
    return 0;
}

static int wait_for_game_and_mvfg_inner(time_t attach_sec) {
    int got_ready = 0;
    for (int i = 0; i < 600; i++) {
        if (poll_stop_request()) return 0;
        int mv_l = 0, mv_a = 0, fg = 0;
        if (find_game_pid(&mv_l, &mv_a, &fg) != g_pid) return 0;
        if (mv_l) g_mvfg_loader = 1;
        if (mv_a) g_mvfg_auto = 1;
        if (fg)   g_fgng = 1;
        uint64_t got = 0;
        if (rd(QNAV_GAME_BASE + QNAV_PAD_GOT_RVA, &got, 8) && is_pad_got_resolved(got)) {
            L("attach: scePadReadState GOT resolved at 0x%llx", (unsigned long long)got);
            got_ready = 1;
            break;
        }
        usleep(100000);
    }
    if (!got_ready) return 0;

    if (g_fgng) {
        uint64_t got = 0;
        if (rd(QNAV_GAME_BASE + QNAV_PAD_GOT_RVA, &got, 8) &&
            got >= 0x800000000ULL && got < 0x801000000ULL &&
            (time(NULL) - attach_sec) < 10) {
            /* Short 1.5s settle so fgng's probe core-load finishes, while still hooking
             * before fgng's ~t+13s game_pad hook (keeps fgng in proven controller hooked 0 mode). */
            L("attach: ps5-fg-ng detected; pausing 1.5s before hooking (keeping fgng game_pad off)");
            for (int w = 0; w < 15; w++) {
                if (poll_stop_request()) return 0;
                int mv_l = 0, mv_a = 0, fg = 0;
                if (find_game_pid(&mv_l, &mv_a, &fg) != g_pid) return 0;
                usleep(100000);
            }
        }
    }

    if (!g_mvfg_loader && !g_mvfg_auto)
        return 1;

    L("attach: ps5-mvfg detected (loader=%d auto=%d); waiting for init...", g_mvfg_loader, g_mvfg_auto);
    uint64_t start_ms = now_ms();
    uint64_t loader_done_at = 0;
    int saw_loader = g_mvfg_loader;

    for (int i = 0; i < 3000; i++) {
        if (poll_stop_request()) return 0;
        int mv_ldr = 0, mv_auto = 0, fg = 0;
        if (find_game_pid(&mv_ldr, &mv_auto, &fg) != g_pid) return 0;
        if (mv_ldr) saw_loader = 1;

        uint64_t as_magic = 0, as_run = 1, as_called = 0, got = 0;
        rd(QNAV_GAME_BASE + MVFG_AS_RVA, &as_magic, 8);
        rd(QNAV_GAME_BASE + MVFG_AS_RVA + MVFG_AS_RUN_OFF, &as_run, 8);
        rd(QNAV_GAME_BASE + MVFG_AS_RVA + MVFG_AS_CALLED_OFF, &as_called, 8);
        rd(QNAV_GAME_BASE + QNAV_PAD_GOT_RVA, &got, 8);

        if (as_magic == MVFG_AS_MAGIC && as_called == 1 && as_run == 0) {
            if (loader_done_at == 0) loader_done_at = now_ms();
            if (is_pad_got_resolved(got) && (got < 0x800000000ULL || got >= 0x801000000ULL)) {
                L("attach: ps5-mvfg settled at 0x%llx; pausing 1.5s for sibling payloads", (unsigned long long)got);
                for (int w = 0; w < 15; w++) {
                    if (poll_stop_request()) return 0;
                    usleep(100000);
                }
                return 1;
            }
            if (now_ms() - loader_done_at >= 3000ULL) return 1;
        } else if (saw_loader && !mv_ldr && as_called != 1 && (now_ms() - start_ms >= 2000ULL)) {
            return 1;
        } else if (!saw_loader && mv_auto && as_magic == 0 && (now_ms() - start_ms >= 12000ULL)) {
            return 1;
        }
        usleep(100000);
    }
    return 1;
}

/* With ps5-mvfg (no fgng): do not hook anything until the game world is really loaded and
 * frame-gen has been running quietly for a while. Hooking during mvfg's own start-up /
 * loading-screen phase crashed the game. fgng keeps its original (earlier) timing. */
static int wait_for_game_and_mvfg(time_t attach_sec) {
    if (!wait_for_game_and_mvfg_inner(attach_sec)) return 0;
    if ((!g_mvfg_loader && !g_mvfg_auto) || g_fgng) return 1;

    uint64_t t0 = now_ms();
    uint64_t world_since = 0;
    uint64_t last_got = 0;
    uint64_t got_since = now_ms();
    int logged = 0;
    for (;;) {
        if (poll_stop_request()) return 0;
        int mv_l = 0, mv_a = 0, fg = 0;
        if (find_game_pid(&mv_l, &mv_a, &fg) != g_pid) return 0;

        uint64_t got = 0;
        (void)rd(QNAV_GAME_BASE + QNAV_PAD_GOT_RVA, &got, 8);
        if (got != last_got) { last_got = got; got_since = now_ms(); }

        uint64_t qn_obj = 0;
        int world = (rd(QNAV_GLOBAL_QN_CTRL, &qn_obj, 8) && qn_obj > 0x100000ULL);
        if (world && !world_since) world_since = now_ms();
        if (!world) world_since = 0;

        if (!logged) {
            L("attach: ps5-mvfg mode: waiting for loaded game world + stable hooks before attaching");
            logged = 1;
        }
        /* world loaded >= 20 s, pad GOT unchanged >= 10 s */
        if (world_since && now_ms() - world_since >= 20000ULL && now_ms() - got_since >= 10000ULL) {
            L("attach: game world ready (waited %llu s); attaching", (unsigned long long)((now_ms() - t0) / 1000ULL));
            return 1;
        }
        usleep(250000);
    }
}

/* =========================================================================
 * Native In-Game GPU Radial Wheel HUD (3 pinned RGBA8 textures + 9 quads)
 * ========================================================================= */
static uint32_t *g_hub_px = NULL;

struct qnav_tex_slot {
    uint64_t tex_ui;
    uint64_t grc;
    uint64_t img;
    uint64_t px_mem;
    uint32_t w;
    uint32_t h;
};

struct qnav_hud_mgr {
    int ready;
    int tex_ok;
    int render_hook_ok;
    struct qnav_tex_slot tex[QNAV_HUD_TEX_COUNT]; /* 0=wheel, 1=atlas, 2=hub */
    uint32_t grc_fmt;

    /* Critically-damped spring animation state (zero GPU writes while moving!) */
    float open_t;       /* 0.0 (hidden) .. 1.0 (settled) */
    float open_vel;
    float anim_angle;   /* continuous 5-slot ring position */
    float angle_vel;
    float target_angle;
    float snap_pulse;   /* 1.0 -> 0.0 lock-in pulse on tab/button press */
    uint64_t last_tick_ms;

    int hub_dirty;
    int last_preset;
    int last_tier;
    int last_edge;
    int last_cnt;
    int last_ev;
    int last_drop;
};

/* Dedicated 120 Hz HUD animation thread target (decoupled from blip scanning!) */
struct qnav_hud_target {
    int      want_open;
    int      hud_enabled;
    int      preset;
    int      tier_idx;
    int      edge_arrows;
    int      marker_cnt;
    int      veh_is_ev;
    int      dropoff_active;
    int      ui_pos;
    int      auto_radius_m;
    int      tier_counts[3];
    int      show_prompts;
    uint32_t tab_seq;
    int      tab_immediate;
    uint32_t pulse_seq;
    float    pulse_amt;
    uint32_t dirty_seq;
    int      stop;
};

static pthread_mutex_t g_hud_mx = PTHREAD_MUTEX_INITIALIZER;
static struct qnav_hud_target g_hud_tgt;
static pthread_t g_hud_tid;
static pthread_t g_hub_tid;
static int g_hud_thread_running = 0;

/* =========================================================================
 * Native GTA VI GXT2 Prompt Injector ("Markers" [L1][R1] row, verified live)
 * ========================================================================= */
struct qnav_gxt_slot {
    uint64_t obj_addr;
    uint64_t orig_ptr;
    char     orig_text[32];
    int      ready;
    int      patched;
};

struct qnav_gxt_mgr {
    int bank_ok;
    int armed;
    struct qnav_gxt_slot slots[QNAV_GXT_MARKERS_COUNT];
    int slot_cnt;
    uint64_t pulse_until_ms[4]; /* L2, R2, Cross, Touchpad */
    char last_markers[QNAV_GXT_BUF_CAP];
};

static void gxt_init(struct qnav_gxt_mgr *gm, int quiet) {
    memset(gm, 0, sizeof *gm);
    uint64_t vt = 0;
    if (!rd(QNAV_GXT_BANK_BASE, &vt, 8) || vt != QNAV_GXT_BANK_VTABLE) {
        if (!quiet) {
            L("gxt: bank @ 0x%llx vt=0x%llx mismatch; native prompts waiting",
              (unsigned long long)QNAV_GXT_BANK_BASE, (unsigned long long)vt);
        }
        return;
    }
    gm->bank_ok = 1;
    int ok_cnt = 0;
    for (uint32_t i = 0; i < QNAV_GXT_MARKERS_COUNT; i++) {
        struct qnav_gxt_slot *s = &gm->slots[gm->slot_cnt++];
        uint64_t cls = 0, ptr = 0;
        if (rd(QNAV_GXT_MARKERS_OBJS[i], &cls, 8) && cls == QNAV_GXT_TXT_CLASS &&
            rd(QNAV_GXT_MARKERS_OBJS[i] + 8ULL, &ptr, 8) && ptr > 0x100000ULL) {
            memset(s->orig_text, 0, sizeof s->orig_text);
            (void)rd(ptr, s->orig_text, sizeof s->orig_text - 1);
            s->obj_addr = QNAV_GXT_MARKERS_OBJS[i];
            s->orig_ptr = ptr;
            s->ready = 1;
            ok_cnt++;
            L("gxt: verified slot %u obj=0x%llx orig='%s'",
              (unsigned)i, (unsigned long long)s->obj_addr, s->orig_text);
        }
    }
    L("gxt: native prompt bank ready (%d/%d Markers slots verified)", ok_cnt, gm->slot_cnt);
}

static void gxt_restore(struct qnav_gxt_mgr *gm) {
    if (!gm || !gm->bank_ok) return;
    int restored = 0;
    for (int i = 0; i < gm->slot_cnt; i++) {
        struct qnav_gxt_slot *s = &gm->slots[i];
        if (s->ready && s->patched) {
            if (wr(s->obj_addr + 8ULL, &s->orig_ptr, 8)) {
                s->patched = 0;
                restored++;
            }
        }
    }
    gm->armed = 0;
    gm->last_markers[0] = 0;
    if (restored) L("gxt: restored %d Markers prompt slots", restored);
}

static void gxt_trigger_pulse(struct qnav_gxt_mgr *gm, int bit_idx, uint64_t t_now) {
    if (!gm || bit_idx < 0 || bit_idx >= 4) return;
    gm->pulse_until_ms[bit_idx] = t_now + 220ULL;
}

static void gxt_update(struct qnav_gxt_mgr *gm, int want_arm, int preset, int tier_idx,
                       int edge_arrows, const struct qnav_cfg *cfg, uint64_t t_now) {
    if (!gm || !gm->bank_ok) return;
    if (!want_arm || !cfg || !cfg->show_prompts) {
        if (gm->armed) gxt_restore(gm);
        return;
    }

    uint32_t pulse_mask = 0u;
    for (int b = 0; b < 4; b++) {
        if (t_now < gm->pulse_until_ms[b])
            pulse_mask |= (1u << b);
    }

    struct qnav_hud_state st;
    memset(&st, 0, sizeof st);
    st.preset = preset;
    st.tier_idx = tier_idx;
    st.edge_arrows = edge_arrows;
    st.tier_counts[0] = cfg->tier_counts[0];
    st.tier_counts[1] = cfg->tier_counts[1];
    st.tier_counts[2] = cfg->tier_counts[2];
    st.show_prompts = 1;

    char buf_m[QNAV_GXT_BUF_CAP];
    qnav_format_native_prompt(buf_m, sizeof buf_m, &st, "Markers", pulse_mask);

    uint64_t dst_m = QNAV_GAME_BASE + own_gxt_rva();
    if (!gm->armed || strcmp(buf_m, gm->last_markers) != 0) {
        if (wr(dst_m, buf_m, strlen(buf_m) + 1))
            snprintf(gm->last_markers, sizeof gm->last_markers, "%s", buf_m);
    }

    if (!gm->armed) {
        for (int i = 0; i < gm->slot_cnt; i++) {
            struct qnav_gxt_slot *s = &gm->slots[i];
            if (!s->ready) continue;
            if (wr(s->obj_addr + 8ULL, &dst_m, 8))
                s->patched = 1;
        }
        gm->armed = 1;
    }
}

static int hud_check_tex(int idx, uint64_t img, uint64_t tex, uint32_t exp_w, uint32_t exp_h,
                         uint64_t *grc_out, uint64_t *px_mem_out, uint32_t *fmt_out) {
    uint64_t link = 0, vt = 0, p60 = 0, g = 0, m_tex = 0, mem = 0;
    uint16_t wh[2] = { 0, 0 };
    uint32_t f3c = 0, f40 = 0, f44 = 0, alloc_sz = 0;
    uint8_t probe[64];
    if (!img || !tex) return 0;
    if (!rd(img + 0x10ULL, &link, 8) || link != tex) return 0;
    if (!rd(tex, &vt, 8) || vt != QNAV_GAME_BASE + QNAV_TEX_VT_RVA) return 0;
    if (!rd(tex + 0x60ULL, &p60, 8) || !p60 || !rd(p60, &g, 8)) return 0;
    if (g < 0x100000000ULL || (g & 7ULL)) return 0;
    if (!rd(g + 0x28ULL, &m_tex, 8) || m_tex < 0x100000ULL) return 0;
    if (!rd(g + 0x38ULL, wh, 4) || wh[0] != exp_w || wh[1] != exp_h) return 0;
    if (!rd(g + 0x3CULL, &f3c, 4) || !rd(g + 0x40ULL, &f40, 4) ||
        !rd(g + 0x44ULL, &f44, 4) || !rd(g + 0x54ULL, &alloc_sz, 4)) return 0;
    if (!rd(g + 0x18ULL, &mem, 8) || mem < 0x100000000ULL || (mem & 0xFFULL)) return 0;
    uint32_t exp_sz = (uint32_t)(exp_w * exp_h * 4u);
    if (!rd(mem, probe, sizeof probe) ||
        !rd(mem + (uint64_t)exp_sz - sizeof probe, probe, sizeof probe)) {
        L("hud: panel %d px_mem=0x%llx head/tail unreadable", idx, (unsigned long long)mem);
        return 0;
    }
    if (fmt_out) *fmt_out = f3c;
    L("hud: panel %d grc=0x%llx +28=0x%llx +3c=0x%x +40=0x%x +44=0x%x +54=0x%x px=0x%llx %ux%u",
      idx, (unsigned long long)g, (unsigned long long)m_tex,
      (unsigned)f3c, (unsigned)f40, (unsigned)f44, (unsigned)alloc_sz,
      (unsigned long long)mem, (unsigned)wh[0], (unsigned)wh[1]);
    if (f3c != QNAV_GRC_FMT_LINEAR_RGBA8) {
        L("hud: panel %d grc+0x3c=0x%x != 0x%x (non-linear); refusing unsafe GPU write",
          idx, (unsigned)f3c, (unsigned)QNAV_GRC_FMT_LINEAR_RGBA8);
        return 0;
    }
    if (alloc_sz != exp_sz) {
        L("hud: panel %d grc+0x54=0x%x != expected 0x%x; refusing unsafe GPU write",
          idx, (unsigned)alloc_sz, (unsigned)exp_sz);
        return 0;
    }
    if (grc_out) *grc_out = g;
    if (px_mem_out) *px_mem_out = mem;
    return 1;
}

static int install_render_hook(uint64_t *cave_rva_out, uint64_t *chained_flush_out) {
    const uint64_t hud_addr  = QNAV_GAME_BASE + own_hud_rva();
    const uint64_t ren_rva   = own_render_rva();
    const uint64_t call_addr = QNAV_FLUSH_CALL_ADDR;
    const unsigned char vanilla_call[5] = { 0xE8u, 0x3Bu, 0xF2u, 0xFFu, 0xFFu };
    uint64_t chained_flush = QNAV_FN_HAL_FLUSH;

    struct qnav_hud_blk existing_hud;
    memset(&existing_hud, 0, sizeof existing_hud);
    int have_hud = rd(hud_addr, &existing_hud, sizeof existing_hud) &&
                   existing_hud.magic == QNAV_HUD_MAGIC;

    unsigned char cur_call[5];
    if (!rd(call_addr, cur_call, 5)) {
        L("hud: flush call site 0x%llx unreadable", (unsigned long long)call_addr);
        return 0;
    }

    int is_vanilla = (memcmp(cur_call, vanilla_call, 5) == 0);
    if (!is_vanilla) {
        uint64_t cur_target = 0;
        if (!qnav_decode_call_rel32(cur_call, call_addr, &cur_target)) {
            L("hud: unexpected bytes at 0x%llx: %02x %02x %02x %02x %02x",
              (unsigned long long)call_addr,
              cur_call[0], cur_call[1], cur_call[2], cur_call[3], cur_call[4]);
            return 0;
        }
        if (have_hud && existing_hud.render_cave_rva == ren_rva &&
            cur_target == QNAV_GAME_BASE + ren_rva) {
            uint64_t prev_fn = existing_hud.fn_hal_flush ? existing_hud.fn_hal_flush : QNAV_FN_HAL_FLUSH;
            unsigned char cur_code[2048];
            if (existing_hud.version == QNAV_HUD_ABI_VER &&
                RENDER_HOOK_LEN <= sizeof cur_code &&
                rd(QNAV_GAME_BASE + ren_rva, cur_code, RENDER_HOOK_LEN) &&
                qnav_cave_matches_multi(cur_code, RENDER_HOOK_CAVE, RENDER_HOOK_LEN,
                                        RENDER_HOOK_REL_COUNT, RENDER_HOOK_REL_OFFS, RENDER_HOOK_REL_ADDENDS,
                                        QNAV_GAME_BASE + ren_rva, hud_addr)) {
                if (cave_rva_out) *cave_rva_out = ren_rva;
                if (chained_flush_out) *chained_flush_out = prev_fn;
                L("hud: reattached own-block render cave @ 0x%llx",
                  (unsigned long long)(QNAV_GAME_BASE + ren_rva));
                return 1;
            }
            unsigned char restore_call[5];
            if (!qnav_encode_call_rel32(restore_call, call_addr, prev_fn))
                memcpy(restore_call, vanilla_call, 5);
            L("hud: restoring old render call -> 0x%llx", (unsigned long long)prev_fn);
            if (!wr_prot(call_addr, restore_call, 5)) return 0;
            chained_flush = prev_fn;
            usleep(50000);
        } else {
            /* Chain cleanly behind another mod's HAL::Flush call rel32 hook. */
            chained_flush = cur_target;
            L("hud: chaining HAL::Flush behind existing hook @ 0x%llx",
              (unsigned long long)cur_target);
        }
    }

    if (RENDER_HOOK_LEN > 0x800u) {
        L("hud: render_hook too large for own slot (%u > 2048)", (unsigned)RENDER_HOOK_LEN);
        return 0;
    }
    unsigned char patched[2048], verify[2048];
    uint64_t cave_addr = QNAV_GAME_BASE + ren_rva;
    if (!qnav_patch_cave_multi(patched, RENDER_HOOK_CAVE, RENDER_HOOK_LEN,
                               RENDER_HOOK_REL_COUNT, RENDER_HOOK_REL_OFFS, RENDER_HOOK_REL_ADDENDS,
                               cave_addr, hud_addr) ||
        !wr(cave_addr, patched, RENDER_HOOK_LEN) ||
        !rd(cave_addr, verify, RENDER_HOOK_LEN) ||
        memcmp(patched, verify, RENDER_HOOK_LEN) != 0) {
        L("hud: render cave write/verify failed @ 0x%llx", (unsigned long long)cave_addr);
        return 0;
    }
    if (cave_rva_out) *cave_rva_out = ren_rva;
    if (chained_flush_out) *chained_flush_out = chained_flush;
    L("hud: installed own-block render cave @ 0x%llx (%u bytes, next=0x%llx)",
      (unsigned long long)cave_addr, (unsigned)RENDER_HOOK_LEN, (unsigned long long)chained_flush);
    return 1;
}

static int hud_create_tex_slot(int idx, uint32_t w, uint32_t h, uint64_t tm, uint64_t pc,
                               const uint32_t *init_px,
                               struct qnav_tex_slot *out_s, uint32_t *fmt_out) {
    const uint64_t hud_addr = QNAV_GAME_BASE + own_hud_rva();

    /* 1) Request RawImage creation on game UI thread (qnav_hook.S) */
    uint32_t req1 = 1u, zero = 0u;
    if (!wr(hud_addr + offsetof(struct qnav_hud_blk, tex_done), &zero, 4) ||
        !wr(hud_addr + offsetof(struct qnav_hud_blk, tex_w), &w, 4) ||
        !wr(hud_addr + offsetof(struct qnav_hud_blk, tex_h), &h, 4) ||
        !wr(hud_addr + offsetof(struct qnav_hud_blk, tex_req), &req1, 4)) {
        L("hud: panel %d RawImage request write failed", idx);
        return 0;
    }
    uint32_t done = 0;
    uint64_t t0 = now_ms();
    while (now_ms() - t0 < 8000ULL) {
        (void)rd(hud_addr + offsetof(struct qnav_hud_blk, tex_done), &done, 4);
        if (done != 0) break;
        usleep(10000);
    }
    if (done != 1u) {
        L("hud: panel %d RawImage timeout/err (done=%u)", idx, (unsigned)done);
        return 0;
    }
    uint64_t img = 0;
    if (!rd(hud_addr + offsetof(struct qnav_hud_blk, tex_img), &img, 8) || !img) {
        L("hud: panel %d RawImage ptr null", idx);
        return 0;
    }
    struct { uint32_t w, h; uint64_t pitch, size, data; } idesc = { 0, 0, 0, 0, 0 };
    uint64_t dp = 0;
    if (!rd(img + 0x38ULL, &dp, 8) || !dp || !rd(dp, &idesc, sizeof idesc) ||
        idesc.w != w || idesc.h != h || !idesc.data || idesc.pitch < (uint64_t)w * 4ULL) {
        L("hud: panel %d RawImage desc bad (%ux%u pitch=%llu data=0x%llx)",
          idx, (unsigned)idesc.w, (unsigned)idesc.h,
          (unsigned long long)idesc.pitch, (unsigned long long)idesc.data);
        return 0;
    }
    /* Stage initial pixels (rasterized wheel/atlas OR zeros for hub) into RawImage CPU buffer
     * BEFORE CreateTexture so GTA VI's native texture uploader moves all 4 MiB cleanly! */
    static uint8_t zero_row[QNAV_HUD_WHEEL_W * 4u];
    const size_t row_bytes = (size_t)w * 4u;
    if (!init_px) memset(zero_row, 0, row_bytes);
    for (uint32_t r = 0; r < h; r++) {
        const void *src = init_px
            ? (const void *)((const uint8_t *)init_px + (size_t)r * row_bytes)
            : (const void *)zero_row;
        if (!wr(idesc.data + (uint64_t)r * idesc.pitch, src, row_bytes)) {
            L("hud: panel %d initial staging write failed at row %u", idx, (unsigned)r);
            return 0;
        }
    }

    /* 2) Request Scaleform TextureManager->CreateTexture via helper thread */
    uint32_t req3 = 3u;
    if (!wr(hud_addr + offsetof(struct qnav_hud_blk, tex_tm), &tm, 8) ||
        !wr(hud_addr + offsetof(struct qnav_hud_blk, tex_pthread_create), &pc, 8) ||
        !wr(hud_addr + offsetof(struct qnav_hud_blk, tex_done), &zero, 4) ||
        !wr(hud_addr + offsetof(struct qnav_hud_blk, tex_req), &req3, 4)) {
        L("hud: panel %d CreateTexture request write failed", idx);
        return 0;
    }
    done = 0;
    t0 = now_ms();
    while (now_ms() - t0 < 10000ULL) {
        (void)rd(hud_addr + offsetof(struct qnav_hud_blk, tex_done), &done, 4);
        if (done >= 3u) break;
        usleep(15000);
    }
    if (done != 3u) {
        L("hud: panel %d CreateTexture timeout/err (done=%u)", idx, (unsigned)done);
        return 0;
    }
    uint64_t tex_ui = 0, grc = 0, px_mem = 0;
    if (!rd(hud_addr + offsetof(struct qnav_hud_blk, tex_ui), &tex_ui, 8) ||
        !hud_check_tex(idx, img, tex_ui, w, h, &grc, &px_mem, fmt_out)) {
        L("hud: panel %d texture check failed (img=0x%llx tex=0x%llx)",
          idx, (unsigned long long)img, (unsigned long long)tex_ui);
        return 0;
    }

    /* 3) Pin grcTexture refcount (+0x46) so the game never frees it */
    uint16_t rc = 0, rc_new = 0, rc_chk = 0;
    if (!rd(grc + 0x46ULL, &rc, 2)) {
        L("hud: panel %d grc refcount unreadable", idx);
        return 0;
    }
    rc_new = (uint16_t)(rc + 1u);
    if (!wr(grc + 0x46ULL, &rc_new, 2) || !rd(grc + 0x46ULL, &rc_chk, 2) || rc_chk != rc_new) {
        L("hud: panel %d grc pin failed", idx);
        return 0;
    }

    memset(out_s, 0, sizeof *out_s);
    out_s->tex_ui = tex_ui;
    out_s->grc    = grc;
    out_s->img    = img;
    out_s->px_mem = px_mem;
    out_s->w      = w;
    out_s->h      = h;
    L("hud: tex %d ready (tex=0x%llx grc=0x%llx px=0x%llx %ux%u pitch=%llu rc=%u->%u)",
      idx, (unsigned long long)tex_ui, (unsigned long long)grc, (unsigned long long)px_mem,
      (unsigned)w, (unsigned)h, (unsigned long long)idesc.pitch, (unsigned)rc, (unsigned)rc_new);
    return 1;
}

static void hud_init(struct qnav_hud_mgr *hm, const struct qnav_cfg *cfg, int quiet) {
    memset(hm, 0, sizeof *hm);
    hm->last_preset = -1;
    hm->last_tier = -1;
    hm->last_edge = -1;
    hm->last_cnt = -1;
    hm->last_ev = -1;
    hm->last_drop = -1;
    hm->hub_dirty = 1;

    if (!qnav_hud_init_font()) {
        L("hud: embedded font init failed");
        return;
    }

    const uint64_t hud_addr  = QNAV_GAME_BASE + own_hud_rva();
    const uint64_t ctrl_addr = QNAV_GAME_BASE + own_ctrl_rva();

    /* Find Scaleform HAL_A / HAL_B and its TextureManager */
    uint64_t hal = 0, tm = 0;
    static const uint64_t hal_rvas[2] = { QNAV_HAL_A_RVA, QNAV_HAL_B_RVA };
    for (int i = 0; i < 2 && !tm; i++) {
        uint64_t hcand = 0, hvt = 0, tcand = 0, tvt = 0;
        if (rd(QNAV_GAME_BASE + hal_rvas[i], &hcand, 8) && hcand > 0x100000ULL &&
            rd(hcand, &hvt, 8) && hvt == QNAV_GAME_BASE + QNAV_HAL_VT_RVA &&
            rd(hcand + 0x9E80ULL, &tcand, 8) && tcand > 0x100000ULL &&
            rd(tcand, &tvt, 8) && tvt == QNAV_GAME_BASE + QNAV_TM_VT_RVA) {
            hal = hcand;
            tm  = tcand;
        }
    }
    if (!hal || !tm) {
        if (!quiet) {
            L("hud: Scaleform HAL/TM not found (hal=0x%llx tm=0x%llx); will retry in-game",
              (unsigned long long)hal, (unsigned long long)tm);
        }
        return;
    }

    uint64_t render_cave_rva = 0, chained_flush = QNAV_FN_HAL_FLUSH;
    if (!install_render_hook(&render_cave_rva, &chained_flush)) {
        L("hud: render hook install failed; falling back to toast");
        return;
    }

    struct qnav_hud_blk blk;
    memset(&blk, 0, sizeof blk);
    blk.magic              = QNAV_HUD_MAGIC;
    blk.version            = QNAV_HUD_ABI_VER;
    blk.ui_enabled         = 0u; /* enable ONLY after all 3 textures ready */
    blk.render_cave_rva    = render_cave_rva;
    blk.target_hal         = hal;
    blk.fn_rawimage_create = QNAV_FN_RAWIMAGE_CREATE;
    blk.fn_tm_create_tex   = QNAV_FN_TM_CREATE_TEX;
    blk.fn_hal_flush       = chained_flush;
    blk.fn_apply_blend     = QNAV_FN_APPLY_BLEND;
    blk.fn_apply_raster    = QNAV_FN_APPLY_RASTER;
    blk.fn_set_shader      = QNAV_FN_SET_SHADER;
    blk.fn_set_uniform     = QNAV_FN_SET_UNIFORM;
    blk.fn_set_mvp_tex     = QNAV_FN_SET_MVP_TEX;
    blk.fn_set_quad_vb     = QNAV_FN_SET_QUAD_VB;
    blk.fn_draw_prim       = QNAV_FN_DRAW_PRIM;
    blk.fn_cache_flush     = QNAV_FN_CACHE_FLUSH;
    blk.drawn_frame_id     = 0xFFFFFFFFu;
    blk.passes_per_frame   = 1u;

    if (!wr(hud_addr, &blk, sizeof blk)) {
        L("hud: failed to write qnav_hud_blk");
        return;
    }

    /* Wire qnav_ctrl->hud_addr so qnav_hook.S bumps game_frame_id and serves tex_req */
    if (!wr(ctrl_addr + offsetof(struct qnav_ctrl, hud_addr), &hud_addr, 8)) {
        L("hud: failed to set ctrl->hud_addr");
        return;
    }

    uint64_t pc = 0;
    static const char *const libs[] = { "libkernel.sprx", "libkernel_web.sprx", "libkernel_sys.sprx" };
    uint32_t lh = 0;
    for (int i = 0; i < 3 && !pc; i++) {
        if (!kx_dynlib_handle(g_pid, libs[i], &lh) && lh)
            pc = (uint64_t)kx_dynlib_dlsym(g_pid, lh, "pthread_create");
    }
    if (!pc) {
        L("hud: pthread_create not found in target process");
        return;
    }

    /* Allocate dynamic hub buffer on heap (keeps .bss tiny for elfldr). */
    if (!g_hub_px) {
        g_hub_px = (uint32_t *)calloc((size_t)QNAV_HUD_HUB_W * (size_t)QNAV_HUD_HUB_H, 4u);
        if (!g_hub_px) {
            L("hud: hub buffer alloc failed");
            return;
        }
    }

    const uint32_t tw[QNAV_HUD_TEX_COUNT] = { QNAV_HUD_WHEEL_W, QNAV_HUD_ATLAS_W, QNAV_HUD_HUB_W };
    const uint32_t th[QNAV_HUD_TEX_COUNT] = { QNAV_HUD_WHEEL_H, QNAV_HUD_ATLAS_H, QNAV_HUD_HUB_H };
    for (int i = 0; i < (int)QNAV_HUD_TEX_COUNT; i++) {
        if (hm->tex[i].tex_ui != 0 && hm->tex[i].px_mem != 0)
            continue; /* Reuse already-created GPU textures on retry (avoids 10 MiB VRAM leak) */
        uint32_t *init_px = NULL;
        if (i == 0 || i == 1) {
            init_px = (uint32_t *)calloc((size_t)tw[i] * (size_t)th[i], 4u);
            if (!init_px) {
                L("hud: tex %d staging buffer alloc failed", i);
                return;
            }
            if (i == 0)
                qnav_hud_draw_wheel_base(init_px, tw[i], th[i]);
            else
                qnav_hud_draw_atlas(init_px, tw[i], th[i]);
        } else if (i == 2 && g_hub_px) {
            /* Pre-render initial hub disc directly into CreateTexture staging buffer -> 0 ms first open! */
            struct qnav_hud_state init_st;
            memset(&init_st, 0, sizeof init_st);
            init_st.preset = cfg ? qnav_clamp_i32(cfg->default_tab, 0, QNAV_PRESET_COUNT - 1) : 0;
            init_st.auto_radius_m = cfg ? cfg->auto_nearby_radius_m : 300;
            if (cfg) {
                init_st.tier_counts[0] = cfg->tier_counts[0];
                init_st.tier_counts[1] = cfg->tier_counts[1];
                init_st.tier_counts[2] = cfg->tier_counts[2];
                init_st.show_prompts   = cfg->show_prompts;
            }
            qnav_hud_draw_hub(g_hub_px, tw[i], th[i], &init_st);
            init_px = g_hub_px;
        }
        uint32_t fmt = 0;
        int ok = hud_create_tex_slot(i, tw[i], th[i], tm, pc, init_px, &hm->tex[i], &fmt);
        if (init_px && init_px != g_hub_px) free(init_px);
        if (!ok) {
            if (fmt) hm->grc_fmt = fmt;
            L("hud: tex %d creation failed; falling back to toast", i);
            return;
        }
        hm->grc_fmt = fmt;
    }
    L("hud: static 1024x1024 textures uploaded natively via CreateTexture");

    /* Patch HAL::Flush call site 0x00913490 -> render cave (supports chaining behind existing call rel32) */
    unsigned char cur_call[5], new_call[5], chk_call[5];
    uint64_t cave_addr = QNAV_GAME_BASE + render_cave_rva;
    uint64_t cur_target = 0;
    if (rd(QNAV_FLUSH_CALL_ADDR, cur_call, 5) &&
        qnav_decode_call_rel32(cur_call, QNAV_FLUSH_CALL_ADDR, &cur_target) &&
        cur_target != cave_addr) {
        if (!qnav_encode_call_rel32(new_call, QNAV_FLUSH_CALL_ADDR, cave_addr) ||
            !wr_prot(QNAV_FLUSH_CALL_ADDR, new_call, 5) ||
            !rd(QNAV_FLUSH_CALL_ADDR, chk_call, 5) ||
            memcmp(new_call, chk_call, 5) != 0) {
            L("hud: failed to patch flush call @ 0x%llx", (unsigned long long)QNAV_FLUSH_CALL_ADDR);
            return;
        }
        L("hud: patched flush call 0x%llx -> 0x%llx (prev=0x%llx)",
          (unsigned long long)QNAV_FLUSH_CALL_ADDR, (unsigned long long)cave_addr,
          (unsigned long long)cur_target);
    }

    hm->tex_ok = 1;
    hm->render_hook_ok = 1;
    hm->ready = 1;

    uint32_t en = (cfg && cfg->hud_enabled) ? 1u : 0u;
    (void)wr(hud_addr + offsetof(struct qnav_hud_blk, ui_enabled), &en, 4);
    L("hud: 3-tex GPU radial wheel ready (ui_enabled=%u hal=0x%llx tm=0x%llx)",
      (unsigned)en, (unsigned long long)hal, (unsigned long long)tm);
}

static void hud_set_enabled(int en) {
    uint32_t v = en ? 1u : 0u;
    (void)wr(QNAV_GAME_BASE + own_hud_rva() + offsetof(struct qnav_hud_blk, ui_enabled), &v, 4);
}

static void hud_hide_now(struct qnav_hud_mgr *hm) {
    if (!hm || !hm->ready) return;
    hm->open_t = 0.0f;
    hm->open_vel = 0.0f;
    struct qnav_hud_quad zero_q[QNAV_HUD_QUAD_COUNT];
    memset(zero_q, 0, sizeof zero_q);
    (void)wr(QNAV_GAME_BASE + own_hud_rva() + offsetof(struct qnav_hud_blk, quads),
             zero_q, sizeof zero_q);
}

static void hud_on_tab_change(struct qnav_hud_mgr *hm, int new_preset, int immediate) {
    if (!hm) return;
    hm->target_angle = (float)new_preset;
    if (immediate) {
        hm->anim_angle = (float)new_preset;
        hm->angle_vel = 0.0f;
        hm->snap_pulse = 0.55f;
    } else {
        hm->snap_pulse = 1.0f;
    }
    hm->hub_dirty = 1;
}

static void hud_bump_pulse(struct qnav_hud_mgr *hm, float amt) {
    if (!hm) return;
    if (amt > hm->snap_pulse) hm->snap_pulse = amt;
}

static void hud_push_target(int want_open, int preset, int tier_idx, int edge_arrows,
                            int marker_cnt, const struct qnav_cfg *cfg,
                            const struct qnav_eval_ctx *ctx,
                            int tab_event, int tab_immediate,
                            float pulse_amt, int force_dirty) {
    pthread_mutex_lock(&g_hud_mx);
    g_hud_tgt.want_open      = want_open;
    g_hud_tgt.hud_enabled    = cfg ? cfg->hud_enabled : 1;
    g_hud_tgt.preset         = preset;
    g_hud_tgt.tier_idx       = tier_idx;
    g_hud_tgt.edge_arrows    = edge_arrows;
    g_hud_tgt.marker_cnt     = marker_cnt;
    g_hud_tgt.veh_is_ev      = ctx ? (int)ctx->veh_is_ev : 0;
    g_hud_tgt.dropoff_active = ctx ? (int)ctx->veh_dropoff_active : 0;
    if (cfg) {
        g_hud_tgt.ui_pos         = cfg->ui_pos;
        g_hud_tgt.auto_radius_m  = cfg->auto_nearby_radius_m;
        g_hud_tgt.tier_counts[0] = cfg->tier_counts[0];
        g_hud_tgt.tier_counts[1] = cfg->tier_counts[1];
        g_hud_tgt.tier_counts[2] = cfg->tier_counts[2];
        g_hud_tgt.show_prompts   = cfg->show_prompts;
    }
    if (tab_event) {
        g_hud_tgt.tab_seq++;
        g_hud_tgt.tab_immediate = tab_immediate;
    }
    if (pulse_amt > 0.0f) {
        g_hud_tgt.pulse_seq++;
        g_hud_tgt.pulse_amt = pulse_amt;
    }
    if (force_dirty)
        g_hud_tgt.dirty_seq++;
    pthread_mutex_unlock(&g_hud_mx);
}

static void *hud_anim_thread(void *arg) {
    struct qnav_hud_mgr *hm = (struct qnav_hud_mgr *)arg;
    uint32_t seen_tab = 0, seen_pulse = 0, seen_dirty = 0;
    struct qnav_hud_quad prev_quads[QNAV_HUD_QUAD_COUNT];
    int have_prev_quads = 0;

    for (;;) {
        struct qnav_hud_target tgt;
        pthread_mutex_lock(&g_hud_mx);
        tgt = g_hud_tgt;
        pthread_mutex_unlock(&g_hud_mx);
        if (tgt.stop) break;

        if (tgt.tab_seq != seen_tab) {
            seen_tab = tgt.tab_seq;
            hud_on_tab_change(hm, tgt.preset, tgt.tab_immediate);
        }
        if (tgt.pulse_seq != seen_pulse) {
            seen_pulse = tgt.pulse_seq;
            hud_bump_pulse(hm, tgt.pulse_amt);
        }
        if (tgt.dirty_seq != seen_dirty) {
            seen_dirty = tgt.dirty_seq;
            hm->hub_dirty = 1;
        }

        uint64_t t = now_ms();
        float dt = hm->last_tick_ms ? (float)(t - hm->last_tick_ms) * 0.001f : 0.008f;
        if (dt > 0.033f) dt = 0.033f;
        if (dt < 0.001f) dt = 0.001f;
        hm->last_tick_ms = t;

        int want_on = (tgt.want_open && tgt.hud_enabled);
        float target_open = want_on ? 1.0f : 0.0f;
        float prev_open_t = hm->open_t;

        /* Critically-damped spring for silky open/close pop (omega=24/28 rad/s) */
        hq_spring_step(&hm->open_t, &hm->open_vel, target_open, want_on ? 24.0f : 28.0f, dt);
        if (hm->open_t < 0.0f)  { hm->open_t = 0.0f; hm->open_vel = 0.0f; }
        if (hm->open_t > 1.05f) { hm->open_t = 1.05f; }
        if (fabsf(target_open - hm->open_t) < 0.002f && fabsf(hm->open_vel) < 0.01f) {
            hm->open_t = target_open;
            hm->open_vel = 0.0f;
        }

        /* Critically-damped spring for silkier shortest-path circular wheel spin (omega=18 rad/s) */
        float da = qnav_wrap_delta5(hm->anim_angle, hm->target_angle);
        float rot_pos = 0.0f;
        hq_spring_step(&rot_pos, &hm->angle_vel, da, 18.0f, dt);
        hm->anim_angle = qnav_wrap_pos5(hm->anim_angle + rot_pos);
        int rot_anim = 1;
        if (fabsf(qnav_wrap_delta5(hm->anim_angle, hm->target_angle)) < 0.002f && fabsf(hm->angle_vel) < 0.01f) {
            hm->anim_angle = hm->target_angle;
            hm->angle_vel = 0.0f;
            rot_anim = 0;
        }

        if (hm->snap_pulse > 0.001f) {
            hm->snap_pulse -= dt * 4.5f;
            if (hm->snap_pulse < 0.0f) hm->snap_pulse = 0.0f;
        } else {
            hm->snap_pulse = 0.0f;
        }

        if (tgt.preset != hm->last_preset || tgt.tier_idx != hm->last_tier ||
            tgt.edge_arrows != hm->last_edge || tgt.marker_cnt != hm->last_cnt ||
            tgt.veh_is_ev != hm->last_ev || tgt.dropoff_active != hm->last_drop) {
            hm->hub_dirty   = 1;
            hm->last_preset = tgt.preset;
            hm->last_tier   = tgt.tier_idx;
            hm->last_edge   = tgt.edge_arrows;
            hm->last_cnt    = tgt.marker_cnt;
            hm->last_ev     = tgt.veh_is_ev;
            hm->last_drop   = tgt.dropoff_active;
        }

        if (hm->open_t > 0.005f || prev_open_t > 0.005f) {
            /* PURE spring + 1,008-byte quad upload only when changed (0 steady-state traffic)! */
            struct qnav_hud_quad quads[QNAV_HUD_QUAD_COUNT];
            qnav_hud_layout_wheel(quads, hm->tex[0].tex_ui, hm->tex[1].tex_ui, hm->tex[2].tex_ui,
                                  hm->open_t, hm->anim_angle, hm->snap_pulse, tgt.preset, tgt.ui_pos);
            if (!have_prev_quads || memcmp(quads, prev_quads, sizeof quads) != 0) {
                (void)wr(QNAV_GAME_BASE + own_hud_rva() + offsetof(struct qnav_hud_blk, quads),
                         quads, sizeof quads);
                memcpy(prev_quads, quads, sizeof quads);
                have_prev_quads = 1;
            }
            if (hm->open_t <= 0.005f)
                have_prev_quads = 0;
        }

        int active = tgt.want_open || rot_anim || (hm->snap_pulse > 0.005f) ||
                     (hm->open_t > 0.005f && hm->open_t < 0.995f) ||
                     (fabsf(hm->open_vel) > 0.01f);
        usleep(active ? 8000 : 30000);
    }
    return NULL;
}

/* Separate background worker that rasterizes & uploads the 512x512 hub disc via safe
 * kx_proc_copyin(16KB chunks), coalescing rapid L2/R2/Cross taps so animation NEVER stalls! */
static void *hud_hub_thread(void *arg) {
    struct qnav_hud_mgr *hm = (struct qnav_hud_mgr *)arg;
    int last_preset = -1, last_tier = -1, last_edge = -1;
    int last_cnt = -1, last_ev = -1, last_drop = -1;
    uint32_t seen_dirty = 0;
    int logged_first = 0;

    for (;;) {
        struct qnav_hud_target tgt;
        pthread_mutex_lock(&g_hud_mx);
        tgt = g_hud_tgt;
        pthread_mutex_unlock(&g_hud_mx);
        if (tgt.stop) break;

        int changed = (tgt.preset != last_preset || tgt.tier_idx != last_tier ||
                       tgt.edge_arrows != last_edge || tgt.marker_cnt != last_cnt ||
                       tgt.veh_is_ev != last_ev || tgt.dropoff_active != last_drop ||
                       tgt.dirty_seq != seen_dirty);

        if (changed && tgt.want_open && hm->tex[2].px_mem && g_hub_px) {
            last_preset = tgt.preset;
            last_tier   = tgt.tier_idx;
            last_edge   = tgt.edge_arrows;
            last_cnt    = tgt.marker_cnt;
            last_ev     = tgt.veh_is_ev;
            last_drop   = tgt.dropoff_active;
            seen_dirty  = tgt.dirty_seq;

            struct qnav_hud_state st;
            st.preset         = tgt.preset;
            st.anim_angle     = (float)tgt.preset;
            st.tier_idx       = tgt.tier_idx;
            st.edge_arrows    = tgt.edge_arrows;
            st.marker_count   = tgt.marker_cnt;
            st.veh_is_ev      = tgt.veh_is_ev;
            st.auto_radius_m  = tgt.auto_radius_m;
            st.tier_counts[0] = tgt.tier_counts[0];
            st.tier_counts[1] = tgt.tier_counts[1];
            st.tier_counts[2] = tgt.tier_counts[2];
            st.show_prompts   = tgt.show_prompts;
            st.dropoff_active = tgt.dropoff_active;

            qnav_hud_draw_hub(g_hub_px, hm->tex[2].w, hm->tex[2].h, &st);
            int uok = wr_gpu(hm->tex[2].px_mem, g_hub_px,
                             (size_t)hm->tex[2].w * (size_t)hm->tex[2].h * 4u);
            if (!logged_first) {
                logged_first = 1;
                L("hud: first hub upload (preset=%d cnt=%d ok=%d)", tgt.preset, tgt.marker_cnt, uok);
            }
        }

        usleep(tgt.want_open ? 12000 : 40000);
    }
    return NULL;
}

static void hud_start_thread(struct qnav_hud_mgr *hm) {
    if (!hm || !hm->ready || g_hud_thread_running) return;
    pthread_mutex_lock(&g_hud_mx);
    memset(&g_hud_tgt, 0, sizeof g_hud_tgt);
    pthread_mutex_unlock(&g_hud_mx);
    if (pthread_create(&g_hud_tid, NULL, hud_anim_thread, hm) == 0 &&
        pthread_create(&g_hub_tid, NULL, hud_hub_thread, hm) == 0) {
        g_hud_thread_running = 1;
        L("hud: dedicated 125 Hz anim thread + async hub thread started");
    } else {
        pthread_mutex_lock(&g_hud_mx);
        g_hud_tgt.stop = 1;
        pthread_mutex_unlock(&g_hud_mx);
        L("hud: failed to start HUD threads");
    }
}

static void hud_stop_thread(void) {
    if (!g_hud_thread_running) return;
    pthread_mutex_lock(&g_hud_mx);
    g_hud_tgt.stop = 1;
    pthread_mutex_unlock(&g_hud_mx);
    pthread_join(g_hud_tid, NULL);
    pthread_join(g_hub_tid, NULL);
    g_hud_thread_running = 0;
    L("hud: HUD threads stopped");
}

static int install_hooks(void) {
    const uint64_t ctrl_addr = QNAV_GAME_BASE + own_ctrl_rva();
    const uint64_t pad_rva   = own_pad_rva();
    const uint64_t qn_rva    = own_qn_rva();
    const uint64_t got_addr  = QNAV_GAME_BASE + QNAV_PAD_GOT_RVA;
    const uint64_t call_addr = QNAV_FOREACH_CALL_ADDR;
    const unsigned char vanilla_call[5] = { 0xE8u, 0xEEu, 0xD4u, 0xF8u, 0xFFu };
    uint64_t chained_foreach = QNAV_ORIG_FOREACH_ADDR;

    struct qnav_ctrl ctrl;
    memset(&ctrl, 0, sizeof ctrl);
    (void)rd(ctrl_addr, &ctrl, sizeof ctrl);

    int have_existing = (ctrl.magic == QNAV_CTRL_MAGIC && ctrl.version >= 1u && ctrl.version <= QNAV_CTRL_ABI_VER);
    int same_abi = (have_existing && ctrl.version == QNAV_CTRL_ABI_VER);

    /* ---- 1) scePadReadState GOT hook ---- */
    uint64_t cur_got = 0;
    uint64_t got_wait_t0 = now_ms();
    for (;;) {
        if (!rd(got_addr, &cur_got, 8) || !is_pad_got_resolved(cur_got)) {
            L("hook: scePadReadState GOT not resolved yet (cur=0x%llx); retrying",
              (unsigned long long)cur_got);
            return 0;
        }
        if (!is_tmp_pad_cave(cur_got) || (now_ms() - got_wait_t0 >= 5000ULL))
            break;
        usleep(50000);
    }
    if (is_tmp_pad_cave(cur_got)) {
        L("hook: GOT still in temporary .text cave 0x%llx; retrying cleanly",
          (unsigned long long)cur_got);
        return 0;
    }

    int pad_reattached = 0;
    int need_pad_got_write = 1;
    uint64_t pad_cave_rva = 0;
    if (have_existing && ctrl.pad_cave_rva == pad_rva) {
        unsigned char existing[512];
        int got_points_to_cave = (cur_got == QNAV_GAME_BASE + pad_rva);
        int chained_behind_sibling = (!got_points_to_cave && cur_got < 0x800000000ULL &&
                                      is_pad_got_resolved(ctrl.orig_pad));
        if (same_abi && PAD_HOOK_LEN <= sizeof existing &&
            rd(QNAV_GAME_BASE + pad_rva, existing, PAD_HOOK_LEN) &&
            qnav_cave_matches_multi(existing, PAD_HOOK_CAVE, PAD_HOOK_LEN,
                                    PAD_HOOK_REL_COUNT, PAD_HOOK_REL_OFFS, PAD_HOOK_REL_ADDENDS,
                                    QNAV_GAME_BASE + pad_rva, ctrl_addr)) {
            pad_cave_rva = pad_rva;
            pad_reattached = 1;
            if (got_points_to_cave) {
                need_pad_got_write = 0;
                L("hook: reattached own-block pad cave @ 0x%llx (orig_pad=0x%llx)",
                  (unsigned long long)(QNAV_GAME_BASE + pad_cave_rva),
                  (unsigned long long)ctrl.orig_pad);
            } else if (chained_behind_sibling) {
                /* Another mod (e.g. Cash Control / fgng) is already chained ahead of us;
                 * never overwrite orig_pad or GOT (prevents mutual-recursion stack overflow). */
                need_pad_got_write = 0;
                L("hook: reattached own-block pad cave @ 0x%llx (chained behind 0x%llx, orig_pad=0x%llx)",
                  (unsigned long long)(QNAV_GAME_BASE + pad_cave_rva),
                  (unsigned long long)cur_got,
                  (unsigned long long)ctrl.orig_pad);
            } else {
                need_pad_got_write = 1;
                L("hook: reusing own-block pad cave @ 0x%llx and re-chaining raw .sprx GOT (orig=0x%llx)",
                  (unsigned long long)(QNAV_GAME_BASE + pad_cave_rva),
                  (unsigned long long)cur_got);
            }
        } else if (got_points_to_cave && ctrl.orig_pad != 0) {
            L("hook: restoring old pad GOT (v%u -> v%u) -> 0x%llx",
              (unsigned)ctrl.version, (unsigned)QNAV_CTRL_ABI_VER, (unsigned long long)ctrl.orig_pad);
            if (!wr_prot(got_addr, &ctrl.orig_pad, 8)) return 0;
            cur_got = ctrl.orig_pad;
            usleep(50000);
        } else if (chained_behind_sibling) {
            /* Upgrading stale cave while another mod sits ahead in the chain: preserve orig_pad & GOT. */
            need_pad_got_write = 0;
            L("hook: upgrading own-block pad cave @ 0x%llx in-place (chained behind 0x%llx, orig_pad=0x%llx)",
              (unsigned long long)(QNAV_GAME_BASE + pad_rva),
              (unsigned long long)cur_got,
              (unsigned long long)ctrl.orig_pad);
        }
    }

    /* ---- 2) 0x090DB83D ForEachBlip call hook ---- */
    unsigned char cur_call[5];
    if (!rd(call_addr, cur_call, 5)) {
        L("hook: call site 0x%llx unreadable", (unsigned long long)call_addr);
        return 0;
    }

    int qn_reattached = 0;
    uint64_t qn_cave_rva = 0;
    uint64_t cur_target = 0;
    int is_vanilla_call = (memcmp(cur_call, vanilla_call, 5) == 0);
    if (!is_vanilla_call) {
        if (!qnav_decode_call_rel32(cur_call, call_addr, &cur_target)) {
            L("hook: call site 0x%llx has unexpected bytes %02x %02x %02x %02x %02x",
              (unsigned long long)call_addr,
              cur_call[0], cur_call[1], cur_call[2], cur_call[3], cur_call[4]);
            return 0;
        }
        if (have_existing && ctrl.qn_cave_rva == qn_rva &&
            cur_target == QNAV_GAME_BASE + qn_rva) {
            uint64_t prev_fn = ctrl.orig_foreach ? ctrl.orig_foreach : QNAV_ORIG_FOREACH_ADDR;
            unsigned char existing[1024];
            if (same_abi && QNAV_HOOK_LEN <= sizeof existing &&
                rd(QNAV_GAME_BASE + qn_rva, existing, QNAV_HOOK_LEN) &&
                qnav_cave_matches_multi(existing, QNAV_HOOK_CAVE, QNAV_HOOK_LEN,
                                        QNAV_HOOK_REL_COUNT, QNAV_HOOK_REL_OFFS, QNAV_HOOK_REL_ADDENDS,
                                        QNAV_GAME_BASE + qn_rva, ctrl_addr)) {
                qn_cave_rva = qn_rva;
                qn_reattached = 1;
                chained_foreach = prev_fn;
                L("hook: reattached own-block qnav cave @ 0x%llx",
                  (unsigned long long)(QNAV_GAME_BASE + qn_cave_rva));
            } else {
                unsigned char restore_call[5];
                if (!qnav_encode_call_rel32(restore_call, call_addr, prev_fn))
                    memcpy(restore_call, vanilla_call, 5);
                L("hook: restoring old qnav call (v%u -> v%u) -> 0x%llx",
                  (unsigned)ctrl.version, (unsigned)QNAV_CTRL_ABI_VER, (unsigned long long)prev_fn);
                if (!wr_prot(call_addr, restore_call, 5)) return 0;
                chained_foreach = prev_fn;
                usleep(50000);
            }
        } else {
            /* Chain cleanly behind another mod's ForEachBlip call rel32 hook. */
            chained_foreach = cur_target;
            L("hook: chaining ForEachBlip behind existing hook @ 0x%llx",
              (unsigned long long)cur_target);
        }
    }

    /* Write any missing caves directly into dedicated own block (0 bytes in .text!). */
    if (!pad_reattached) {
        if (PAD_HOOK_LEN > 0x200u) {
            L("hook: pad_hook too large for own slot (%u > 512)", (unsigned)PAD_HOOK_LEN);
            return 0;
        }
        pad_cave_rva = pad_rva;
        unsigned char patched[512], verify[512];
        uint64_t cave_addr = QNAV_GAME_BASE + pad_cave_rva;
        if (!qnav_patch_cave_multi(patched, PAD_HOOK_CAVE, PAD_HOOK_LEN,
                                   PAD_HOOK_REL_COUNT, PAD_HOOK_REL_OFFS, PAD_HOOK_REL_ADDENDS,
                                   cave_addr, ctrl_addr) ||
            !wr(cave_addr, patched, PAD_HOOK_LEN) ||
            !rd(cave_addr, verify, PAD_HOOK_LEN) ||
            memcmp(patched, verify, PAD_HOOK_LEN) != 0) {
            L("hook: pad cave write/verify failed @ 0x%llx", (unsigned long long)cave_addr);
            return 0;
        }
        L("hook: installed own-block pad cave @ 0x%llx (%u bytes)", (unsigned long long)cave_addr, (unsigned)PAD_HOOK_LEN);
    }

    if (!qn_reattached) {
        if (QNAV_HOOK_LEN > 0x600u) {
            L("hook: qnav_hook too large for own slot (%u > 1536)", (unsigned)QNAV_HOOK_LEN);
            return 0;
        }
        qn_cave_rva = qn_rva;
        unsigned char patched[2048], verify[2048];
        uint64_t cave_addr = QNAV_GAME_BASE + qn_cave_rva;
        if (!qnav_patch_cave_multi(patched, QNAV_HOOK_CAVE, QNAV_HOOK_LEN,
                                   QNAV_HOOK_REL_COUNT, QNAV_HOOK_REL_OFFS, QNAV_HOOK_REL_ADDENDS,
                                   cave_addr, ctrl_addr) ||
            !wr(cave_addr, patched, QNAV_HOOK_LEN) ||
            !rd(cave_addr, verify, QNAV_HOOK_LEN) ||
            memcmp(patched, verify, QNAV_HOOK_LEN) != 0) {
            L("hook: qnav cave write/verify failed @ 0x%llx", (unsigned long long)cave_addr);
            return 0;
        }
        L("hook: installed own-block qnav cave @ 0x%llx (%u bytes)", (unsigned long long)cave_addr, (unsigned)QNAV_HOOK_LEN);
    }

    uint64_t qn_obj = 0, qn_state_addr = 0;
    if (rd(QNAV_GLOBAL_QN_CTRL, &qn_obj, 8) && qn_obj > 0x100000ULL)
        qn_state_addr = qn_obj + 0x10ULL;

    struct qnav_ctrl fresh;
    memset(&fresh, 0, sizeof fresh);
    fresh.magic                         = QNAV_CTRL_MAGIC;
    fresh.version                       = QNAV_CTRL_ABI_VER;
    fresh.filter_active                 = 0u;
    fresh.edge_arrows                   = 0u;
    fresh.orig_foreach                  = chained_foreach;
    fresh.orig_cb                       = QNAV_ORIG_CB_ADDR;
    fresh.orig_pad                      = (!need_pad_got_write) ? ctrl.orig_pad : cur_got;
    fresh.pad_cave_rva                  = pad_cave_rva;
    fresh.qn_cave_rva                   = qn_cave_rva;
    fresh.pad_active                    = 1u;
    fresh.mask_buttons                  = 0u;
    fresh.primary_handle                = -1;
    fresh.qn_state_addr                 = qn_state_addr;
    fresh.overlay_vanilla               = 0u;
    fresh.saved_filter_ptr              = 0ULL;
    fresh.allow_all_filter.cap          = 0u;
    fresh.allow_all_filter.cnt          = 0u;
    fresh.allow_all_filter.ptr          = 0ULL;
    fresh.allow_all_filter.is_blacklist = 1u;
    if (!wr(ctrl_addr, &fresh, sizeof fresh)) {
        L("hook: failed to write qnav_ctrl @ 0x%llx", (unsigned long long)ctrl_addr);
        return 0;
    }

    if (need_pad_got_write) {
        uint64_t new_got = QNAV_GAME_BASE + pad_cave_rva;
        if (!wr_prot(got_addr, &new_got, 8)) {
            L("hook: failed to update scePadReadState GOT");
            return 0;
        }
        L("hook: chained scePadReadState GOT -> 0x%llx (orig=0x%llx)",
          (unsigned long long)new_got, (unsigned long long)cur_got);
    }
    g_active_pad_cave_rva = pad_cave_rva;

    if (!qn_reattached) {
        unsigned char new_call[5], check[5];
        uint64_t qn_addr = QNAV_GAME_BASE + qn_cave_rva;
        if (!qnav_encode_call_rel32(new_call, call_addr, qn_addr) ||
            !wr_prot(call_addr, new_call, 5) ||
            !rd(call_addr, check, 5) ||
            memcmp(new_call, check, 5) != 0) {
            L("hook: failed to patch 0x%llx -> 0x%llx",
              (unsigned long long)call_addr, (unsigned long long)qn_addr);
            return 0;
        }
        L("hook: patched call 0x%llx -> 0x%llx",
          (unsigned long long)call_addr, (unsigned long long)qn_addr);
    }
    return 1;
}

static void set_ctrl_u32(size_t off, uint32_t val) {
    (void)wr(QNAV_GAME_BASE + own_ctrl_rva() + off, &val, 4);
}

static void poll_player_vehicle(const struct qnav_cfg *cfg, struct qnav_eval_ctx *ctx) {
    uint64_t radio_obj = 0;
    if (rd(QNAV_GAME_BASE + QNAV_RADIO_OBJ_RVA, &radio_obj, 8) && radio_obj > 0x100000ULL) {
        uint64_t cur_veh = 0, last_veh = 0;
        (void)rd(radio_obj + QNAV_RADIO_CUR_VEH_OFF, &cur_veh, 8);
        (void)rd(radio_obj + QNAV_RADIO_LAST_VEH_OFF, &last_veh, 8);
        uint64_t veh = cur_veh ? cur_veh : last_veh;
        if (veh > 0x100000ULL) {
            uint64_t pos_ptr = 0;
            float vp[3];
            if (rd(veh + QNAV_VEH_POS_PTR_OFF, &pos_ptr, 8) && pos_ptr > 0x100000ULL &&
                rd(pos_ptr, vp, sizeof vp) &&
                isfinite(vp[0]) && isfinite(vp[1]) && isfinite(vp[2])) {
                g_last_veh_pos[0] = vp[0];
                g_last_veh_pos[1] = vp[1];
                g_last_veh_pos[2] = vp[2];
                g_have_veh_pos = 1;
            }
            uint32_t handle = 0;
            if (rd(veh + 0x9CULL, &handle, 4) &&
                (handle & QNAV_VEH_TYPE_MASK) == QNAV_VEH_TYPE_VAL) {
                uint32_t ncomp = 0;
                uint64_t comp_map = 0, pool_mgr = 0;
                if (rd(QNAV_VEH_ECS_NCOMP_ADDR, &ncomp, 4) &&
                    ncomp > QNAV_VEH_COMP_MODEL && ncomp < 256u &&
                    rd(QNAV_VEH_ECS_MAP_ADDR, &comp_map, 8) && comp_map > 0x100000ULL &&
                    rd(QNAV_VEH_ECS_POOL_ADDR, &pool_mgr, 8) && pool_mgr > 0x100000ULL) {
                    uint32_t eidx = handle & 0x1FFFFu;
                    uint16_t slot17 = 0xFFFFu;
                    uint64_t map_addr = comp_map + ((uint64_t)eidx * ncomp + QNAV_VEH_COMP_MODEL) * 2ULL;
                    if (rd(map_addr, &slot17, 2) && slot17 != 0xFFFFu) {
                        struct { uint64_t base; uint64_t stride; } comp;
                        if (rd(pool_mgr + (uint64_t)QNAV_VEH_COMP_MODEL * 16ULL, &comp, sizeof comp) &&
                            comp.base > 0x100000ULL && comp.stride >= 0x20ULL && comp.stride < 0x100000ULL) {
                            uint32_t mh = 0;
                            if (rd(comp.base + (uint64_t)slot17 * comp.stride + QNAV_VEH_MODEL_HASH_OFF, &mh, 4) &&
                                mh != 0) {
                                g_last_model_hash = mh;
                            }
                        }
                    }
                }
            }
        }
    }

    uint8_t cls = QNAV_VCLS_UNKNOWN;
    uint8_t is_ev = 0;
    if (g_last_model_hash != 0) {
        const struct qnav_veh_entry *e = qnav_veh_lookup(g_last_model_hash);
        if (e) {
            cls   = e->veh_class;
            is_ev = e->is_ev;
        }
        if (cfg) {
            for (int i = 0; i < cfg->ev_model_cnt; i++) {
                if (cfg->ev_models[i] == g_last_model_hash) { is_ev = 1; break; }
            }
            for (int i = 0; i < cfg->gas_model_cnt; i++) {
                if (cfg->gas_models[i] == g_last_model_hash) { is_ev = 0; break; }
            }
        }
    }
    ctx->veh_class = cls;
    ctx->veh_is_ev = is_ev;
}

static void update_dropoff_active(const struct qnav_cfg *cfg, struct qnav_eval_ctx *ctx) {
    uint64_t win_ms = (uint64_t)(cfg ? cfg->veh_dropoff_window_min : 40) * 60000ULL;
    uint64_t t = now_ms();
    ctx->veh_dropoff_active = (g_last_purple_veh_mark_ms != 0 && (t - g_last_purple_veh_mark_ms) < win_ms) ? 1u : 0u;
}

static int scan_blips_and_build(int preset, int tier_idx, const struct qnav_cfg *cfg,
                                struct qnav_eval_ctx *ctx, int read_tags,
                                uint8_t out_bitset[QNAV_BITSET_BYTES]) {
    if (out_bitset) memset(out_bitset, 0, QNAV_BITSET_BYTES);

    uint64_t pool_hdr_ptr = 0, bm_ptr = 0;
    if (!rd(QNAV_BLIP_POOL_PTR, &pool_hdr_ptr, 8) || !pool_hdr_ptr) return 0;
    if (!rd(QNAV_BLIP_MGR_PTR, &bm_ptr, 8) || !bm_ptr) return 0;

    struct { uint64_t base; uint32_t stride; uint32_t cap; } hdr;
    if (!rd(pool_hdr_ptr, &hdr, sizeof hdr) || !hdr.base || hdr.stride != QNAV_BLIP_STRIDE) return 0;
    uint32_t cap = hdr.cap;
    if (cap > QNAV_MAX_BLIPS) cap = QNAV_MAX_BLIPS;

    uint8_t layer_bits[0x1A0];
    if (!rd(bm_ptr + 0xA98ULL, layer_bits, sizeof layer_bits)) return 0;

    float px = 0.0f, py = 0.0f, pz = 0.0f;
    float ppos[3];
    int have_ppos = read_tags && rd(QNAV_POI_MGR_ADDR + 0xB0ULL, ppos, sizeof ppos);
    if (have_ppos) { px = ppos[0]; py = ppos[1]; pz = ppos[2]; }

    static struct qnav_blip_info items[QNAV_MAX_BLIPS];
    static float item_pos[QNAV_MAX_BLIPS][3];
    static uint8_t item_have_pos[QNAV_MAX_BLIPS];
    static uint8_t chunk[0x10000];
    size_t n_items = 0;
    const uint32_t per_chunk = (uint32_t)(sizeof chunk / QNAV_BLIP_STRIDE);

    uint64_t t_now = now_ms();
    int pure_van = qnav_is_pure_vanilla(preset, tier_idx);
    int need_build = (read_tags && out_bitset && !pure_van && preset >= 0 && preset < QNAV_PRESET_COUNT);

    for (uint32_t start = 0; start < cap; start += per_chunk) {
        uint32_t batch = (cap - start < per_chunk) ? (cap - start) : per_chunk;
        if (!rd(hdr.base + (uint64_t)start * QNAV_BLIP_STRIDE, chunk, (size_t)batch * QNAV_BLIP_STRIDE))
            continue;
        for (uint32_t j = 0; j < batch; j++) {
            uint32_t idx = start + j;
            if (!((layer_bits[idx >> 3] >> (idx & 7u)) & 1u)) continue;
            const uint8_t *b = chunk + (size_t)j * QNAV_BLIP_STRIDE;
            if (b[0x14A] != 0) continue; /* deleted */

            uint32_t cat = 0, style = 0;
            memcpy(&cat, b + 0x110, 4);
            memcpy(&style, b + 0x100, 4);

            /* Detect a purple vehicle robbery mission becoming marked (0xE2C1401B). */
            if (cat == QNAV_CAT_MARKED_DEST) {
                if (qnav_is_purple_veh_robbery_style(style) ||
                    qnav_is_purple_veh_robbery_style(g_prev_style[idx])) {
                    if (g_prev_cat[idx] != QNAV_CAT_MARKED_DEST || g_last_purple_veh_mark_ms == 0) {
                        L("timer: purple vehicle robbery marked (blip=%u style=0x%x)", (unsigned)idx, (unsigned)style);
                    }
                    g_last_purple_veh_mark_ms = t_now;
                }
            }
            g_prev_cat[idx] = cat;
            if (cat != QNAV_CAT_MARKED_DEST)
                g_prev_style[idx] = style;

            if (!need_build) continue;

            uint64_t p68 = 0;
            memcpy(&p68, b + 0x68, 8);
            if (!p68) continue;

            float bx = 0.0f, by = 0.0f, bz = 0.0f;
            memcpy(&bx, b + 0xD0, 4);
            memcpy(&by, b + 0xD4, 4);
            memcpy(&bz, b + 0xD8, 4);
            int valid_bpos = isfinite(bx) && isfinite(by) && isfinite(bz);

            float d2 = 0.0f;
            if (have_ppos && valid_bpos) {
                float dx = bx - px, dy = by - py, dz = bz - pz;
                d2 = dx * dx + dy * dy + dz * dz;
            } else {
                memcpy(&d2, b + 0x104, 4);
            }

            uint32_t col = 0;
            memcpy(&col, b + 0xF0, 4);

            item_pos[n_items][0] = bx;
            item_pos[n_items][1] = by;
            item_pos[n_items][2] = bz;
            item_have_pos[n_items] = (uint8_t)valid_bpos;

            struct qnav_blip_info *it = &items[n_items++];
            it->idx     = idx;
            it->cat     = cat;
            it->style   = style;
            it->color   = col;
            it->dist_sq = d2;
            it->tag_cnt = 0;
            it->valid   = 1u;
            it->pad     = 0u;

            uint32_t tcnt = 0;
            uint64_t tptr = 0;
            memcpy(&tcnt, b + 0x44, 4);
            memcpy(&tptr, b + 0x48, 8);
            if (tcnt > 0 && tcnt <= 32u && tptr > 0x100000ULL) {
                if (tcnt > QNAV_MAX_BLIP_TAGS) tcnt = QNAV_MAX_BLIP_TAGS;
                if (rd(tptr, it->tags, (size_t)tcnt * 4u))
                    it->tag_cnt = (uint8_t)tcnt;
            }
        }
    }

    if (!need_build) return 0;

    /* Resolve latest driven vehicle blip (green personal car/plane OR grey NPC car). */
    struct qnav_eval_ctx lctx = ctx ? *ctx : (struct qnav_eval_ctx){ 0, 0, 0, 0, QNAV_NO_BLIP_IDX };
    lctx.last_veh_blip_idx = QNAV_NO_BLIP_IDX;

    if (g_have_veh_pos) {
        /* Priority 1: closest known vehicle blip within 25 m of live cur_veh/last_veh pos. */
        float best_d2 = 625.0f;
        for (size_t i = 0; i < n_items; i++) {
            if (!item_have_pos[i] || !qnav_is_any_veh_blip(&items[i])) continue;
            float dx = item_pos[i][0] - g_last_veh_pos[0];
            float dy = item_pos[i][1] - g_last_veh_pos[1];
            float dz = item_pos[i][2] - g_last_veh_pos[2];
            float vd2 = dx * dx + dy * dy + dz * dz;
            if (vd2 <= best_d2) {
                best_d2 = vd2;
                lctx.last_veh_blip_idx = items[i].idx;
            }
        }
        /* Priority 1b: fallback for green plane/boat/other vehicle blip within 5 m. */
        if (lctx.last_veh_blip_idx == QNAV_NO_BLIP_IDX) {
            best_d2 = 25.0f;
            for (size_t i = 0; i < n_items; i++) {
                if (!item_have_pos[i]) continue;
                uint32_t c = items[i].color;
                if (c != QNAV_COL_VEH_GREEN && c != QNAV_COL_VEH_GREY) continue;
                float dx = item_pos[i][0] - g_last_veh_pos[0];
                float dy = item_pos[i][1] - g_last_veh_pos[1];
                float dz = item_pos[i][2] - g_last_veh_pos[2];
                float vd2 = dx * dx + dy * dy + dz * dz;
                if (vd2 <= best_d2) {
                    best_d2 = vd2;
                    lctx.last_veh_blip_idx = items[i].idx;
                }
            }
        }
    }
    /* Priority 2: fresh-load fallback (before player drives a car this session). */
    if (lctx.last_veh_blip_idx == QNAV_NO_BLIP_IDX) {
        int have_temp = 0;
        float best_d2 = 0.0f;
        for (size_t i = 0; i < n_items; i++) {
            const struct qnav_blip_info *it = &items[i];
            if (!qnav_is_any_veh_blip(it)) continue;
            int is_temp = qnav_blip_has_tag(it, QNAV_TAG_TEMP_VEH);
            if (is_temp && (!have_temp || it->dist_sq < best_d2)) {
                have_temp = 1;
                best_d2 = it->dist_sq;
                lctx.last_veh_blip_idx = it->idx;
            } else if (!have_temp && (lctx.last_veh_blip_idx == QNAV_NO_BLIP_IDX || it->dist_sq < best_d2)) {
                best_d2 = it->dist_sq;
                lctx.last_veh_blip_idx = it->idx;
            }
        }
    }
    if (ctx) ctx->last_veh_blip_idx = lctx.last_veh_blip_idx;
    return qnav_build_bitset(items, n_items, preset, tier_idx, cfg, &lctx, out_bitset);
}

static void apply_filter_to_game(int preset, int tier_idx, int edge_arrows,
                                 const struct qnav_cfg *cfg, struct qnav_eval_ctx *ctx,
                                 const struct qnav_hud_mgr *hm, int qn_open,
                                 int *selected_out, int send_toast) {
    poll_player_vehicle(cfg, ctx);
    int pure_van = qnav_is_pure_vanilla(preset, tier_idx);
    uint8_t bs[QNAV_BITSET_BYTES];
    memset(bs, 0, sizeof bs);
    int sel = 0;
    if (!pure_van) {
        sel = scan_blips_and_build(preset, tier_idx, cfg, ctx, 1, bs);
        update_dropoff_active(cfg, ctx);
        if (preset == QNAV_PRESET_ROBBERIES && ctx->veh_dropoff_active)
            sel = scan_blips_and_build(preset, tier_idx, cfg, ctx, 1, bs);
    } else {
        update_dropoff_active(cfg, ctx);
    }
    if (selected_out) *selected_out = sel;

    /* Always write bitset + overlay + edge_arrows BEFORE flipping filter_active. */
    (void)wr(QNAV_GAME_BASE + own_bitset_rva(), bs, sizeof bs);
    set_ctrl_u32(offsetof(struct qnav_ctrl, overlay_vanilla), 0u);
    set_ctrl_u32(offsetof(struct qnav_ctrl, edge_arrows), edge_arrows ? 1u : 0u);
    set_ctrl_u32(offsetof(struct qnav_ctrl, filter_active), (qn_open && !pure_van) ? 1u : 0u);

    /* Only send PS5 system toast if explicitly enabled OR native HUD failed to initialize. */
    int want_toast = send_toast && (cfg->toast || !(hm && hm->ready && cfg->hud_enabled));
    if (want_toast) {
        char line[128];
        if (pure_van) {
            snprintf(line, sizeof line, "Quick | Game Default");
        } else if (preset == QNAV_PRESET_QUICK_VANILLA) {
            const char *ev_tag = ctx->veh_is_ev ? " [EV]" : "";
            snprintf(line, sizeof line, "Quick%s (%d) | Enhanced | 360: %s",
                     ev_tag, sel, edge_arrows ? "ON" : "OFF");
        } else if (preset == QNAV_PRESET_AUTO_TRANSIT) {
            snprintf(line, sizeof line, "%s (%d) | Cars: %s | 360: %s",
                     QNAV_PRESETS[preset].name, sel, (tier_idx == QNAV_AT_CARS_ON) ? "ON" : "OFF",
                     edge_arrows ? "ON" : "OFF");
        } else if (QNAV_PRESETS[preset].tier_count == 0) {
            snprintf(line, sizeof line, "%s (%d) | 360: %s",
                     QNAV_PRESETS[preset].name, sel, edge_arrows ? "ON" : "OFF");
        } else {
            snprintf(line, sizeof line, "%s (%d) | Top %d | 360: %s",
                     QNAV_PRESETS[preset].name, sel, qnav_tier_count(cfg, tier_idx), edge_arrows ? "ON" : "OFF");
        }
        ps5_notice("HQ Quick Nav", line);
    }
}

int main(void) {
    if (!acquire_single_instance())
        return 0;

    log_rotate_open();
    L("HQ Quick Nav v%s starting (lock=%d http=%d)", QNAV_VERSION, QNAV_LOCK_PORT, QNAV_HTTP_PORT);
    update_status(-1, 0, 0, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 0, NULL, 0, "starting");

    pthread_t ht;
    pthread_create(&ht, NULL, http_thread, NULL);
    pthread_detach(ht);

    struct qnav_cfg cfg;
    time_t cfg_mtime = 0;
    load_or_create_cfg(&cfg, &cfg_mtime, 1);

    struct qnav_persisted_state ps;
    load_state(&ps);

    int preset = qnav_clamp_i32(cfg.default_tab, 0, QNAV_PRESET_COUNT - 1);
    int tier_idx = ps.tier[preset];
    int edge_arrows = ps.edge[preset];
    int selected_cnt = 0;
    struct qnav_eval_ctx ectx = { 0, 0, 0, 0, QNAV_NO_BLIP_IDX };
    struct qnav_hud_mgr hm;
    memset(&hm, 0, sizeof hm);
    struct qnav_gxt_mgr gm;
    memset(&gm, 0, sizeof gm);

    /* Stage 1 notification: immediate confirmation that the payload was loaded cleanly. */
    {
        int ml = 0, ma = 0, fg = 0;
        pid_t early_pid = find_game_pid(&ml, &ma, &fg);
        ps5_notice("HQ Quick Nav v" QNAV_VERSION,
                   (early_pid > 0) ? "Loaded — Attaching to GTA VI..."
                                   : "Loaded — Waiting for GTA VI...");
    }

    for (;;) {
        if (poll_stop_request()) goto exit_clean;

        g_pid = find_game_pid(&g_mvfg_loader, &g_mvfg_auto, &g_fgng);
        if (g_pid <= 0) {
            update_status(-1, 0, preset, tier_idx, edge_arrows, 0, g_last_model_hash, &ectx, 0, 0, 0, 0, 0, NULL, 0, "waiting_game");
            usleep(500000);
            continue;
        }

        time_t attach_sec = time(NULL);
        L("game: found eboot.bin pid=%d (mvfg_ldr=%d mvfg_auto=%d fgng=%d)",
          (int)g_pid, g_mvfg_loader, g_mvfg_auto, g_fgng);
        if (!wait_for_game_and_mvfg(attach_sec)) {
            if (poll_stop_request()) goto exit_clean;
            g_pid = -1;
            usleep(300000);
            continue;
        }

        cleanup_legacy_v010();

        if (!own_ensure()) {
            update_status((int)g_pid, 0, preset, tier_idx, edge_arrows, 0, g_last_model_hash, &ectx, 0, 0, 0, 0, 0, NULL, 0, "own_block_failed");
            usleep(2000000);
            continue;
        }

        if (!install_hooks()) {
            update_status((int)g_pid, 0, preset, tier_idx, edge_arrows, 0, g_last_model_hash, &ectx, 0, 0, 0, 0, 0, NULL, 0, "hook_failed");
            usleep(2000000);
            continue;
        }

        /* Cold-boot safe: only run hud_init immediately when GTA VI gameplay loop is already ticking;
         * otherwise wait quietly and auto-initialize as soon as foreach_calls >= 5. */
        memset(&hm, 0, sizeof hm);
        memset(&gm, 0, sizeof gm);
        struct qnav_ctrl init_ctrl;
        memset(&init_ctrl, 0, sizeof init_ctrl);
        (void)rd(QNAV_GAME_BASE + own_ctrl_rva(), &init_ctrl, 0x80);
        if (cfg.hud_enabled && init_ctrl.foreach_calls >= 5u) {
            hud_init(&hm, &cfg, 0);
        } else if (cfg.hud_enabled) {
            L("hud: waiting for GTA VI gameplay loop before initializing wheel HUD...");
        }
        gxt_init(&gm, 1);
        if (hm.ready) hud_start_thread(&hm);
        poll_player_vehicle(&cfg, &ectx);
        update_dropoff_active(&cfg, &ectx);
        L("veh: init hash=0x%x class=%s ev=%d", (unsigned)g_last_model_hash, qnav_veh_class_name(ectx.veh_class), (int)ectx.veh_is_ev);
        if (hm.ready) {
            ps5_notice("HQ Quick Nav v" QNAV_VERSION,
                       "Active — Hold D-Pad Down (L2/R2 Filter • X Mode • Touchpad 360°)");
        }

        int prev_open = 0;
        int prev_l2 = 0, prev_r2 = 0, prev_cross = 0, prev_tp = 0;
        uint64_t last_refresh_ms = 0;
        uint64_t last_hud_retry_ms = 0;
        uint64_t last_gxt_retry_ms = 0;
        int hud_attempts = (cfg.hud_enabled && init_ctrl.foreach_calls >= 5u) ? 1 : 0;
        int announced_hud = hm.ready ? 1 : 0;
        int health_ticks = 0;
        int bg_scan_ticks = 0;

        for (;;) {
            if (poll_stop_request()) {
                hud_stop_thread();
                set_ctrl_u32(offsetof(struct qnav_ctrl, filter_active), 0u);
                set_ctrl_u32(offsetof(struct qnav_ctrl, overlay_vanilla), 0u);
                set_ctrl_u32(offsetof(struct qnav_ctrl, mask_buttons), 0u);
                set_ctrl_u32(offsetof(struct qnav_ctrl, pad_active), 0u);
                hud_hide_now(&hm);
                hud_set_enabled(0);
                gxt_restore(&gm);
                goto exit_clean;
            }

            if (++health_ticks >= 25) {
                health_ticks = 0;
                int mv_l = 0, mv_a = 0, fg = 0;
                if (find_game_pid(&mv_l, &mv_a, &fg) != g_pid) {
                    L("game: process ended");
                    hud_stop_thread();
                    g_active_pad_cave_rva = 0;
                    g_own_ready = 0;
                    g_have_veh_pos = 0;
                    memset(&hm, 0, sizeof hm);
                    memset(&gm, 0, sizeof gm);
                    g_pid = -1;
                    break;
                }
                /* Live self-healing watchdog: ONLY re-chain if rtld reset GOT to a real .sprx address
                 * (>= 0x800000000) — never re-chain over another mod's hook (prevents recursion!). */
                if (g_active_pad_cave_rva != 0) {
                    uint64_t cur_got = 0;
                    uint64_t expected_got = QNAV_GAME_BASE + g_active_pad_cave_rva;
                    if (rd(QNAV_GAME_BASE + QNAV_PAD_GOT_RVA, &cur_got, 8) &&
                        cur_got != expected_got && cur_got >= 0x800000000ULL) {
                        (void)wr(QNAV_GAME_BASE + own_ctrl_rva() + offsetof(struct qnav_ctrl, orig_pad),
                                 &cur_got, 8);
                        if (wr_prot(QNAV_GAME_BASE + QNAV_PAD_GOT_RVA, &expected_got, 8)) {
                            L("hook: re-chained scePadReadState GOT (orig=0x%llx)",
                              (unsigned long long)cur_got);
                        }
                    }
                }
                if (load_or_create_cfg(&cfg, &cfg_mtime, 0)) {
                    if (hm.ready) hud_set_enabled(cfg.hud_enabled);
                    hud_push_target(prev_open, preset, tier_idx, edge_arrows, selected_cnt, &cfg, &ectx, 0, 0, 0.0f, 1);
                    if (prev_open) {
                        apply_filter_to_game(preset, tier_idx, edge_arrows, &cfg, &ectx, &hm, 1, &selected_cnt, 0);
                        hud_push_target(1, preset, tier_idx, edge_arrows, selected_cnt, &cfg, &ectx, 0, 0, 0.0f, 1);
                    }
                }
                poll_player_vehicle(&cfg, &ectx);
                update_dropoff_active(&cfg, &ectx);
            }

            if (++bg_scan_ticks >= 100 && !prev_open) {
                bg_scan_ticks = 0;
                (void)scan_blips_and_build(QNAV_PRESET_QUICK_VANILLA, QNAV_QT_VANILLA, &cfg, &ectx, 0, NULL);
                update_dropoff_active(&cfg, &ectx);
            }

            uint64_t qn_obj = 0;
            int32_t qn_state = 0;
            if (rd(QNAV_GLOBAL_QN_CTRL, &qn_obj, 8) && qn_obj > 0x100000ULL)
                (void)rd(qn_obj + 0x10ULL, &qn_state, 4);
            int is_open = (qn_state == 4);

            struct qnav_ctrl ctrl;
            memset(&ctrl, 0, sizeof ctrl);
            int have_ctrl = rd(QNAV_GAME_BASE + own_ctrl_rva(), &ctrl, 0x80) && ctrl.magic == QNAV_CTRL_MAGIC;
            if (!have_ctrl) {
                usleep(200000);
                continue;
            }

            int down_down  = ((ctrl.raw_buttons & QNAV_BTN_DOWN) != 0);
            int l2_down    = prev_l2 ? (ctrl.raw_l2 > QNAV_TRIGGER_RELEASE)
                                     : ((ctrl.raw_l2 >= QNAV_TRIGGER_THRESH) ||
                                        (ctrl.raw_l2 == 0 && (ctrl.raw_buttons & QNAV_BTN_L2) != 0));
            int r2_down    = prev_r2 ? (ctrl.raw_r2 > QNAV_TRIGGER_RELEASE)
                                     : ((ctrl.raw_r2 >= QNAV_TRIGGER_THRESH) ||
                                        (ctrl.raw_r2 == 0 && (ctrl.raw_buttons & QNAV_BTN_R2) != 0));
            int cross_down = ((ctrl.raw_buttons & QNAV_BTN_CROSS) != 0);
            int tp_down    = ((ctrl.raw_buttons & QNAV_BTN_TOUCHPAD) != 0);
            uint64_t t_loop = now_ms();

            /* Cold-boot auto-init: retry HUD & GXT2 "Markers" prompts quietly once in-game. */
            if (!hm.ready && cfg.hud_enabled && ctrl.foreach_calls >= 5u &&
                hud_attempts < 30 && (t_loop - last_hud_retry_ms >= 2000ULL)) {
                last_hud_retry_ms = t_loop;
                hud_attempts++;
                hud_init(&hm, &cfg, hud_attempts > 1 ? 1 : 0);
                if (hm.ready) {
                    hud_start_thread(&hm);
                    hud_push_target(is_open, preset, tier_idx, edge_arrows, selected_cnt,
                                    &cfg, &ectx, 1, 1, 0.0f, 0);
                    if (!announced_hud) {
                        announced_hud = 1;
                        ps5_notice("HQ Quick Nav v" QNAV_VERSION,
                                   "Active — Hold D-Pad Down (L2/R2 Filter • X Mode • Touchpad 360°)");
                    }
                }
            }
            if (!gm.bank_ok && (t_loop - last_gxt_retry_ms >= 2000ULL)) {
                last_gxt_retry_ms = t_loop;
                gxt_init(&gm, 1);
            }

            if (is_open && !prev_open) {
                if (qn_obj > 0x100000ULL) {
                    uint64_t sa = qn_obj + 0x10ULL;
                    (void)wr(QNAV_GAME_BASE + own_ctrl_rva() + offsetof(struct qnav_ctrl, qn_state_addr), &sa, 8);
                }
                if (cfg.always_reset_tab) {
                    preset = qnav_clamp_i32(cfg.default_tab, 0, QNAV_PRESET_COUNT - 1);
                }
                tier_idx = ps.tier[preset];
                edge_arrows = ps.edge[preset];
                prev_l2 = l2_down;
                prev_r2 = r2_down;
                prev_cross = cross_down;
                prev_tp = tp_down;
                set_ctrl_u32(offsetof(struct qnav_ctrl, mask_buttons), QNAV_BTN_MASK_IDLE);
                /* Compute true selected_cnt FIRST, then push wheel target ONCE (avoids double 1 MiB VRAM burst). */
                apply_filter_to_game(preset, tier_idx, edge_arrows, &cfg, &ectx, &hm, 1, &selected_cnt, 0);
                hud_push_target(1, preset, tier_idx, edge_arrows, selected_cnt, &cfg, &ectx, 1, 1, 0.55f, 0);
                last_refresh_ms = t_loop;
                L("qn: opened (preset=%d %s tier=%d edge=%d sel=%d veh=0x%x/%s ev=%d drop=%d last_vb=%d)",
                  preset, QNAV_PRESETS[preset].name, tier_idx, edge_arrows, selected_cnt,
                  (unsigned)g_last_model_hash, qnav_veh_class_name(ectx.veh_class),
                  (int)ectx.veh_is_ev, (int)ectx.veh_dropoff_active,
                  (ectx.last_veh_blip_idx == QNAV_NO_BLIP_IDX) ? -1 : (int)ectx.last_veh_blip_idx);
            } else if (!is_open && prev_open) {
                set_ctrl_u32(offsetof(struct qnav_ctrl, filter_active), 0u);
                set_ctrl_u32(offsetof(struct qnav_ctrl, overlay_vanilla), 0u);
                set_ctrl_u32(offsetof(struct qnav_ctrl, mask_buttons), 0u);
                hud_push_target(0, preset, tier_idx, edge_arrows, selected_cnt, &cfg, &ectx, 0, 0, 0.0f, 0);
                L("qn: closed (shown=%u hidden=%u)", (unsigned)ctrl.shown_calls, (unsigned)ctrl.hidden_calls);
            } else if (is_open) {
                int changed = 0, tab_changed = 0;
                float pulse_amt = 0.0f;
                if (r2_down && !prev_r2) {
                    preset = (preset + 1) % QNAV_PRESET_COUNT;
                    tier_idx = ps.tier[preset];
                    edge_arrows = ps.edge[preset];
                    gxt_trigger_pulse(&gm, 1, t_loop);
                    changed = 1; tab_changed = 1; pulse_amt = 1.0f;
                } else if (l2_down && !prev_l2) {
                    preset = (preset + QNAV_PRESET_COUNT - 1) % QNAV_PRESET_COUNT;
                    tier_idx = ps.tier[preset];
                    edge_arrows = ps.edge[preset];
                    gxt_trigger_pulse(&gm, 0, t_loop);
                    changed = 1; tab_changed = 1; pulse_amt = 1.0f;
                }
                if (cross_down && !prev_cross && QNAV_PRESETS[preset].tier_count > 0) {
                    tier_idx = (tier_idx + 1) % (int)QNAV_PRESETS[preset].tier_count;
                    ps.tier[preset] = tier_idx;
                    save_state(&ps);
                    gxt_trigger_pulse(&gm, 2, t_loop);
                    if (pulse_amt < 0.7f) pulse_amt = 0.7f;
                    changed = 1;
                }
                if (tp_down && !prev_tp && !qnav_is_pure_vanilla(preset, tier_idx)) {
                    edge_arrows = edge_arrows ? 0 : 1;
                    ps.edge[preset] = edge_arrows;
                    save_state(&ps);
                    gxt_trigger_pulse(&gm, 3, t_loop);
                    if (pulse_amt < 0.65f) pulse_amt = 0.65f;
                    changed = 1;
                }

                if (changed) {
                    /* Push wheel target IMMEDIATELY before blip scanning (async hub coalesces updates)! */
                    hud_push_target(1, preset, tier_idx, edge_arrows, selected_cnt, &cfg, &ectx,
                                    tab_changed, 0, pulse_amt, 0);
                    apply_filter_to_game(preset, tier_idx, edge_arrows, &cfg, &ectx, &hm, 1, &selected_cnt, 1);
                    hud_push_target(1, preset, tier_idx, edge_arrows, selected_cnt, &cfg, &ectx,
                                    0, 0, 0.0f, 0);
                    last_refresh_ms = t_loop;
                    L("qn: changed preset=%d (%s) tier=%d edge=%d sel=%d last_vb=%d",
                      preset, QNAV_PRESETS[preset].name, tier_idx, edge_arrows, selected_cnt,
                      (ectx.last_veh_blip_idx == QNAV_NO_BLIP_IDX) ? -1 : (int)ectx.last_veh_blip_idx);
                } else if (!qnav_is_pure_vanilla(preset, tier_idx) && (t_loop - last_refresh_ms >= 150ULL)) {
                    apply_filter_to_game(preset, tier_idx, edge_arrows, &cfg, &ectx, &hm, 1, &selected_cnt, 0);
                    hud_push_target(1, preset, tier_idx, edge_arrows, selected_cnt, &cfg, &ectx, 0, 0, 0.0f, 0);
                    last_refresh_ms = t_loop;
                }

                prev_l2 = l2_down;
                prev_r2 = r2_down;
                prev_cross = cross_down;
                prev_tp = tp_down;
            }
            prev_open = is_open;

            /* Pre-arm native GXT2 "Markers" prompts on D-Pad Down press so Scaleform
             * picks up the custom button hints before Quick Nav finishes fading in. */
            gxt_update(&gm, (is_open || down_down), preset, tier_idx, edge_arrows, &cfg, t_loop);

            struct qnav_hud_blk hdiag;
            const struct qnav_hud_blk *hdp = NULL;
            if (hm.ready && rd(QNAV_GAME_BASE + own_hud_rva(), &hdiag, 0xE0u) && hdiag.magic == QNAV_HUD_MAGIC)
                hdp = &hdiag;

            update_status((int)g_pid, qn_state, preset, tier_idx, edge_arrows, selected_cnt,
                          g_last_model_hash, &ectx,
                          ctrl.pad_calls, ctrl.foreach_calls, ctrl.shown_calls, ctrl.hidden_calls,
                          hm.ready, hdp, hm.grc_fmt, "ok");
            usleep(is_open ? 4000 : 20000);
        }
    }

exit_clean:
    L("HQ Quick Nav stopping cleanly");
    if (g_http_srv >= 0) {
        int s = g_http_srv;
        g_http_srv = -1;
        close(s);
    }
    if (g_lock_sock >= 0) {
        close(g_lock_sock);
        g_lock_sock = -1;
    }
    if (g_log) {
        fclose(g_log);
        g_log = NULL;
    }
    return 0;
}
