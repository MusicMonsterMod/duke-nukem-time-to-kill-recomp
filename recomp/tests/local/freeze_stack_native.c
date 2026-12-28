/* D24N: the freeze watch takes the stack of a thread that is busy in the heap (Windows).
 * A walk while that thread was suspended waited forever for the heap's lock.
 *     freeze_stack_native [walks] [old]     old: walks while the thread is suspended, as before */
#ifndef _WIN32
int main(void) { return 0; }
#else
#include "freeze_stack_win.h"
#include <stdio.h>
#include <stdlib.h>

static HANDLE busy;
static const NT_TIB *volatile busy_tib;
static volatile LONG rounds, stop, walked, found, deep;

__attribute__((noinline)) static void heap_work(unsigned i) {
    void *p[8];
    for (int k = 0; k < 8; k++) p[k] = HeapAlloc(GetProcessHeap(), 0, 32 + (i * 97 + k * 4111) % 70000);
    for (int k = 0; k < 8; k++) HeapFree(GetProcessHeap(), 0, p[k]);
}
static DWORD WINAPI work(LPVOID arg) {
    (void)arg;
    busy_tib = (const NT_TIB *)NtCurrentTeb();
    for (unsigned i = 0; !stop; i++) { heap_work(i); InterlockedIncrement(&rounds); }
    return 0;
}
/* The walk of freeze_heartbeat.c. */
static void walk(PREAD_PROCESS_MEMORY_ROUTINE64 read, CONTEXT ctx) {
    STACKFRAME64 f;
    union { SYMBOL_INFO si; char room[sizeof(SYMBOL_INFO) + 512]; } sym;
    int depth = 0, mine = 0;
    memset(&f, 0, sizeof f);
    f.AddrPC.Offset = ctx.Rip; f.AddrFrame.Offset = ctx.Rbp; f.AddrStack.Offset = ctx.Rsp;
    f.AddrPC.Mode = f.AddrFrame.Mode = f.AddrStack.Mode = AddrModeFlat;
    for (; depth < 128 && StackWalk64(IMAGE_FILE_MACHINE_AMD64, GetCurrentProcess(), busy, &f, &ctx, read,
                                      SymFunctionTableAccess64, SymGetModuleBase64, NULL) && f.AddrPC.Offset; depth++) {
        DWORD64 off = 0;
        memset(&sym.si, 0, sizeof sym.si);
        sym.si.SizeOfStruct = sizeof(SYMBOL_INFO); sym.si.MaxNameLen = 511;
        SymFromAddr(GetCurrentProcess(), f.AddrPC.Offset, &off, &sym.si);
        const DWORD64 at = (DWORD64)(ULONG_PTR)work;
        if (f.AddrPC.Offset >= at && f.AddrPC.Offset < at + 256) mine = 1;
    }
    if (mine) InterlockedIncrement(&found);
    if (depth > 2) InterlockedIncrement(&deep);
}
static struct { int n, old; } what;
static DWORD WINAPI watch(LPVOID arg) {
    (void)arg;
    for (int i = 0; i < what.n; i++) {
        if (what.old) {
            CONTEXT c; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_FULL;
            SuspendThread(busy);
            if (GetThreadContext(busy, &c)) walk(NULL, c);
            ResumeThread(busy);
        } else if (freeze_stack_take(busy, busy_tib)) walk(freeze_stack_read, s_freeze_stack.ctx);
        InterlockedIncrement(&walked);
        if (!(i & 7)) Sleep(1);
    }
    return 0;
}
int main(int argc, char **argv) {
    what.n = argc > 1 ? atoi(argv[1]) : 2000;
    what.old = argc > 2;
    SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
    if (!SymInitialize(GetCurrentProcess(), NULL, TRUE)) return 2;
    busy = CreateThread(NULL, 0, work, NULL, 0, NULL);
    while (!busy_tib) Sleep(1);
    HANDLE w = CreateThread(NULL, 0, watch, NULL, 0, NULL);
    LONG before = -1; int still = 0;          /* 10 s without one more walk: it hangs */
    while (WaitForSingleObject(w, 1000) == WAIT_TIMEOUT && still < 10) {
        const LONG now = walked; still = now == before ? still + 1 : 0; before = now;
    }
    /* Direct output: in a hang the heap's lock may be held. */
    static char line[200];
    const int hangs = still >= 10;
    const int n = wsprintfA(line, "%s: %ld of %d walks, %ld reached the thread's function, %ld deeper than 2, %ld rounds of the thread\r\n",
                            hangs ? "HANGS" : "finished", walked, what.n, found, deep, rounds);
    DWORD out; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), line, (DWORD)n, &out, NULL);
    TerminateProcess(GetCurrentProcess(), hangs ? 1 : found * 2 < what.n ? 3 : 0);
    return 0;
}
#endif
