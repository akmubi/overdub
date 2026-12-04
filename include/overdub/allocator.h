#ifndef OVERDUB_ALLOCATOR_H
#define OVERDUB_ALLOCATOR_H

#include "abi.h"

MOD_EXTERN_C_BEGIN

/* Public ABI */

typedef uint32_t allocator_mode_t;
enum {
  ALLOCATOR_MODE_ALLOCATE = 0,
  ALLOCATOR_MODE_RESIZE   = 1,
  ALLOCATOR_MODE_FREE     = 2,
  ALLOCATOR_MODE_RESET    = 3,
};

typedef void *(MOD_CALL *allocator_proc_t)(
  allocator_mode_t mode,
  uint64_t         size,
  uint64_t         old_size,
  void            *old_memory,
  uint64_t         alignment,
  void            *data
);

typedef struct allocator_s allocator_t;
struct allocator_s {
  allocator_proc_t proc;
  void            *data;
};


/* Helpers */

#ifndef OVERDUB_NO_HELPERS

#define ALLOCATOR_ALLOC_ARRAY(A, T, N)      ((T *)allocator_alloc_array((A), sizeof(T), (N), ALIGNOF(T)))
#define ALLOCATOR_ALLOC_ARRAY_ZERO(A, T, N) ((T *)allocator_alloc_array_zero((A), sizeof(T), (N), ALIGNOF(T)))
#define ALLOCATOR_ALLOC(A, T)               ALLOCATOR_ALLOC_ARRAY((A), T, 1)
#define ALLOCATOR_ALLOC_ZERO(A, T)          ALLOCATOR_ALLOC_ARRAY_ZERO((A), T, 1)

MOD_API void *
allocator_alloc(allocator_t a, uint64_t size, uint64_t alignment);
MOD_API void *
allocator_resize(allocator_t a, void *memory, uint64_t old_size, uint64_t new_size, uint64_t alignment);
MOD_API void
allocator_free(allocator_t a, void *memory, uint64_t size, uint64_t alignment);
MOD_API bool
allocator_reset(allocator_t a);

MOD_API void *
allocator_alloc_zero(allocator_t a, uint64_t size, uint64_t alignment);
MOD_API void *
allocator_alloc_array(allocator_t a, uint64_t size, uint64_t count, uint64_t alignment);
MOD_API void *
allocator_alloc_array_zero(allocator_t a, uint64_t size, uint64_t count, uint64_t alignment);

#endif /* OVERDUB_NO_HELPERS */

MOD_EXTERN_C_END

#endif /* OVERDUB_ALLOCATOR_H */

