/* D23BD: large-allocation tracer for a player session (Linux, developer).
 *
 * run.py --trace-allocations builds this into build-local/alloc_trace.so and
 * preloads it into the game. It wraps malloc, calloc, realloc,
 * posix_memalign, aligned_alloc and memalign, so every library in the
 * process (the GL driver included) is seen, and writes one line per event to
 * ALLOC_TRACE_LOG:
 *
 *   t=<CLOCK_MONOTONIC s> tid=<id> name=<thread name> <kind> <bytes> | <return addresses>
 *
 * Events: every block of ALLOC_TRACE_MIN bytes or more (default 4 MiB), and
 * during a burst (more than ALLOC_TRACE_BURST bytes, default 64 MiB,
 * allocated within one second) every block of 64 KiB or more, at most 4000
 * a burst, so a jump made of many mid-sized blocks is caught too. A line
 * "t=... second <bytes>" closes each burst second with its total.
 * /proc/self/maps is copied to ALLOC_TRACE_LOG.maps after an event when the
 * last copy is over 2 s old, so libraries loaded late (the GL driver) are
 * in it. alloc_trace_report.py resolves the addresses.
 *
 * The cost when nothing is logged: one compare and one relaxed atomic add an
 * allocation. Nothing here changes what the game allocates.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <execinfo.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

static void *(*real_malloc)(size_t);
static void *(*real_calloc)(size_t, size_t);
static void *(*real_realloc)(void *, size_t);
static void (*real_free)(void *);
static int (*real_posix_memalign)(void **, size_t, size_t);
static void *(*real_aligned_alloc)(size_t, size_t);
static void *(*real_memalign)(size_t, size_t);

/* dlsym itself may call calloc before the real one is known. */
static _Alignas(16) char boot_pool[1 << 16];
static atomic_size_t boot_used;
static void *boot_alloc(size_t n) {
    const size_t at = atomic_fetch_add(&boot_used, (n + 15) & ~(size_t)15);
    return at + n <= sizeof boot_pool ? boot_pool + at : NULL;
}
static int from_boot(const void *p) { return (const char *)p >= boot_pool && (const char *)p < boot_pool + sizeof boot_pool; }

static size_t min_bytes = (size_t)4 << 20;
static size_t burst_bytes = (size_t)64 << 20;
static const size_t burst_block = (size_t)64 << 10;
static int log_fd = -1;
static char maps_path[512];
static atomic_long second_now;        /* the current second (monotonic) */
static atomic_size_t second_total;    /* bytes allocated in it */
static atomic_int burst_events;       /* events logged in the current burst */
static atomic_long maps_at = -1000;
static __thread int busy;

static double now_s(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + ts.tv_nsec / 1e9;
}
static void say(const char *fmt, ...) {
    char line[1024];
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n > 0 && log_fd >= 0) { ssize_t w = write(log_fd, line, (size_t)(n < (int)sizeof line ? n : (int)sizeof line - 1)); (void)w; }
}
static void copy_maps(long sec) {
    const long last = atomic_load_explicit(&maps_at, memory_order_relaxed);
    if (sec - last < 2 || !atomic_compare_exchange_strong(&maps_at, &(long){last}, sec)) return;
    const int in = open("/proc/self/maps", O_RDONLY);
    const int out = open(maps_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    char b[8192];
    ssize_t r;
    while (in >= 0 && out >= 0 && (r = read(in, b, sizeof b)) > 0) { ssize_t w = write(out, b, (size_t)r); (void)w; }
    if (in >= 0) close(in);
    if (out >= 0) close(out);
}

static void seen(const char *kind, size_t n) {
    if (log_fd < 0 || busy) return;
    /* the second's total, and the burst state */
    const double t = now_s();
    const long sec = (long)t;
    long cur = atomic_load_explicit(&second_now, memory_order_relaxed);
    if (sec != cur && atomic_compare_exchange_strong(&second_now, &cur, sec)) {
        const size_t total = atomic_exchange(&second_total, 0);
        if (total > burst_bytes) { busy = 1; say("t=%ld second %zu\n", cur, total); busy = 0; }
        atomic_store(&burst_events, 0);
    }
    const size_t total = atomic_fetch_add_explicit(&second_total, n, memory_order_relaxed) + n;
    const int in_burst = total > burst_bytes && n >= burst_block;
    if (n < min_bytes && !in_burst) return;
    if (n < min_bytes && atomic_fetch_add(&burst_events, 1) >= 4000) return;
    busy = 1;
    char name[17] = "?";
    prctl(PR_GET_NAME, name, 0, 0, 0);
    void *frames[20];
    const int count = backtrace(frames, 20);
    char line[1024];
    int len = snprintf(line, sizeof line, "t=%.3f tid=%ld name=%s %s %zu |", t, (long)syscall(SYS_gettid), name, kind, n);
    for (int i = 2; i < count && len < (int)sizeof line - 24; i++)   /* skip seen() and the wrapper */
        len += snprintf(line + len, sizeof line - (size_t)len, " %lx", (unsigned long)(uintptr_t)frames[i]);
    if (len < (int)sizeof line - 1) line[len++] = '\n';
    if (log_fd >= 0) { ssize_t w = write(log_fd, line, (size_t)len); (void)w; }
    copy_maps(sec);
    busy = 0;
}

__attribute__((constructor)) static void start(void) {
    real_malloc = dlsym(RTLD_NEXT, "malloc");
    real_calloc = dlsym(RTLD_NEXT, "calloc");
    real_realloc = dlsym(RTLD_NEXT, "realloc");
    real_free = dlsym(RTLD_NEXT, "free");
    real_posix_memalign = dlsym(RTLD_NEXT, "posix_memalign");
    real_aligned_alloc = dlsym(RTLD_NEXT, "aligned_alloc");
    real_memalign = dlsym(RTLD_NEXT, "memalign");
    const char *path = getenv("ALLOC_TRACE_LOG");
    /* Only the game: the launcher and other children inherit LD_PRELOAD. */
    char exe[512] = "";
    const ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n > 0) exe[n] = 0;
    if (!path || !strstr(exe, "Recompiled")) return;
    const char *v;
    if ((v = getenv("ALLOC_TRACE_MIN")) && atol(v) > 0) min_bytes = (size_t)atol(v);
    if ((v = getenv("ALLOC_TRACE_BURST")) && atol(v) > 0) burst_bytes = (size_t)atol(v);
    snprintf(maps_path, sizeof maps_path, "%s.maps", path);
    busy = 1;
    void *warm[2];
    backtrace(warm, 2);   /* loads the unwinder now, not inside an allocation */
    log_fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    say("t=%.3f start pid=%ld min=%zu burst=%zu\n", now_s(), (long)getpid(), min_bytes, burst_bytes);
    busy = 0;
}

void *malloc(size_t n) {
    if (!real_malloc) return boot_alloc(n);
    void *p = real_malloc(n);
    if (p) seen("malloc", n);
    return p;
}
void *calloc(size_t a, size_t b) {
    if (!real_calloc) { void *p = boot_alloc(a * b); if (p) memset(p, 0, a * b); return p; }
    void *p = real_calloc(a, b);
    if (p) seen("calloc", a * b);
    return p;
}
void *realloc(void *q, size_t n) {
    if (from_boot(q)) { void *p = malloc(n); if (p && q) memcpy(p, q, n < sizeof boot_pool ? n : sizeof boot_pool); return p; }
    void *p = real_realloc(q, n);
    if (p) seen("realloc", n);
    return p;
}
void free(void *p) {
    if (!p || from_boot(p)) return;
    real_free(p);
}
int posix_memalign(void **out, size_t align, size_t n) {
    const int r = real_posix_memalign(out, align, n);
    if (!r) seen("memalign", n);
    return r;
}
void *aligned_alloc(size_t align, size_t n) {
    void *p = real_aligned_alloc(align, n);
    if (p) seen("aligned", n);
    return p;
}
void *memalign(size_t align, size_t n) {
    void *p = real_memalign(align, n);
    if (p) seen("memalign", n);
    return p;
}
