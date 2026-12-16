#ifndef ARENA_H
#define ARENA_H
#include <stddef.h>
/* Static bump allocator. Nothing in the game calls malloc/free after hal_init(). */
#ifndef ARENA_BYTES
#  ifdef PROFILE_DSI
#    define ARENA_BYTES (1536u * 1024u)   /* safe for stock 4 MB NDS mode; raise to 11 MB only once DSi/TWL mode is confirmed */
#  else
#    define ARENA_BYTES (32u * 1024u * 1024u)
#  endif
#endif
void   arena_reset(void);
void  *arena_alloc(size_t bytes, size_t align);   /* zeroed; NULL when exhausted */
size_t arena_used(void);
size_t arena_capacity(void);
#endif
