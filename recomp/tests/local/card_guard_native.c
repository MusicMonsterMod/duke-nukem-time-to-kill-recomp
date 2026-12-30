/* D24AA: a memory card that is there is never replaced by a blank one. Own
 * files in the folder given; no player's card. */
#include "memcard.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <unistd.h>
#endif
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static char dir[400], path[512];
static long put(const char *text, size_t n) {
    FILE *f = fopen(path, "wb"); size_t k = f ? fwrite(text, 1, n, f) : 0;
    if (f) fclose(f);
    return (long)k;
}
static long size_now(void) { struct stat st; return stat(path, &st) ? -1 : (long)st.st_size; }

int main(int argc, char **argv) {
    static const MemcardSlotConfig only[2] = {{NULL, 1}, {NULL, 0}};
    uint8_t in[MEMCARD_SECTOR_SIZE], out[MEMCARD_SECTOR_SIZE];
    snprintf(dir, sizeof dir, "%s", argc > 1 ? argv[1] : ".");
    snprintf(path, sizeof path, "%s/card1.mcd", dir);
    remove(path);
    memcard_init_slots(dir, only);                       /* none there: a new one */
    CHECK(memcard_is_present(0) && !memcard_unreadable(0) && size_now() == MEMCARD_SIZE);
    memset(in, 0x5a, sizeof in);
    CHECK(memcard_write_sector(0, 70, in) == 0);
    memcard_flush(0);
    memcard_init_slots(dir, only);                       /* what was written is there */
    CHECK(memcard_read_sector(0, 70, out) == 0 && !memcmp(in, out, sizeof in));
    char part[540]; snprintf(part, sizeof part, "%s.part", path);
    struct stat st; CHECK(stat(part, &st) != 0);
    CHECK(put("short", 5) == 5);                         /* cut off: left as it is */
    memcard_init_slots(dir, only);
    memcard_flush_all();
    CHECK(!memcard_is_present(0) && memcard_unreadable(0) && size_now() == 5);
#ifndef _WIN32
    if (geteuid() != 0) {                                /* writable, not readable */
        CHECK(put("saves", 5) == 5 && chmod(path, 0200) == 0);
        memcard_init_slots(dir, only);
        memcard_flush_all();
        CHECK(!memcard_is_present(0) && memcard_unreadable(0) && size_now() == 5);
    }
#endif
    remove(path);
    puts("PASS: a memory card that is there is never replaced by a blank one");
    return 0;
}
