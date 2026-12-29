/* D24W1: the stall log names the part that took the time, tells work from waiting, and counts one time once. */
#include "psx_lock.h"
#include "host_time.h"
#include "stall_log.h"
#include <string.h>
#include <stdlib.h>

static int lines = 0;
static double last_ms = 0, cost_ms = 0;
static char last[1024];
static void reporter(double ms, const char *text) { lines++; last_ms = ms; snprintf(last, sizeof last, "%s", text); }
#define CHECK(ok) do { if (!(ok)) { fprintf(stderr, "failed: %s (line %d): %.0f ms: %s\n", #ok, __LINE__, last_ms, last); exit(1); } } while (0)

static void sleep_in(int part, unsigned ms) {
    const int before = psx_stall_enter(part);
    psx_host_sleep_ms(ms);
    psx_stall_leave(before);
}
static void spin_ms(double ms) {
    const uint64_t from = SDL_GetPerformanceCounter(), f = SDL_GetPerformanceFrequency();
    while ((double)(SDL_GetPerformanceCounter() - from) * 1000.0 / (double)f < ms) { }
}
static double number_after(const char *word) {
    const char *p = strstr(last, word);
    return p ? atof(p + strlen(word)) : -1.0;
}
static int SDLCALL worker(void *arg) {
    (void)arg;
    CHECK(psx_stall_enter(PSX_STALL_DRAW) == -1);   /* another thread's parts are not the game's */
    const uint64_t begun = psx_stall_work_begin("a long piece of work");
    psx_host_sleep_ms(150);
    psx_stall_work_end(begun);
    return 0;
}

int main(void) {
    CHECK(psx_stall_enter(PSX_STALL_DRAW) == -1);   /* off: nothing happens */
    psx_stall_frame();
    psx_stall_enable(reporter);
    /* A short frame says nothing. */
    sleep_in(PSX_STALL_IDLE, 5); psx_stall_frame();
    CHECK(lines == 0);
    /* A wait: the part is named, and the processor did next to nothing. */
    sleep_in(PSX_STALL_DISC, 160); psx_stall_frame();
    CHECK(lines == 1 && last_ms >= 150 && strncmp(last, "reading the disc ", 17) == 0);
    CHECK(number_after("worked on it for ") < 60);
    /* A part inside a part: the inner one's time is not also the outer one's. */
    { const int before = psx_stall_enter(PSX_STALL_DRAW); sleep_in(PSX_STALL_SHADER, 140); psx_stall_leave(before); psx_stall_frame(); }
    CHECK(lines == 2 && strncmp(last, "making shaders ", 15) == 0 && number_after("drawing ") < 60);
    /* Work: the thread's own time says so (15.6 ms steps on Windows). */
    spin_ms(200); psx_stall_frame();
    CHECK(lines == 3 && strncmp(last, "the game's own update ", 22) == 0 && number_after("worked on it for ") > 60);
    /* A load on purpose is not a stall. */
    psx_host_sleep_ms(120); psx_stall_forget(); psx_stall_frame();
    CHECK(lines == 3);
    /* What the other threads did meanwhile. */
    PsxThread t;
    CHECK(psx_thread_start(&t, worker, "worker", PSX_THREAD_STACK, NULL));
    sleep_in(PSX_STALL_LOCK, 220); psx_stall_frame();
    psx_thread_join(&t);
    CHECK(lines == 4 && strstr(last, "a long piece of work"));
    /* The parts of a second, once. */
    char second[300];
    psx_stall_second(second, sizeof second);
    CHECK(strstr(second, "waiting for another thread"));
    psx_stall_second(second, sizeof second);
    CHECK(!strstr(second, "waiting for another thread"));
    /* The price of a bracket. */
    const uint64_t from = SDL_GetPerformanceCounter();
    for (int i = 0; i < 100000; i++) psx_stall_leave(psx_stall_enter(PSX_STALL_DRAW));
    cost_ms = (double)(SDL_GetPerformanceCounter() - from) * 1000.0 / (double)SDL_GetPerformanceFrequency();
    psx_stall_enable(NULL);
    psx_host_sleep_ms(120); psx_stall_frame();
    CHECK(lines == 4);
    printf("stall log: ok (%.0f ns a bracket)\n", cost_ms * 10.0);
    return 0;
}
