/* D24N: the render threads' request queue (render_thread.c) with stand-ins for
 * the renderer and OpenGL: a dropped request leaves its image free to be asked
 * for again, a present waits for an image queued just now but not for one behind
 * another, and a computer that slept does not use up the wait budget. */
#define _GNU_SOURCE   /* as render_thread.c, before the first header */
#include "psx_sdl.h"
static _Atomic uint64_t clock_ahead;      /* added to the performance counter */
static _Atomic int sleep_in;              /* the computer sleeps at the n-th look at the clock */
static uint64_t test_counter(void) {
    if (sleep_in && !--sleep_in) clock_ahead += 180 * SDL_GetPerformanceFrequency();
    return SDL_GetPerformanceCounter() + clock_ahead;
}
static int anything;
static void *thing(void) { return &anything; }
static int make_current(void *w, void *c) { (void)w; (void)c; return 0; }
static void *test_gl(const char *name);
#undef SDL_GL_MakeCurrent
#undef SDL_CreateWindow
#define SDL_GetPerformanceCounter test_counter
#define SDL_GL_MakeCurrent(w, c) make_current(w, c)
#define SDL_CreateWindow(...) ((SDL_Window *)thing())
#define SDL_GL_GetCurrentWindow() ((SDL_Window *)thing())
#define SDL_GL_GetCurrentContext() ((SDL_GLContext)thing())
#define SDL_GL_CreateContext(w) ((SDL_GLContext)thing())
#define SDL_GL_SetAttribute(a, v) ((void)0)
#undef SDL_GL_GetProcAddress
#define SDL_GL_GetProcAddress(n) test_gl(n)
#include "render_thread.c"
/* The stall log (stall_log.c) is not part of this test. */
int psx_stall_enter(int part) { (void)part; return -1; }
void psx_stall_leave(int before) { (void)before; }
uint64_t psx_stall_work_begin(const char *what) { (void)what; return 0; }
void psx_stall_work_end(uint64_t begun) { (void)begun; }

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "failed: %s (line %d)\n", #x, __LINE__); _Exit(1); } } while (0)
#define CAMERA 15                         /* the security camera's image (feed_cache in frame_replay.cpp) */

static void *APIENTRY fence(GLenum a, GLbitfield b) { (void)a; (void)b; return &anything; }
static void APIENTRY wait_sync(void *f, GLbitfield b, GLuint64 t) { (void)f; (void)b; (void)t; }
static void APIENTRY delete_sync(void *f) { (void)f; }
static void APIENTRY flush(void) {}
static void *test_gl(const char *n) {
    return !strcmp(n, "glFenceSync") ? (void *)fence : !strcmp(n, "glWaitSync") ? (void *)wait_sync :
           !strcmp(n, "glDeleteSync") ? (void *)delete_sync : (void *)flush;
}

static _Atomic int held = 0, drawing = 0; /* the drawing waits while held */
static int adopted[RT_CACHE];
static int session(const uint32_t *w, uint32_t n, int cache) {
    (void)w; (void)n; (void)cache;
    drawing = 1; while (held) SDL_Delay(1); drawing = 0;
    return 1;
}
#define INSTANCE(P) \
    void P##_gr_set_backend(GrBackend b) { (void)b; } \
    void P##_gr_set_scale(int s) { (void)s; } \
    void P##_gr_set_texture_filter(int b) { (void)b; } \
    void P##_gpu_init(void) {} \
    int  P##_gl_rt_init_shared(void *w, void *c) { (void)w; (void)c; return 1; } \
    int  P##_gl_rt_load(GlRtSnap *s, int f, int i) { (void)s; (void)f; (void)i; return 1; } \
    int  P##_gl_rt_cache_image(int c, unsigned *t, int *w, int *h) { *t = (unsigned)c + 1; *w = *h = 1; return 1; } \
    int  P##_gl_rt_copy_cache(int a, int b) { (void)a; (void)b; return 1; } \
    int  P##_render_replay_rt_import(const uint8_t *g, uint32_t n, const uint8_t *w) { (void)g; (void)n; (void)w; return 1; } \
    int  P##_render_replay_rt_session(const uint32_t *s, uint32_t n, int c) { return session(s, n, c); } \
    void P##_gl_rt_state_sig(uint32_t o[16]) { (void)o; } \
    void P##_gl_renderer_batch_diag(uint64_t o[8]) { memset(o, 0, 64); }
INSTANCE(rc)
INSTANCE(rc2)
int g_psx_shadow_edges, g_psx_light_budget;
int gr_scale(void) { return 1; }
int gr_texture_filter(void) { return 0; }
void host_profiler_start(void) {}
void psx_host_sleep_micros(unsigned us) { (void)us; SDL_Delay(1); }
uint32_t gpu_rt_ws_bytes(void) { return 4; }
void gpu_rt_ws_export(uint8_t *p) { memset(p, 0, 4); }
uint32_t gpu_snapshot_bytes(void) { return 4; }
void gpu_snapshot_write(uint8_t *p) { memset(p, 0, 4); }
int gl_rt_capture(GlRtSnap *s) { (void)s; return 1; }
int gl_rt_forget_cache(void) { return 0; }
void gl_rt_adopt(int cache, unsigned tex, int w, int h, void *f) { (void)w; (void)h; (void)f; CHECK(tex == (unsigned)cache + 1); adopted[cache]++; }

static const uint32_t stream[4];
static void wait_for(_Atomic int *what) { for (int i = 0; !*what; i++) { CHECK(i < 5000); SDL_Delay(1); } }
static void finish(int cache) {           /* its image arrives */
    for (int i = 0; psx_rt_cache_pending(cache); i++) { CHECK(i < 5000); SDL_Delay(1); }
    psx_rt_poll();
}
static int ask(int job, int cache) { return psx_rt_render(job, stream, 4, 0, cache); }

int main(void) {
    psx_mod_set_render_thread(1);
    CHECK(putenv((char *)"PSX_RENDER_THREADS=1") == 0);   /* one thread: the rest stays in the queue */
    for (int i = 0; psx_rt_enabled() == 0; i++) { CHECK(i < 5000 && s_state >= 0); SDL_Delay(1); }

    for (int camera = 0; camera < 2; camera++) {   /* a full queue, then the camera's request alone */
        const int first = camera ? CAMERA : 1;
        memset(adopted, 0, sizeof adopted);
        psx_rt_publish(0);
        held = 1;
        CHECK(ask(0, 0) == 1); wait_for(&drawing);
        for (int c = first; c < RT_CACHE; c++) CHECK(ask(c, c) == 1);
        CHECK(ask(20, CAMERA) == -1);                   /* it is on its way */
        psx_rt_drop();                                  /* a saved game is loaded */
        for (int c = first; c < RT_CACHE; c++) CHECK(!psx_rt_cache_pending(c) && !psx_rt_job_held(c));
        CHECK(psx_rt_cache_pending(0) && psx_rt_job_held(0));   /* still being drawn */
        CHECK(ask(CAMERA, CAMERA) == 0);                /* no picture of the new state yet */
        psx_rt_publish(0);
        for (int c = first; c < RT_CACHE; c++) CHECK(ask(c, c) == 1);
        held = 0;
        for (int c = 0; c < RT_CACHE; c++) finish(c);
        CHECK(!adopted[0]);                             /* it showed the old state */
        for (int c = first; c < RT_CACHE; c++) CHECK(adopted[c] == 1);
        CHECK(ask(0, 0) == 1); finish(0); CHECK(adopted[0] == 1);
    }

    /* Queued at the very present that shows it: the thread has not woken yet. */
    for (int i = 0; i < 40; i++) {
        psx_rt_publish(0);                          /* or the same image is reused, not drawn */
        clock_ahead += SDL_GetPerformanceFrequency();   /* the wait budget is full */
        SDL_Delay(1);                               /* the thread is asleep */
        CHECK(ask(1, 1) == 1);
        CHECK(psx_rt_wait(1, 1000.0) && !s_wait_skips);
    }
    /* Behind another one it is not waited for. */
    psx_rt_publish(0);
    held = 1;
    CHECK(ask(0, 0) == 1); wait_for(&drawing);
    CHECK(ask(1, 1) == 1);
    CHECK(!psx_rt_wait(1, 4.0) && s_wait_skips == 1);
    held = 0; finish(0); finish(1);
    const uint64_t waits = s_waits;

    /* The computer sleeps three minutes inside a wait. */
    psx_rt_publish(0);                              /* or the same image is reused, not drawn */
    held = 1;
    CHECK(ask(0, 0) == 1); wait_for(&drawing);
    clock_ahead += SDL_GetPerformanceFrequency();
    sleep_in = 3;
    CHECK(!psx_rt_wait(0, 4.0));
    CHECK(clock_ahead && s_waits == waits + 1);
    clock_ahead += SDL_GetPerformanceFrequency();       /* a second later waits are on again */
    CHECK(!psx_rt_wait(0, 4.0));
    CHECK(s_waits == waits + 2);
    held = 0; finish(0);

    psx_rt_shutdown();
    printf("render queue: ok\n");
    return 0;
}
