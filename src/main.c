#include <arpa/inet.h>
#include <errno.h>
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

int sceKernelSendNotificationRequest(int device, void *req, size_t size, int blocking);

static FILE *g_log = NULL;
static pthread_mutex_t g_log_mx = PTHREAD_MUTEX_INITIALIZER;
static int g_lock_sock = -1;
static volatile int g_http_srv = -1;
static pid_t g_pid = -1;
static int g_mvfg_loader = 0;
static int g_mvfg_auto = 0;

/* Live vehicle & purple vehicle robbery session state */
static uint32_t g_last_model_hash = 0;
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
    uint32_t veh_hash;
    uint8_t  veh_class;
    uint8_t  veh_is_ev;
    uint8_t  dropoff_active;
    uint64_t pad_calls;
    uint64_t foreach_calls;
    uint32_t shown_calls;
    uint32_t hidden_calls;
    char     note[128];
};

static struct live_status g_stat;
static pthread_mutex_t g_stat_mx = PTHREAD_MUTEX_INITIALIZER;

static void update_status(int pid, int qn_state, int preset, int tier_idx, int edge_arrows,
                          int selected_cnt, uint32_t veh_hash, const struct qnav_eval_ctx *ctx,
                          uint64_t pad_calls, uint64_t foreach_calls,
                          uint32_t shown, uint32_t hidden, const char *note) {
    pthread_mutex_lock(&g_stat_mx);
    g_stat.pid            = pid;
    g_stat.qn_state       = qn_state;
    g_stat.preset         = preset;
    g_stat.tier_idx       = tier_idx;
    g_stat.edge_arrows    = edge_arrows;
    g_stat.selected_cnt   = selected_cnt;
    g_stat.mvfg_loader    = g_mvfg_loader;
    g_stat.mvfg_auto      = g_mvfg_auto;
    g_stat.veh_hash       = veh_hash;
    g_stat.veh_class      = ctx ? ctx->veh_class : 0;
    g_stat.veh_is_ev      = ctx ? ctx->veh_is_ev : 0;
    g_stat.dropoff_active = ctx ? ctx->veh_dropoff_active : 0;
    g_stat.pad_calls      = pad_calls;
    g_stat.foreach_calls  = foreach_calls;
    g_stat.shown_calls    = shown;
    g_stat.hidden_calls   = hidden;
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
                          ? QNAV_PRESETS[st.preset].name : "Quick + Vanilla";
        const char *note = st.note[0] ? st.note : "ok";
        int off = snprintf(body, sizeof body,
            "HTTP/1.0 200 OK\r\n"
            "Content-Type: text/plain; charset=utf-8\r\n"
            "Connection: close\r\n\r\n"
            "version=%s pid=%d qn_state=%d preset=%d (%s) tier=%d edge=%d selected=%d "
            "veh_hash=0x%x veh_class=%s ev=%d dropoff=%d "
            "mvfg_ldr=%d mvfg_auto=%d pad_calls=%llu foreach_calls=%llu shown=%u hidden=%u note=%s\n---\n",
            QNAV_VERSION, st.pid, st.qn_state, st.preset, pname, st.tier_idx, st.edge_arrows,
            st.selected_cnt,
            (unsigned)st.veh_hash, qnav_veh_class_name(st.veh_class),
            (int)st.veh_is_ev, (int)st.dropoff_active,
            st.mvfg_loader, st.mvfg_auto,
            (unsigned long long)st.pad_calls, (unsigned long long)st.foreach_calls,
            (unsigned)st.shown_calls, (unsigned)st.hidden_calls, note);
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
    return g_pid > 0 && kx_mdbg_copyout(g_pid, (intptr_t)addr, out, len) == 0;
}

static int wr(uint64_t addr, const void *in, size_t len) {
    return g_pid > 0 && (kx_mdbg_copyin(g_pid, in, (intptr_t)addr, len) == 0 ||
                         kx_proc_copyin(g_pid, in, (intptr_t)addr, len) == 0);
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

static pid_t find_game_pid(int *mvfg_loader_out, int *mvfg_auto_out) {
    int mib[3] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC };
    size_t size = 0;
    if (mvfg_loader_out) *mvfg_loader_out = 0;
    if (mvfg_auto_out)   *mvfg_auto_out   = 0;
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

    if (strstr(buf, "config_version=4") == NULL) {
        const char *bak = "/data/hq_quick_nav/config.v3.bak";
        (void)unlink(bak);
        (void)rename(QNAV_CONF, bak);
        write_default_cfg(cfg, seen_mtime);
        L("cfg: migrated old config to %s and wrote v%d defaults", bak, QNAV_CONFIG_VER);
        return 1;
    }

    qnav_cfg_parse(cfg, buf);
    L("cfg: ver=%d def_tab=%d reset_tab=%d tiers=%d,%d,%d auto_r=%dm dropoff=%dmin prompts=%d toast=%d ev_ovr=%d gas_ovr=%d",
      (int)cfg->config_version, (int)cfg->default_tab, (int)cfg->always_reset_tab,
      (int)cfg->tier_counts[0], (int)cfg->tier_counts[1], (int)cfg->tier_counts[2],
      (int)cfg->auto_nearby_radius_m, (int)cfg->veh_dropoff_window_min,
      (int)cfg->show_prompts, (int)cfg->toast,
      cfg->ev_model_cnt, cfg->gas_model_cnt);
    return 1;
}

static int wait_for_game_and_mvfg(void) {
    if (!g_mvfg_loader && !g_mvfg_auto) {
        for (int i = 0; i < 50; i++) {
            if (poll_stop_request()) return 0;
            int mv_l = 0, mv_a = 0;
            if (find_game_pid(&mv_l, &mv_a) != g_pid) return 0;
            uint64_t got = 0;
            if (rd(QNAV_GAME_BASE + QNAV_PAD_GOT_RVA, &got, 8) && got != 0)
                return 1;
            usleep(100000);
        }
        return 1;
    }

    L("attach: ps5-mvfg detected (loader=%d auto=%d); waiting for init...", g_mvfg_loader, g_mvfg_auto);
    uint64_t start_ms = now_ms();
    uint64_t loader_done_at = 0;
    int saw_loader = g_mvfg_loader;

    for (int i = 0; i < 3000; i++) {
        if (poll_stop_request()) return 0;
        int mv_ldr = 0, mv_auto = 0;
        if (find_game_pid(&mv_ldr, &mv_auto) != g_pid) return 0;
        if (mv_ldr) saw_loader = 1;

        uint64_t as_magic = 0, as_run = 1, as_called = 0, got = 0;
        rd(QNAV_GAME_BASE + MVFG_AS_RVA, &as_magic, 8);
        rd(QNAV_GAME_BASE + MVFG_AS_RVA + MVFG_AS_RUN_OFF, &as_run, 8);
        rd(QNAV_GAME_BASE + MVFG_AS_RVA + MVFG_AS_CALLED_OFF, &as_called, 8);
        rd(QNAV_GAME_BASE + QNAV_PAD_GOT_RVA, &got, 8);

        if (as_magic == MVFG_AS_MAGIC && as_called == 1 && as_run == 0) {
            if (loader_done_at == 0) loader_done_at = now_ms();
            if (got != 0 && (got < 0x800000000ULL || got >= 0x801000000ULL)) {
                L("attach: ps5-mvfg settled at 0x%llx", (unsigned long long)got);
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

/* Prompt management for native GXT2 "Cycle" object (0x8061676AAB0). */
struct qnav_prompt_mgr {
    int      ready;
    int      patched;
    uint64_t orig_str;
};

static void prompt_init(struct qnav_prompt_mgr *pm) {
    memset(pm, 0, sizeof *pm);
    uint64_t vt = 0;
    if (!rd(QNAV_GXT_BANK_BASE, &vt, 8) || vt != QNAV_GXT_BANK_VTABLE) {
        L("prompt: gxt bank missing (vt=0x%llx)", (unsigned long long)vt);
        return;
    }
    uint64_t pair[2] = { 0, 0 };
    if (!rd(QNAV_GXT_OBJ_CYCLE, pair, sizeof pair) || pair[0] != QNAV_GXT_TXT_CLASS || pair[1] == 0) {
        L("prompt: GXT_OBJ_CYCLE invalid");
        return;
    }
    if (pair[1] == QNAV_GAME_BASE + QNAV_PROMPT_CYCLE_RVA) {
        pm->ready = 1;
        pm->patched = 1;
        pm->orig_str = 0;
    } else {
        char cur[32];
        memset(cur, 0, sizeof cur);
        if (!rd(pair[1], cur, sizeof cur - 1) || strncmp(cur, "Cycle", 5) != 0) {
            L("prompt: GXT_OBJ_CYCLE unexpected text '%s'", cur);
            return;
        }
        pm->orig_str = pair[1];
        pm->ready = 1;
        pm->patched = 0;
    }
    L("prompt: ready (orig=0x%llx)", (unsigned long long)pm->orig_str);
}

static void prompt_set(struct qnav_prompt_mgr *pm, const char *text) {
    if (!pm->ready || !text || !text[0]) return;
    char tmp[QNAV_PROMPT_CAP];
    size_t n = strlen(text);
    if (n >= sizeof tmp) n = sizeof tmp - 1;
    memcpy(tmp, text, n);
    tmp[n] = 0;
    uint64_t dst = QNAV_GAME_BASE + QNAV_PROMPT_CYCLE_RVA;
    if (wr(dst, tmp, n + 1) && wr(QNAV_GXT_OBJ_CYCLE + 8ULL, &dst, 8))
        pm->patched = 1;
}

static void prompt_restore(struct qnav_prompt_mgr *pm) {
    if (!pm->ready || !pm->patched) return;
    if (pm->orig_str != 0) {
        if (wr(QNAV_GXT_OBJ_CYCLE + 8ULL, &pm->orig_str, 8))
            pm->patched = 0;
    } else {
        const char *vanilla = "Cycle";
        uint64_t dst = QNAV_GAME_BASE + QNAV_PROMPT_CYCLE_RVA;
        if (wr(dst, vanilla, 6) && wr(QNAV_GXT_OBJ_CYCLE + 8ULL, &dst, 8))
            pm->patched = 0;
    }
}

static int install_hooks(void) {
    const uint64_t ctrl_addr = QNAV_GAME_BASE + QNAV_CTRL_RVA;
    const uint64_t got_addr  = QNAV_GAME_BASE + QNAV_PAD_GOT_RVA;
    const uint64_t call_addr = QNAV_FOREACH_CALL_ADDR;
    const unsigned char vanilla_call[5] = { 0xE8u, 0xEEu, 0xD4u, 0xF8u, 0xFFu };

    struct qnav_ctrl ctrl;
    memset(&ctrl, 0, sizeof ctrl);
    (void)rd(ctrl_addr, &ctrl, sizeof ctrl);

    int have_existing = (ctrl.magic == QNAV_CTRL_MAGIC && ctrl.version >= 1u && ctrl.version <= QNAV_CTRL_ABI_VER);
    int same_abi = (have_existing && ctrl.version == QNAV_CTRL_ABI_VER);

    /* ---- 1) scePadReadState GOT hook ---- */
    uint64_t cur_got = 0;
    if (!rd(got_addr, &cur_got, 8) || cur_got == 0) {
        L("hook: scePadReadState GOT unreadable");
        return 0;
    }

    int pad_reattached = 0;
    uint64_t pad_cave_rva = 0;
    if (have_existing && ctrl.pad_cave_rva >= QNAV_CA_LO &&
        ctrl.pad_cave_rva + PAD_HOOK_LEN <= QNAV_CA_HI &&
        cur_got == QNAV_GAME_BASE + ctrl.pad_cave_rva) {
        unsigned char existing[512];
        if (same_abi && PAD_HOOK_LEN <= sizeof existing &&
            rd(QNAV_GAME_BASE + ctrl.pad_cave_rva, existing, PAD_HOOK_LEN) &&
            qnav_cave_matches_multi(existing, PAD_HOOK_CAVE, PAD_HOOK_LEN,
                                    PAD_HOOK_REL_COUNT, PAD_HOOK_REL_OFFS, PAD_HOOK_REL_ADDENDS,
                                    QNAV_GAME_BASE + ctrl.pad_cave_rva, ctrl_addr)) {
            pad_cave_rva = ctrl.pad_cave_rva;
            pad_reattached = 1;
            L("hook: reattached pad cave @ 0x%llx (orig_pad=0x%llx)",
              (unsigned long long)(QNAV_GAME_BASE + pad_cave_rva),
              (unsigned long long)ctrl.orig_pad);
        } else if (ctrl.orig_pad != 0) {
            L("hook: restoring old pad GOT (v%u -> v%u) -> 0x%llx",
              (unsigned)ctrl.version, (unsigned)QNAV_CTRL_ABI_VER, (unsigned long long)ctrl.orig_pad);
            if (!wr_prot(got_addr, &ctrl.orig_pad, 8)) return 0;
            cur_got = ctrl.orig_pad;
            usleep(50000);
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
        if (have_existing && ctrl.qn_cave_rva >= QNAV_CA_LO &&
            ctrl.qn_cave_rva + QNAV_HOOK_LEN <= QNAV_CA_HI &&
            cur_target == QNAV_GAME_BASE + ctrl.qn_cave_rva) {
            unsigned char existing[1024];
            if (same_abi && QNAV_HOOK_LEN <= sizeof existing &&
                rd(QNAV_GAME_BASE + ctrl.qn_cave_rva, existing, QNAV_HOOK_LEN) &&
                qnav_cave_matches_multi(existing, QNAV_HOOK_CAVE, QNAV_HOOK_LEN,
                                        QNAV_HOOK_REL_COUNT, QNAV_HOOK_REL_OFFS, QNAV_HOOK_REL_ADDENDS,
                                        QNAV_GAME_BASE + ctrl.qn_cave_rva, ctrl_addr)) {
                qn_cave_rva = ctrl.qn_cave_rva;
                qn_reattached = 1;
                L("hook: reattached qnav cave @ 0x%llx",
                  (unsigned long long)(QNAV_GAME_BASE + qn_cave_rva));
            } else {
                L("hook: restoring old qnav call (v%u -> v%u) -> vanilla",
                  (unsigned)ctrl.version, (unsigned)QNAV_CTRL_ABI_VER);
                if (!wr_prot(call_addr, vanilla_call, 5)) return 0;
                is_vanilla_call = 1;
                usleep(50000);
            }
        } else if (have_existing && !same_abi && cur_target >= QNAV_GAME_BASE + QNAV_CA_LO &&
                   cur_target < QNAV_GAME_BASE + QNAV_CA_HI) {
            L("hook: restoring prior qnav call (v%u -> v%u) -> vanilla",
              (unsigned)ctrl.version, (unsigned)QNAV_CTRL_ABI_VER);
            if (!wr_prot(call_addr, vanilla_call, 5)) return 0;
            is_vanilla_call = 1;
            usleep(50000);
        } else {
            L("hook: call site 0x%llx points to unknown target 0x%llx; refusing to overwrite",
              (unsigned long long)call_addr, (unsigned long long)cur_target);
            return 0;
        }
    }

    /* Allocate and write any missing caves before touching ctrl / hooks. */
    unsigned char area[QNAV_CA_SPAN];
    if (!pad_reattached || !qn_reattached) {
        if (!rd(QNAV_GAME_BASE + QNAV_CA_LO, area, sizeof area)) {
            L("hook: code padding unreadable");
            return 0;
        }
    }

    if (!pad_reattached) {
        pad_cave_rva = qnav_find_free_cave(area, PAD_HOOK_LEN, QNAV_PAD_PREF_RVA, 16);
        if (!pad_cave_rva) pad_cave_rva = qnav_find_free_cave(area, PAD_HOOK_LEN, 0, 8);
        if (!pad_cave_rva) {
            L("hook: no free .text cave for pad_hook (%u bytes)", (unsigned)PAD_HOOK_LEN);
            return 0;
        }
        unsigned char patched[512], verify[512];
        uint64_t cave_addr = QNAV_GAME_BASE + pad_cave_rva;
        if (!qnav_patch_cave_multi(patched, PAD_HOOK_CAVE, PAD_HOOK_LEN,
                                   PAD_HOOK_REL_COUNT, PAD_HOOK_REL_OFFS, PAD_HOOK_REL_ADDENDS,
                                   cave_addr, ctrl_addr) ||
            !wr_prot(cave_addr, patched, PAD_HOOK_LEN) ||
            !rd(cave_addr, verify, PAD_HOOK_LEN) ||
            memcmp(patched, verify, PAD_HOOK_LEN) != 0) {
            L("hook: pad cave write/verify failed @ 0x%llx", (unsigned long long)cave_addr);
            return 0;
        }
        memset(area + (pad_cave_rva - QNAV_CA_LO), 0xCC, PAD_HOOK_LEN);
        L("hook: installed pad cave @ 0x%llx (%u bytes)", (unsigned long long)cave_addr, (unsigned)PAD_HOOK_LEN);
    }

    if (!qn_reattached) {
        qn_cave_rva = qnav_find_free_cave(area, QNAV_HOOK_LEN, QNAV_QN_PREF_RVA, 16);
        if (!qn_cave_rva) qn_cave_rva = qnav_find_free_cave(area, QNAV_HOOK_LEN, 0, 8);
        if (!qn_cave_rva) {
            L("hook: no free .text cave for qnav_hook (%u bytes)", (unsigned)QNAV_HOOK_LEN);
            return 0;
        }
        unsigned char patched[1024], verify[1024];
        uint64_t cave_addr = QNAV_GAME_BASE + qn_cave_rva;
        if (!qnav_patch_cave_multi(patched, QNAV_HOOK_CAVE, QNAV_HOOK_LEN,
                                   QNAV_HOOK_REL_COUNT, QNAV_HOOK_REL_OFFS, QNAV_HOOK_REL_ADDENDS,
                                   cave_addr, ctrl_addr) ||
            !wr_prot(cave_addr, patched, QNAV_HOOK_LEN) ||
            !rd(cave_addr, verify, QNAV_HOOK_LEN) ||
            memcmp(patched, verify, QNAV_HOOK_LEN) != 0) {
            L("hook: qnav cave write/verify failed @ 0x%llx", (unsigned long long)cave_addr);
            return 0;
        }
        L("hook: installed qnav cave @ 0x%llx (%u bytes)", (unsigned long long)cave_addr, (unsigned)QNAV_HOOK_LEN);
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
    fresh.orig_foreach                  = QNAV_ORIG_FOREACH_ADDR;
    fresh.orig_cb                       = QNAV_ORIG_CB_ADDR;
    fresh.orig_pad                      = pad_reattached ? ctrl.orig_pad : cur_got;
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

    if (!pad_reattached) {
        uint64_t new_got = QNAV_GAME_BASE + pad_cave_rva;
        if (!wr_prot(got_addr, &new_got, 8)) {
            L("hook: failed to update scePadReadState GOT");
            return 0;
        }
        L("hook: chained scePadReadState GOT -> 0x%llx (orig=0x%llx)",
          (unsigned long long)new_got, (unsigned long long)cur_got);
    }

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
    (void)wr(QNAV_GAME_BASE + QNAV_CTRL_RVA + off, &val, 4);
}

static void poll_player_vehicle(const struct qnav_cfg *cfg, struct qnav_eval_ctx *ctx) {
    uint64_t radio_obj = 0;
    if (rd(QNAV_GAME_BASE + QNAV_RADIO_OBJ_RVA, &radio_obj, 8) && radio_obj > 0x100000ULL) {
        uint64_t cur_veh = 0, last_veh = 0;
        (void)rd(radio_obj + QNAV_RADIO_CUR_VEH_OFF, &cur_veh, 8);
        (void)rd(radio_obj + QNAV_RADIO_LAST_VEH_OFF, &last_veh, 8);
        uint64_t veh = cur_veh ? cur_veh : last_veh;
        if (veh > 0x100000ULL) {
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
                                const struct qnav_eval_ctx *ctx, int read_tags,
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

            float d2 = 0.0f;
            if (have_ppos) {
                float bx = 0.0f, by = 0.0f, bz = 0.0f;
                memcpy(&bx, b + 0xD0, 4);
                memcpy(&by, b + 0xD4, 4);
                memcpy(&bz, b + 0xD8, 4);
                float dx = bx - px, dy = by - py, dz = bz - pz;
                d2 = dx * dx + dy * dy + dz * dz;
            } else {
                memcpy(&d2, b + 0x104, 4);
            }

            struct qnav_blip_info *it = &items[n_items++];
            it->idx     = idx;
            it->cat     = cat;
            it->style   = style;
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
    return qnav_build_bitset(items, n_items, preset, tier_idx, cfg, ctx, out_bitset);
}

static void apply_filter_to_game(int preset, int tier_idx, int edge_arrows,
                                 const struct qnav_cfg *cfg, struct qnav_eval_ctx *ctx,
                                 struct qnav_prompt_mgr *pm, int qn_open,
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
    (void)wr(QNAV_GAME_BASE + QNAV_BITSET_RVA, bs, sizeof bs);
    set_ctrl_u32(offsetof(struct qnav_ctrl, overlay_vanilla), 0u);
    set_ctrl_u32(offsetof(struct qnav_ctrl, edge_arrows), edge_arrows ? 1u : 0u);
    set_ctrl_u32(offsetof(struct qnav_ctrl, filter_active), (qn_open && !pure_van) ? 1u : 0u);

    if (qn_open && cfg->show_prompts) {
        char pbuf[QNAV_PROMPT_CAP];
        qnav_format_prompt(pbuf, sizeof pbuf, preset, sel, tier_idx, edge_arrows, cfg, ctx);
        prompt_set(pm, pbuf);
    }

    if (send_toast && cfg->toast) {
        char line[128];
        if (pure_van) {
            snprintf(line, sizeof line, "Quick + Vanilla | Vanilla (default)");
        } else if (preset == QNAV_PRESET_QUICK_VANILLA) {
            const char *ev_tag = ctx->veh_is_ev ? " [EV]" : "";
            snprintf(line, sizeof line, "Quick + Vanilla%s (%d) | Quick | 360: %s",
                     ev_tag, sel, edge_arrows ? "ON" : "OFF");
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
    update_status(-1, 0, 0, 0, 0, 0, 0, NULL, 0, 0, 0, 0, "starting");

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
    struct qnav_eval_ctx ectx = { 0, 0, 0, 0 };
    struct qnav_prompt_mgr pm;
    memset(&pm, 0, sizeof pm);

    for (;;) {
        if (poll_stop_request()) goto exit_clean;

        g_pid = find_game_pid(&g_mvfg_loader, &g_mvfg_auto);
        if (g_pid <= 0) {
            update_status(-1, 0, preset, tier_idx, edge_arrows, 0, g_last_model_hash, &ectx, 0, 0, 0, 0, "waiting_game");
            usleep(500000);
            continue;
        }

        L("game: found eboot.bin pid=%d (mvfg_ldr=%d mvfg_auto=%d)", (int)g_pid, g_mvfg_loader, g_mvfg_auto);
        if (!wait_for_game_and_mvfg()) {
            if (poll_stop_request()) goto exit_clean;
            g_pid = -1;
            usleep(300000);
            continue;
        }

        if (!install_hooks()) {
            update_status((int)g_pid, 0, preset, tier_idx, edge_arrows, 0, g_last_model_hash, &ectx, 0, 0, 0, 0, "hook_failed");
            usleep(2000000);
            continue;
        }

        prompt_init(&pm);
        poll_player_vehicle(&cfg, &ectx);
        update_dropoff_active(&cfg, &ectx);
        L("veh: init hash=0x%x class=%s ev=%d", (unsigned)g_last_model_hash, qnav_veh_class_name(ectx.veh_class), (int)ectx.veh_is_ev);
        ps5_notice("HQ Quick Nav v" QNAV_VERSION, "Active — Hold D-Pad Down + L2/R2 to filter");

        int prev_open = 0;
        int prev_l2 = 0, prev_r2 = 0, prev_cross = 0, prev_tp = 0;
        uint64_t last_refresh_ms = 0;
        int health_ticks = 0;
        int bg_scan_ticks = 0;

        for (;;) {
            if (poll_stop_request()) {
                set_ctrl_u32(offsetof(struct qnav_ctrl, filter_active), 0u);
                set_ctrl_u32(offsetof(struct qnav_ctrl, overlay_vanilla), 0u);
                set_ctrl_u32(offsetof(struct qnav_ctrl, mask_buttons), 0u);
                set_ctrl_u32(offsetof(struct qnav_ctrl, pad_active), 0u);
                prompt_restore(&pm);
                goto exit_clean;
            }

            if (++health_ticks >= 25) {
                health_ticks = 0;
                int mv_l = 0, mv_a = 0;
                if (find_game_pid(&mv_l, &mv_a) != g_pid) {
                    L("game: process ended");
                    g_pid = -1;
                    break;
                }
                if (load_or_create_cfg(&cfg, &cfg_mtime, 0)) {
                    if (prev_open) {
                        apply_filter_to_game(preset, tier_idx, edge_arrows, &cfg, &ectx, &pm, 1, &selected_cnt, 0);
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
            int have_ctrl = rd(QNAV_GAME_BASE + QNAV_CTRL_RVA, &ctrl, 0x80) && ctrl.magic == QNAV_CTRL_MAGIC;
            if (!have_ctrl) {
                usleep(200000);
                continue;
            }

            int l2_down    = ((ctrl.raw_buttons & QNAV_BTN_L2) != 0) || (ctrl.raw_l2 >= QNAV_TRIGGER_THRESH);
            int r2_down    = ((ctrl.raw_buttons & QNAV_BTN_R2) != 0) || (ctrl.raw_r2 >= QNAV_TRIGGER_THRESH);
            int cross_down = ((ctrl.raw_buttons & QNAV_BTN_CROSS) != 0);
            int tp_down    = ((ctrl.raw_buttons & QNAV_BTN_TOUCHPAD) != 0);

            if (is_open && !prev_open) {
                if (qn_obj > 0x100000ULL) {
                    uint64_t sa = qn_obj + 0x10ULL;
                    (void)wr(QNAV_GAME_BASE + QNAV_CTRL_RVA + offsetof(struct qnav_ctrl, qn_state_addr), &sa, 8);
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
                apply_filter_to_game(preset, tier_idx, edge_arrows, &cfg, &ectx, &pm, 1, &selected_cnt, 0);
                last_refresh_ms = now_ms();
                L("qn: opened (preset=%d %s tier=%d edge=%d sel=%d veh=0x%x/%s ev=%d drop=%d)",
                  preset, QNAV_PRESETS[preset].name, tier_idx, edge_arrows, selected_cnt,
                  (unsigned)g_last_model_hash, qnav_veh_class_name(ectx.veh_class),
                  (int)ectx.veh_is_ev, (int)ectx.veh_dropoff_active);
            } else if (!is_open && prev_open) {
                set_ctrl_u32(offsetof(struct qnav_ctrl, filter_active), 0u);
                set_ctrl_u32(offsetof(struct qnav_ctrl, overlay_vanilla), 0u);
                set_ctrl_u32(offsetof(struct qnav_ctrl, mask_buttons), 0u);
                prompt_restore(&pm);
                L("qn: closed (shown=%u hidden=%u)", (unsigned)ctrl.shown_calls, (unsigned)ctrl.hidden_calls);
            } else if (is_open) {
                int changed = 0;
                if (r2_down && !prev_r2) {
                    preset = (preset + 1) % QNAV_PRESET_COUNT;
                    tier_idx = ps.tier[preset];
                    edge_arrows = ps.edge[preset];
                    changed = 1;
                } else if (l2_down && !prev_l2) {
                    preset = (preset + QNAV_PRESET_COUNT - 1) % QNAV_PRESET_COUNT;
                    tier_idx = ps.tier[preset];
                    edge_arrows = ps.edge[preset];
                    changed = 1;
                }
                if (cross_down && !prev_cross && QNAV_PRESETS[preset].tier_count > 0) {
                    tier_idx = (tier_idx + 1) % (int)QNAV_PRESETS[preset].tier_count;
                    ps.tier[preset] = tier_idx;
                    save_state(&ps);
                    changed = 1;
                }
                if (tp_down && !prev_tp && !qnav_is_pure_vanilla(preset, tier_idx)) {
                    edge_arrows = edge_arrows ? 0 : 1;
                    ps.edge[preset] = edge_arrows;
                    save_state(&ps);
                    changed = 1;
                }

                uint64_t t = now_ms();
                if (changed) {
                    apply_filter_to_game(preset, tier_idx, edge_arrows, &cfg, &ectx, &pm, 1, &selected_cnt, 1);
                    last_refresh_ms = t;
                    L("qn: changed preset=%d (%s) tier=%d edge=%d sel=%d",
                      preset, QNAV_PRESETS[preset].name, tier_idx, edge_arrows, selected_cnt);
                } else if (!qnav_is_pure_vanilla(preset, tier_idx) && (t - last_refresh_ms >= 150ULL)) {
                    apply_filter_to_game(preset, tier_idx, edge_arrows, &cfg, &ectx, &pm, 1, &selected_cnt, 0);
                    last_refresh_ms = t;
                }

                prev_l2 = l2_down;
                prev_r2 = r2_down;
                prev_cross = cross_down;
                prev_tp = tp_down;
            }
            prev_open = is_open;

            update_status((int)g_pid, qn_state, preset, tier_idx, edge_arrows, selected_cnt,
                          g_last_model_hash, &ectx,
                          ctrl.pad_calls, ctrl.foreach_calls, ctrl.shown_calls, ctrl.hidden_calls, "ok");
            usleep(20000);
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
