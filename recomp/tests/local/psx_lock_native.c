/* D24N: the SDL locks and threads of the drawing code (psx_lock.h): first use
 * from many threads at once, handing requests over without a lost wakeup, and
 * a join that still waits after SDL_Quit. */
#include "psx_lock.h"
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "failed: %s (line %d)\n", #x, __LINE__); exit(1); } } while (0)
#define THREADS 8
#define ROUNDS 20000
#define REQUESTS 100000

static PsxLock count_mu, go_mu;
static PsxCond go_cv;
static int go = 0, count = 0;
static int SDLCALL counter(void *arg) {
    (void)arg;
    psx_lock(&go_mu);
    while (!go) psx_cond_wait(&go_cv, &go_mu);
    psx_unlock(&go_mu);
    for (int i = 0; i < ROUNDS; i++) { psx_lock(&count_mu); count++; psx_unlock(&count_mu); }
    return 0;
}

/* As the render thread: one lock, a condition for requests, one for results. */
static PsxLock q_mu;
static PsxCond q_cv, done_cv;
static int asked = 0, answered = 0, running = 1;
static int SDLCALL worker(void *arg) {
    (void)arg;
    psx_lock(&q_mu);
    while (running) {
        if (answered == asked) { psx_cond_wait(&q_cv, &q_mu); continue; }
        answered++;
        psx_cond_broadcast(&done_cv);
    }
    psx_unlock(&q_mu);
    return 0;
}

static _Atomic int late = 0;
static int SDLCALL slow(void *arg) { (void)arg; SDL_Delay(200); atomic_store(&late, 1); return 0; }

static PsxThread self;
static _Atomic int went_on = 0;
static int SDLCALL joins_itself(void *arg) { (void)arg; psx_thread_join(&self); atomic_store(&went_on, 1); return 0; }

static int SDLCALL deep(void *arg) {
    volatile char big[6 * 1024 * 1024];
    for (size_t i = 0; i < sizeof big; i += 1024) big[i] = (char)i;
    *(int *)arg = big[4096] == 0;
    return 0;
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    CHECK(SDL_Init(0) == 0);
    static PsxThread t[THREADS];
    for (int i = 0; i < THREADS; i++) CHECK(psx_thread_start(&t[i], counter, "count", PSX_THREAD_STACK, NULL));
    psx_lock(&go_mu); go = 1; psx_cond_broadcast(&go_cv); psx_unlock(&go_mu);
    for (int i = 0; i < THREADS; i++) psx_thread_join(&t[i]);
    CHECK(count == THREADS * ROUNDS);

    static PsxThread w;
    CHECK(psx_thread_start(&w, worker, "work", PSX_THREAD_STACK, NULL));
    for (int i = 1; i <= REQUESTS; i++) {
        psx_lock(&q_mu);
        asked = i;
        psx_cond_broadcast(&q_cv);
        while (answered != i)
            CHECK(SDL_CondWaitTimeout(psx_cond_get(&done_cv), psx_lock_get(&q_mu), 5000) == 0);   /* a lost wakeup */
        psx_unlock(&q_mu);
    }
    psx_lock(&q_mu); running = 0; psx_cond_broadcast(&q_cv); psx_unlock(&q_mu);
    psx_thread_join(&w);
    CHECK(!w.handle);
    psx_thread_join(&w);   /* nothing to wait for */

    CHECK(psx_thread_start(&self, joins_itself, "self", PSX_THREAD_STACK, NULL));
    while (!atomic_load(&went_on)) SDL_Delay(1);
    psx_thread_join(&self);

    static PsxThread d; static int fits = 0;
    CHECK(psx_thread_start(&d, deep, "deep", PSX_THREAD_STACK, &fits));
    psx_thread_join(&d);
    CHECK(fits);

    static PsxThread s;
    CHECK(psx_thread_start(&s, slow, "slow", PSX_THREAD_STACK, NULL));
    SDL_Quit();
    psx_thread_join(&s);
    CHECK(atomic_load(&late));
    printf("psx_lock: ok\n");
    return 0;
}
