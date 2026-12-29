/* D24M: the redraw worker threads (render_worker.c), with a stand-in draw.
 *   ownership  a worker's hand-back of a job slot is its last write to it, and
 *              no two jobs ever share one (review TH01)
 *   deaths     workers that end are replaced for as long as it takes (TH04)
 *   stuck      a worker that answers no stop is replaced, and quitting ends (TH05)
 * The source is included, so its atomic operations can be watched. */
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
static void wrote(const volatile void *p);
static void moved(const volatile void *p, uint32_t to);
static int moved_u32(const volatile void *p, uint32_t to) { moved(p, to); return 1; }
#undef atomic_store
#define atomic_store(p, v) (wrote(p), atomic_store_explicit((p), (v), memory_order_seq_cst))
#undef atomic_compare_exchange_strong
#define atomic_compare_exchange_strong(p, e, v) \
    (atomic_compare_exchange_strong_explicit((p), (e), (v), memory_order_seq_cst, memory_order_seq_cst) && moved_u32((p), (uint32_t)(v)))
#include "../../psxrecomp/runtime/src/render_worker.c"
/* The stall log (stall_log.c) is not part of this test. */
int psx_stall_enter(int part) { (void)part; return -1; }
void psx_stall_leave(int before) { (void)before; }
uint64_t psx_stall_work_begin(const char *what) { (void)what; return 0; }
void psx_stall_work_end(uint64_t begun) { (void)begun; }

/* ---- what render_worker.c needs from the rest of the framework ---------- */
PSX_RL int g_psx_icache_active, g_psx_load_delay, g_psx_render_untimed, g_render_replay_active, g_render_replay_record;
PSX_RL int psx_in_device_service, g_psx_rw_lean_suspend, g_psx_mod_hook_depth;
PSX_RL uint64_t psx_cycle_count, g_trk_faults, g_trk_pages_copied, g_trk_resync_checked, g_trk_resync_bad;
uint64_t g_pub_pages, g_pub_written, g_pub_whole;
#define IMAGE 4096
static uint8_t live_image;
static PSX_RL uint8_t mine[IMAGE];
size_t render_replay_image_bytes(void) { return IMAGE; }
void render_replay_image_save(uint8_t *d) { memset(d, live_image, IMAGE); }
void render_replay_image_load(const uint8_t *s) { memcpy(mine, s, IMAGE); }
int render_replay_image_load_tracked(const uint8_t *s, int a, int b) { (void)a; (void)b; render_replay_image_load(s); return 0; }
int render_replay_image_save_tracked(uint8_t *d, int s) { (void)s; render_replay_image_save(d); return 0; }
void render_replay_image_diff(const uint8_t *s, uint32_t o[6]) { (void)s; memset(o, 0, 24); }
void render_replay_image_untrack(void) {}
uint64_t render_replay_lean_nodes(void) { return 0; }
void render_replay_reset_channel(void) {}
int psx_rw_lean(void) { return 0; }
static PSX_RL uint32_t **out_buf, *out_cap, out_n;
void render_replay_record_begin(uint32_t *b, uint32_t c) { (void)b; (void)c; }
void render_replay_record_begin_grow(uint32_t **b, uint32_t *c, uint32_t m) { (void)m; out_buf = b; out_cap = c; out_n = 0; }
uint32_t render_replay_record_end(int *o) { *o = 0; return out_n; }
static void put(uint32_t w) {
    if (out_n == *out_cap) { *out_cap = *out_cap ? *out_cap * 2u : 256u; *out_buf = (uint32_t *)realloc(*out_buf, *out_cap * 4u); }
    (*out_buf)[out_n++] = w;
}
int render_replay_begin(void) { return 1; }
int render_replay_feed(const uint32_t *w, uint32_t n) { (void)w; (void)n; return 1; }
int render_replay_end(int ok) { return ok; }
void overlay_loader_get_counters(uint32_t *a, uint32_t *b, uint32_t *c, uint64_t *d, uint64_t *e, uint64_t *f, uint32_t *g,
                                 uint32_t *h, uint32_t *i, int *j, uint32_t *k) {
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)i; (void)j; (void)k;
}
static uint32_t mod_bytes;
uint32_t psx_mod_memory_used_bytes(void) { return mod_bytes; }
void debug_server_set_fmv_quiet(int q) { (void)q; }
int psx_ws_x_margin(void) { return 0; }
void gpu_ws_set_margin_override(int v) { (void)v; }
void psx_placement_pin_emulation(void) {}
void psx_placement_pin_side(void) {}
void host_profiler_start(void) {}
void host_profiler_flush(void) {}
int psx_rt_enabled(void) { return 0; }
int psx_rt_job_held(int j) { (void)j; return 0; }
void psx_rt_publish(int s) { (void)s; }
uint32_t psx_rt_epoch(void) { return 0; }
void psx_rt_poll(void) {}
int psx_rt_render(int a, const uint32_t *b, uint32_t c, int d, int e) { (void)a; (void)b; (void)c; (void)d; (void)e; return 0; }
int psx_rt_cache_pending(int c) { (void)c; return 0; }
double psx_rt_latency_ms(void) { return 0; }
int psx_rt_wait(int c, double m) { (void)c; (void)m; return 0; }
double psx_rt_wait_budget(void) { return 30.0; }
void psx_rt_note_validation(int e) { (void)e; }
int psx_rt_cache_sig(int c, uint32_t o[16]) { (void)c; (void)o; return 0; }
void gl_rt_state_sig(uint32_t o[16]) { (void)o; }
int gl_replay_set_capture_cache(int c) { (void)c; return 1; }
void gl_replay_reset_capture_cache(void) {}
int gl_replay_cache_valid(int c) { (void)c; return 0; }
int gl_replay_compare_cache(int a, int b) { (void)a; (void)b; return 0; }
int gl_replay_mirror_defer(int a) { (void)a; return 0; }
int gl_replay_ordered_semi(int a) { (void)a; return 0; }
int gl_replay_zprepass(int a) { (void)a; return 0; }
int gl_replay_tex_lean(int a) { (void)a; return 0; }
int gl_replay_cache_to_bank(int a, int b, int c, int d, int e, const float *f, float g) {
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; return 0;
}

/* ---- the watch: the slot a worker holds, by its own atomic operations ---- */
static PSX_RL int held = -1;
static _Atomic int late_writes;
static int slot_of(const volatile void *p) {
    if (!s_sh || (const char *)p < (const char *)s_sh->jobs || (const char *)p >= (const char *)(s_sh->jobs + RW_JOBS)) return -1;
    return (int)(((const char *)p - (const char *)s_sh->jobs) / (ptrdiff_t)sizeof(RwJob));
}
static void wrote(const volatile void *p) {
    if (psx_rl_worker != PSX_RL_THREAD) return;
    const int j = slot_of(p);
    if (j >= 0 && j != held) atomic_fetch_add(&late_writes, 1);
}
static void moved(const volatile void *p, uint32_t to) {
    if (psx_rl_worker != PSX_RL_THREAD) return;
    const int j = slot_of(p);
    if (j < 0) return;
    if ((to & 7u) == RW_RUNNING) held = j; else held = -1;   /* a worker moves a slot to take it or to return it */
}

/* ---- the draw ------------------------------------------------------------ */
typedef struct { uint32_t tag, words; int what; } Ask;       /* what: 0 draw, 1 end the worker, 2 never return */
static PSX_RL uint32_t copied_value;
PSX_RL_COPY(copied_value)
static _Atomic int stuck;
static int draw(CPUState *cpu, const void *params, uint32_t len) {
    Ask a; (void)len; memcpy(&a, params, sizeof a);
    if (a.what == 1) psx_rl_stop_job("test");
    if (a.what == 2) { atomic_fetch_add(&stuck, 1); for (;;) SDL_Delay(5); }
    for (int i = 1; i < IMAGE; i++) if (mine[i] != mine[0]) { put(0xdeadu); return 1; }   /* half an image */
    put(a.tag); put(mine[0]); put(cpu->gpr[4]); put(copied_value);
    for (uint32_t i = 0; i < a.words; i++) put(a.tag);
    return 1;
}
static CPUState cpu;
static int fails;
static void check(int ok, const char *what) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); fails += !ok; }
static int submit(uint32_t tag, uint32_t words, int what) { Ask a = {tag, words, what}; return psx_mod_replay_submit(0, &a, sizeof a, tag); }
static uint32_t seed = 21;
static uint32_t rnd(uint32_t n) { seed = seed * 1664525u + 1013904223u; return (seed >> 8) % n; }

static void ownership(uint32_t ms) {
    struct { int job, slot, sure; uint32_t tag, image; } q[24];
    uint32_t image[RW_SLOTS] = {0}, tag = 1, made = 0;
    int n = 0; long good = 0, wrong = 0;
    const uint64_t t0 = ticks_us(ticks());
    while (ticks_us(ticks()) - t0 < (uint64_t)ms * 1000u) {
        const int slot = (int)rnd(RW_SLOTS); const uint32_t r = rnd(100);
        if (r < 32) {
            if (r >= 30) { copied_value = ++mod_bytes; for (int i = 0; i < n; i++) q[i].sure = 0; }   /* a refresh */
            live_image = (uint8_t)(made + 1u); cpu.gpr[4] = made + 1u;
            if (psx_mod_replay_publish(slot, &cpu)) {
                image[slot] = ++made;
                for (int i = 0; i < n; i++) if (q[i].slot == slot) q[i].sure = 0;
            }
        } else if (n < 24 && image[slot]) {
            Ask a = {tag, rnd(3000), 0};
            const int j = psx_mod_replay_submit(slot, &a, sizeof a, tag);
            if (j >= 0) { q[n].job = j; q[n].slot = slot; q[n].sure = 1; q[n].tag = tag++; q[n++].image = image[slot]; }
        }
        for (int i = 0; i < n;) {
            const int st = psx_mod_replay_job_state(q[i].job, NULL);
            if (st == RW_DONE) {
                const uint32_t *w = job_out((uint32_t)q[i].job), words = s_sh->jobs[q[i].job].out_words;
                int bad = words < 4u || w[0] != q[i].tag || (q[i].sure && (w[1] != (uint8_t)q[i].image || w[2] != q[i].image));
                for (uint32_t k = 4; k < words; k++) bad |= w[k] != q[i].tag;
                if (bad) wrong++; else good++;
            } else if (st != RW_FAILED && st != RW_FREE && rnd(50)) { i++; continue; }   /* now and then released early */
            psx_mod_replay_release(q[i].job);
            q[i] = q[--n];
        }
    }
    while (n) psx_mod_replay_release(q[--n].job);
    printf("     %ld jobs, %ld wrong, %d late writes\n", good, wrong, atomic_load(&late_writes));
    check(good > 100 && !wrong, "every finished job is the one that was asked for");
    check(atomic_load(&late_writes) == 0, "a worker writes nothing to a slot it gave back");
}
static int finishes(int tries) {   /* does a job still get drawn? */
    while (tries-- > 0) {
        psx_mod_replay_publish(0, &cpu);
        const int j = submit(7, 10, 0);
        if (j < 0) { SDL_Delay(10); continue; }
        int st = -1;
        for (int i = 0; i < 300 && (st = psx_mod_replay_job_state(j, NULL)) != RW_DONE && st != RW_FAILED; i++) { SDL_Delay(1); psx_mod_replay_publish(1, &cpu); }
        psx_mod_replay_release(j);
        if (st == RW_DONE) return 1;
    }
    return 0;
}
int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    if (psx_mod_replay_workers_start(3, draw) != 3) { puts("FAIL no workers"); return 1; }
    ownership(1500);
    check(finishes(50), "redraws go on after it");

    /* A long session: 64 ended before, now all three end, and nothing refreshes them. */
    s_deaths = 64;
    for (int i = 0; i < 3; i++) {
        const int k = submit(1, 0, 1);
        for (int ms = 0; k >= 0 && ms < 1000 && psx_mod_replay_job_state(k, NULL) != RW_FAILED; ms++) SDL_Delay(1);
        SDL_Delay(5);
        if (k >= 0) psx_mod_replay_release(k);
    }
    printf("     %llu workers ended\n", (unsigned long long)s_deaths);
    int again = 0;
    for (int ms = 0; ms < 3000 && !(again = psx_mod_replay_workers_active() == 3 && s_deaths >= 67); ms += 10) { SDL_Delay(10); psx_mod_replay_publish(0, &cpu); }
    check(again && finishes(50), "all workers are back after 67 ended");
    for (int i = 0; i < 6; i++) { const int j = submit(1, 0, 1); if (j >= 0) { SDL_Delay(5); psx_mod_replay_release(j); } }
    psx_mod_replay_publish(0, &cpu);
    int living = 0; for (size_t i = 0; i < sizeof s_thr / sizeof s_thr[0]; i++) living += s_thr[i].handle && !atomic_load(&s_thr[i].gone);
    check(psx_mod_replay_workers_active() <= living, "the active count is the living workers");

    const int j = submit(2, 0, 2);
    const uint64_t t0 = ticks_us(ticks());
    /* 4 s to be given up, at most 2 s until the replacement starts. */
    while (ticks_us(ticks()) - t0 < 9000000u && !(s_lost && psx_mod_replay_workers_active() == 3)) { psx_mod_replay_publish(1, &cpu); SDL_Delay(20); }
    check(atomic_load(&stuck) == 1 && psx_mod_replay_job_state(j, NULL) == RW_FAILED, "a stuck job fails");
    check(psx_mod_replay_workers_active() == 3 && finishes(50), "a stuck worker is replaced");
    submit(3, 0, 2);
    while (atomic_load(&stuck) < 2) SDL_Delay(1);
    printf("%s", fails ? "FAILED\n" : ""); fflush(stdout);
    const uint64_t q0 = ticks_us(ticks());
    render_worker_shutdown();
    check(ticks_us(ticks()) - q0 < 3000000u, "quitting with stuck workers takes under 3 s");
    fflush(stdout);
    _Exit(fails != 0);
}
