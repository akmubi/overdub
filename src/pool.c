#include "overdub/pool.h"
#include "overdub/allocator.h"
#include "overdub/types.h"

#define POOL_MIN_PAYLOAD   (8u)
#define POOL_DEFAULT_CHUNK (4096u)
#define POOL_NO_NEXT       (UINT32_MAX)

struct pool_alloc_s {
  pool_alloc_t *next_free;
  pool_chunk_t *chunk;
  uint32_t      cap;
  uint32_t      size;        // 0 == free
  uint32_t      next_offset; // next physical header, relative to chunk data
};

struct pool_chunk_s {
  pool_chunk_t *next;
  pool_alloc_t *last_alloc;
  uint32_t      used;
  uint32_t      cap;
};

static uint8_t *
pool_chunk_data(pool_chunk_t *chunk)
{
  return (uint8_t *)(chunk + 1);
}

static uint8_t *
pool_alloc_data(pool_alloc_t *block)
{
  return (uint8_t *)(block + 1);
}

static uint32_t
pool_block_offset(pool_alloc_t *block)
{
  return (uint32_t)((uint8_t *)block - pool_chunk_data(block->chunk));
}

static uint64_t
pool_block_end(pool_alloc_t *block)
{
  return (uint64_t)pool_block_offset(block) + sizeof(*block) + block->cap;
}

static pool_alloc_t *
pool_next_block(pool_alloc_t *block)
{
  if (block->next_offset == POOL_NO_NEXT) {
    return NULL;
  }
  return (pool_alloc_t *)(pool_chunk_data(block->chunk) + block->next_offset);
}

static bool
pool_alignment_valid(uint64_t alignment)
{
  return alignment <= UINT32_MAX && (alignment & (alignment - 1)) == 0;
}

static bool
pool_is_aligned(pool_alloc_t *block, uint64_t alignment)
{
  return (uintptr_t)pool_alloc_data(block) % alignment == 0;
}

static pool_chunk_t *
pool_push_chunk(pool_t *pool, uint32_t cap, uint64_t alignment)
{
  uint64_t need = sizeof(pool_alloc_t) + (alignment - 1) + (uint64_t)cap;
  if (need > UINT32_MAX) {
    return NULL;
  }

  if (need < pool->min_chunk_payload) {
    need = pool->min_chunk_payload;
  }

  if (pool->total_chunk_payload > UINT64_MAX - need) {
    return NULL;
  }

  pool_chunk_t *chunk = allocator_alloc(pool->backing, sizeof(*chunk) + need, ALIGNOF(pool_chunk_t));
  if (!chunk) {
    return NULL;
  }

  *chunk = (pool_chunk_t){
    .cap = (uint32_t)need,
  };

  if (pool->last_chunk) {
    pool->last_chunk->next = chunk;
  } else {
    pool->first_chunk = chunk;
  }

  pool->last_chunk           = chunk;
  pool->total_chunk_payload += (uint32_t)need;
  return chunk;
}

static pool_alloc_t *
pool_push_block(pool_chunk_t *chunk, uint32_t cap, uint64_t alignment)
{
  uint64_t available = chunk->cap - chunk->used;
  if (sizeof(pool_alloc_t) > available) {
    return NULL;
  }

  uint8_t   *base = pool_chunk_data(chunk);
  uintptr_t  addr = (uintptr_t)(base + chunk->used + sizeof(pool_alloc_t));
  uint64_t   pad  = (alignment - addr % alignment) % alignment;

  available -= sizeof(pool_alloc_t);
  if (pad > available || cap > available - pad) {
    return NULL;
  }

  uint64_t      offset = (uint64_t)chunk->used + pad;
  pool_alloc_t *block  = (pool_alloc_t *)(base + offset);
  *block = (pool_alloc_t){
    .chunk       = chunk,
    .cap         = cap,
    .next_offset = POOL_NO_NEXT,
  };

  if (chunk->last_alloc) {
    chunk->last_alloc->next_offset = (uint32_t)offset;
  }

  chunk->last_alloc = block;
  chunk->used       = (uint32_t)(offset + sizeof(*block) + cap);
  return block;
}

/* Find enough contiguous space without changing anything on failure.
 * May absorb phrysical free successors and/or unused tail space.
 * Never crosses a chunk boundary. The initial block stays at its address.
 */

static bool
pool_grow_block(pool_t *pool, pool_alloc_t *block, uint32_t need)
{
  pool_chunk_t *chunk       = block->chunk;
  uint64_t      data_offset = (uint64_t)pool_block_offset(block) + sizeof(*block);
  uint64_t      wanted_end  = data_offset + need;

  if (wanted_end > chunk->cap) {
    return false;
  }

  pool_alloc_t *last = block;
  uint64_t      end  = pool_block_end(block);
  while (end < wanted_end) {
    pool_alloc_t *next = pool_next_block(last);
    if (!next) {
      end = wanted_end;
      break;
    }

    if (next->size != 0) {
      return false;
    }

    last = next;
    end  = pool_block_end(last);
  }

  /* remove absorbed blocks from the free list in one traversal */
  uint32_t next_offset = last->next_offset;
  if (last != block) {
    uint32_t first_offset = pool_block_offset(block);
    uint32_t last_offset  = pool_block_offset(last);

    pool_alloc_t **link = &pool->free_list;
    while (*link) {
      pool_alloc_t *node = *link;
      if (node->chunk == chunk && pool_block_offset(node) > first_offset && pool_block_offset(node) <= last_offset) {
        *link = node->next_free;
      } else {
        link = &node->next_free;
      }
    }
  }

  block->next_offset = next_offset;
  block->cap         = (uint32_t)(end - data_offset);
  if (next_offset == POOL_NO_NEXT) {
    chunk->last_alloc = block;
    chunk->used       = (uint32_t)end;
  }
  return true;
}

static pool_alloc_t *
pool_take_free(pool_t *pool, uint32_t cap, uint64_t alignment)
{
  for (pool_alloc_t **link = &pool->free_list; *link; link = &(*link)->next_free) {
    pool_alloc_t *block = *link;
    if (block->cap >= cap && pool_is_aligned(block, alignment)) {
      *link = block->next_free;
      block->next_free = NULL;
      return block;
    }
  }
  return NULL;
}

/* Slow path: try a run of adjacent free blocks, including a free tail.
 * Do this only after ordinary free-list reuse and existing chunk pushes fail.
 */
static pool_alloc_t *
pool_take_free_run(pool_t *pool, uint32_t cap, uint64_t alignment)
{
  for (pool_alloc_t *block = pool->free_list; block; block = block->next_free) {
    if (!pool_is_aligned(block, alignment) || !pool_grow_block(pool, block, cap)) {
      continue;
    }

    /* growth may have removed nodes before this block, so find it again */
    pool_alloc_t **link = &pool->free_list;
    while (*link != block) {
      link = &(*link)->next_free;
    }
    *link = block->next_free;
    block->next_free = NULL;
    return block;
  }
  return NULL;
}

static void *
pool_alloc_bytes(pool_t *pool, uint64_t size, uint64_t alignment)
{
  if (!pool || size == 0 || size > UINT32_MAX || !pool_alignment_valid(alignment)) {
    return NULL;
  }

  if (alignment < ALIGNOF(pool_alloc_t)) {
    alignment = ALIGNOF(pool_alloc_t);
  }

  uint32_t      cap   = MAX_VAL((uint32_t)size, POOL_MIN_PAYLOAD);
  pool_alloc_t *block = pool_take_free(pool, cap, alignment);
  if (!block) {
    for (pool_chunk_t *chunk = pool->current_chunk; chunk; chunk = chunk->next) {
      block = pool_push_block(chunk, cap, alignment);
      if (block) {
        pool->current_chunk = chunk;
        break;
      }
    }
  }

  if (!block) {
    block = pool_take_free_run(pool, cap, alignment);
  }

  if (!block) {
    pool_chunk_t *chunk = pool_push_chunk(pool, cap, alignment);
    if (!chunk) {
      return NULL;
    }
    pool->current_chunk = chunk;

    block = pool_push_block(chunk, cap, alignment);
    if (!block) {
      return NULL;
    }
  }

  block->size       = (uint32_t)size;
  pool->live_bytes += block->cap;
  return pool_alloc_data(block);
}

static void
pool_free_bytes(pool_t *pool, void *memory)
{
  if (!pool || !memory) {
    return;
  }

  pool_alloc_t *block = (pool_alloc_t *)memory - 1;
  if (block->size == 0) {
    return;
  }

  pool->live_bytes -= block->cap;
  block->size       = 0;
  block->next_free  = pool->free_list;
  pool->free_list   = block;
}

static void *
pool_resize_bytes(pool_t *pool, void *memory, uint64_t size, uint64_t alignment)
{
  if (!memory) {
    return pool_alloc_bytes(pool, size, alignment);
  }

  if (size == 0) {
    pool_free_bytes(pool, memory);
    return NULL;
  }

  if (!pool || size > UINT32_MAX || !pool_alignment_valid(alignment)) {
    return NULL;
  }

  if (alignment == 0) {
    alignment = 1;
  }

  pool_alloc_t *block = (pool_alloc_t *)memory - 1;
  if (block->size == 0) {
    return NULL;
  }

  if (pool_is_aligned(block, alignment)) {
    uint32_t old_cap = block->cap;
    if (size <= old_cap || pool_grow_block(pool, block, (uint32_t)size)) {
      block->size       = (uint32_t)size;
      pool->live_bytes += block->cap - old_cap;
      return memory;
    }
  }

  void *result = pool_alloc_bytes(pool, size, alignment);
  if (result) {
    mem_copy(result, memory, (size_t)MIN_VAL(block->size, size));
    pool_free_bytes(pool, memory);
  }
  return result;
}

pool_t
pool_create(allocator_t backing, uint32_t min_chunk_payload)
{
  return (pool_t){
    .backing           = backing,
    .min_chunk_payload = (min_chunk_payload > 0) ? min_chunk_payload : POOL_DEFAULT_CHUNK,
  };
}

void
pool_reset(pool_t *pool)
{
  if (pool) {
    for (pool_chunk_t *chunk = pool->first_chunk; chunk; chunk = chunk->next) {
      chunk->used       = 0;
      chunk->last_alloc = NULL;
    }
    pool->current_chunk = pool->first_chunk;
    pool->free_list     = NULL;
    pool->live_bytes    = 0;
  }
}

static void *MOD_CALL
pool_allocator_proc(allocator_mode_t mode, uint64_t size, uint64_t old_size, void *old_memory, uint64_t alignment, void *data)
{
  (void)old_size;

  pool_t *pool = data;
  switch (mode) {
    case ALLOCATOR_MODE_ALLOCATE:
      return pool_alloc_bytes(pool, size, alignment);
    case ALLOCATOR_MODE_RESIZE:
      return pool_resize_bytes(pool, old_memory, size, alignment);
    case ALLOCATOR_MODE_FREE:
      pool_free_bytes(pool, old_memory);
      return NULL;
    case ALLOCATOR_MODE_RESET:
      pool_reset(pool);
      return pool;
    default:
      return NULL;
  }
}

allocator_t
pool_allocator(pool_t *pool)
{
  allocator_t result = {0};
  if (pool) {
    result.proc = pool_allocator_proc;
    result.data = pool;
  }
  return result;
}

