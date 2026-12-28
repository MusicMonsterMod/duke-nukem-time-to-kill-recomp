/* D23AW1: a new picture written over the packets of a list the GPU still reads.
 * The real walker on a small ring: broken when the list is left unfinished,
 * whole when it is read to the end first (view_clock.inc, finish_lists). */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "dma_gpu_ll.h"

enum { NODES = 40, WORDS = 9, SIZE = NODES * (WORDS + 1) * 4 };
static uint32_t ram[0x4000];
static unsigned wrong, drawn;
static uint32_t rd(void *o, uint32_t a) { (void)o; return ram[(a & 0xffffu) >> 2]; }
static int begin(void *o, uint32_t a, uint32_t n) { (void)o; (void)a; (void)n; return 1; }
static void emit(void *o, uint32_t a, uint32_t w) { (void)o; (void)a; drawn++; wrong += w != 0x2c000001u; }
static void done(void *o, int limit) { (void)o; wrong += limit; }
static const DMAGPULinkedListOps ops = { NULL, rd, begin, emit, done };

static void picture(uint32_t at, uint32_t word) {
    for (unsigned i = 0; i < NODES; i++, at += (WORDS + 1) * 4) {
        ram[at >> 2] = (uint32_t)WORDS << 24 | (i + 1 < NODES ? at + (WORDS + 1) * 4 : 0xffffffu);
        for (unsigned k = 1; k <= WORDS; k++) ram[(at >> 2) + k] = word;
    }
}
static unsigned run(int finish) {
    DMAGPULinkedList list;
    wrong = drawn = 0;
    memset(ram, 0, sizeof ram);
    picture(0x1000, 0x2c000001u);
    dma_gpu_ll_start(&list, 0x1000, 0x1000);
    for (int i = 0; i < 20; i++) dma_gpu_ll_advance(&list, dma_gpu_ll_cycles_to_event(&list), &ops, NULL);
    if (finish) while (list.active) dma_gpu_ll_advance(&list, dma_gpu_ll_cycles_to_event(&list), &ops, NULL);
    picture(0x1000 + 24, 0x00001f50u);   /* the ring came round, not on the old packets' bounds */
    while (list.active) dma_gpu_ll_advance(&list, dma_gpu_ll_cycles_to_event(&list), &ops, NULL);
    return wrong || drawn != NODES * WORDS;
}
int main(void) {
    const unsigned left = run(0), finished = run(1);
    printf("unfinished list %s, finished list %s\n", left ? "broken" : "whole", finished ? "broken" : "whole");
    return !(left && !finished);
}
