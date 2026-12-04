#ifndef OVERDUB_POOL_H
#define OVERDUB_POOL_H

#include "abi.h"
#include "allocator.h"

MOD_EXTERN_C_BEGIN

typedef struct pool_alloc_s pool_alloc_t;
typedef struct pool_chunk_s pool_chunk_t;
typedef struct pool_s       pool_t;

struct pool_s {
  allocator_t   backing;
  pool_chunk_t *first_chunk;
  pool_chunk_t *last_chunk;
  pool_chunk_t *current_chunk;
  pool_alloc_t *free_list;
  uint32_t      min_chunk_payload;
  uint32_t      total_chunk_payload;
  uint64_t      live_bytes; /* sum of capacities of live blocks */
};

pool_t
pool_create(allocator_t backing, uint32_t min_chunk_payload);

void
pool_reset(pool_t *pool);

allocator_t
pool_allocator(pool_t *pool);

MOD_EXTERN_C_END

#endif /* OVERDUB_POOL_H */

