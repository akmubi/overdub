#ifndef ARENA_H
#define ARENA_H

#include "types.h"
#include "allocator.h"

MOD_EXTERN_C_BEGIN

#define ARENA_PUSH_ARRAY(ARENA, T, N)      (T *)arena_push_aligned((ARENA), (N) * sizeof(T), ALIGNOF(T))
#define ARENA_PUSH_ARRAY_ZERO(ARENA, T, N) (T *)arena_push_zero_aligned((ARENA), (N) * sizeof(T), ALIGNOF(T))
#define ARENA_PUSH(ARENA, T)               ARENA_PUSH_ARRAY(ARENA, T, 1)
#define ARENA_PUSH_ZERO(ARENA, T)          ARENA_PUSH_ARRAY_ZERO(ARENA, T, 1)

typedef int arena_kind_t;
enum {
  ARENA_KIND_STATIC  = 0,
  ARENA_KIND_DYNAMIC = 1,
};

typedef struct arena_s arena_t;
struct arena_s {
  arena_kind_t  kind;
  void         *backing;
  uint64_t      used;
  uint64_t      reserved;
  uint64_t      committed;
  uint64_t      commit_size;
  uint64_t      reserve_size;
};

MOD_API allocator_t
arena_allocator(arena_t *arena);

MOD_API arena_t
arena_new_static(void *buf, uint64_t size);
MOD_API arena_t
arena_new_dynamic(uint64_t reserve_size, uint64_t commit_size);

MOD_API uint64_t
arena_get_used(arena_t *arena);
MOD_API uint64_t
arena_get_reserved(arena_t *arena);
MOD_API uint64_t
arena_get_committed(arena_t *arena);

MOD_API void
arena_set_used(arena_t *arena, uint64_t new_used);
MOD_API void
arena_reset(arena_t *arena);
MOD_API void
arena_destroy(arena_t *arena);

MOD_API void *
arena_push_aligned(arena_t *arena, uint64_t size, uint64_t alignment);
MOD_API void *
arena_push_zero_aligned(arena_t *arena, uint64_t size, uint64_t alignment);

MOD_API void
arena_pop_to(arena_t *arena, uint64_t new_used);
MOD_API void
arena_pop(arena_t *arena, uint64_t size);


typedef struct temp_s temp_t;
struct temp_s {
  allocator_t alloc;
  // arena_t *arena;
  uint64_t pos;
};

MOD_API temp_t
temp_begin(void);
MOD_API temp_t
temp_begin_conflict(allocator_t conflict);
MOD_API void
temp_end(temp_t temp);
MOD_API void
temp_rewind(temp_t temp);

void
temp_reset(void);
void
temp_destroy(void);

MOD_EXTERN_C_END

#endif /* ARENA_H */

