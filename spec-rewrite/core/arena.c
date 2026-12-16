#include "arena.h"
#include <string.h>
static unsigned char g_mem[ARENA_BYTES] __attribute__((aligned(16)));
static size_t g_used;
void arena_reset(void) { g_used = 0; }
void *arena_alloc(size_t bytes, size_t align) {
    if (align < 4) align = 4;
    size_t at = (g_used + align - 1) & ~(align - 1);
    if (at + bytes > ARENA_BYTES) return NULL;
    g_used = at + bytes;
    memset(g_mem + at, 0, bytes);
    return g_mem + at;
}
size_t arena_used(void) { return g_used; }
size_t arena_capacity(void) { return ARENA_BYTES; }
