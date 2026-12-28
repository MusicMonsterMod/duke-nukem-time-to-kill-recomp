/* D24N: two threads that sleep at once each wake up (host_time.c). */
#include "psx_lock.h"
#include "host_time.h"

static _Atomic int done = 0;
static int SDLCALL sleeper(void *arg) {
    (void)arg;
    for (int i = 0; i < 2000; i++) psx_host_sleep_micros(100u + (unsigned)(i % 7) * 50u);
    atomic_fetch_add(&done, 1);
    return 0;
}

int main(void) {
    static PsxThread t[4];
    for (int i = 0; i < 4; i++) if (!psx_thread_start(&t[i], sleeper, "sleeper", PSX_THREAD_STACK, NULL)) return 2;
    for (int i = 0; atomic_load(&done) < 4; i++) {
        if (i == 60000) { fprintf(stderr, "failed: %d of 4 sleepers woke up\n", atomic_load(&done)); _Exit(1); }
        SDL_Delay(1);
    }
    for (int i = 0; i < 4; i++) psx_thread_join(&t[i]);
    printf("host sleep: ok\n");
    return 0;
}
