#include "overdub/arena.h"

#include "config.h"
#include "overdub/types.h"

#include <windows.h>

#define TEMP_POOL_SIZE (2)

typedef struct temp_pool_s temp_pool_t;
struct temp_pool_s {
  arena_t arenas[TEMP_POOL_SIZE];
};

static THREAD_LOCAL temp_pool_t g_temp_pool = {0};

static arena_t *
temp_get_arena(allocator_t conflict)
{
  for (int i = 0; i < TEMP_POOL_SIZE; ++i) {
    arena_t    *arena     = &g_temp_pool.arenas[i];
    allocator_t candidate = arena_allocator(arena);

    if (candidate.proc == conflict.proc && candidate.data == conflict.data) {
      continue;
    }

    if (!arena->backing) {
      *arena = arena_new_dynamic(CONFIG_SCRATCH_RESERVE_SIZE, CONFIG_SCRATCH_COMMIT_SIZE);
    }

    if (arena->backing) {
      return arena;
    }
  }
  return NULL;
}

static bool
round_up(uint64_t size, uint64_t multiple, uint64_t *out)
{
  if (multiple > 0) {
    uint64_t rem = size % multiple;
    uint64_t add = rem  ? multiple - rem : 0;
    if (size <= UINT64_MAX - add) {
      *out = size + add;
      return true;
    }
  }
  return false;
}

static uint64_t
mem_page_size(void)
{
  SYSTEM_INFO info;
  GetSystemInfo(&info);
  return info.dwPageSize;
}

static uint64_t
arena_commit_target(arena_t *arena, uint64_t used)
{
  uint64_t target;
  if (!round_up(used, arena->commit_size, &target) || target > arena->reserved) {
    target = arena->reserved;
  }
  return target;
}

static bool
arena_ensure_committed(arena_t *arena, uint64_t need)
{
  if (!arena || !arena->backing || need > arena->reserved) {
    return false;
  }

  if (need <= arena->committed) {
    return true;
  }

  if (arena->kind != ARENA_KIND_DYNAMIC || !arena->commit_size) {
    return false;
  }

  uint64_t target = arena_commit_target(arena, need);
  uint64_t delta  = target - arena->committed;
  if (!VirtualAlloc((uint8_t *)arena->backing + arena->committed, (SIZE_T)delta, MEM_COMMIT, PAGE_READWRITE)) {
    return false;
  }

  arena->committed = target;
  return true;
}

typedef struct arena_alloc_header_s arena_alloc_header_t;
struct arena_alloc_header_s {
  uint64_t prev_used;
};

static bool
arena_allocation_offset(arena_t *arena, void *memory, uint64_t size, uint64_t *out)
{
  if (!arena || !arena->backing || !memory || size == 0) {
    return false;
  }

  uintptr_t base = (uintptr_t)arena->backing;
  uintptr_t ptr  = (uintptr_t)memory;
  if (ptr < base) {
    return false;
  }

  uint64_t offset = (uint64_t)(ptr - base);
  if (offset > arena->used || size > arena->used - offset) {
    return false;
  }

  *out = offset;
  return true;
}

static void *
arena_stack_push(arena_t *arena, uint64_t size, uint64_t alignment)
{
  if (!arena || size == 0) {
    return NULL;
  }

  if (alignment == 0) {
    alignment = 1;
  }

  arena_alloc_header_t header = {
    .prev_used = arena->used,
  };

  if (arena->used > arena->reserved) {
    return NULL;
  }

  uint64_t available = arena->reserved - arena->used;
  if (sizeof(header) > available) {
    return NULL;
  }

  uintptr_t addr = (uintptr_t)arena->backing + arena->used + sizeof(header);
  uint64_t  rem  = addr % alignment;
  uint64_t  pad  = rem ? alignment - rem : 0;

  available -= sizeof(header);
  if (pad > available || size > available - pad) {
    return NULL;
  }

  uint64_t offset = arena->used + sizeof(header) + pad;
  uint64_t end    = offset + size;

  if (!arena_ensure_committed(arena, end)) {
    return NULL;
  }

  uint8_t *memory = (uint8_t *)arena->backing + offset;
  mem_copy(memory - sizeof(header), &header, sizeof(header));

  arena->used = end;
  return memory;
}

static void
arena_stack_pop(arena_t *arena, void *memory, uint64_t size)
{
  uint64_t             offset;
  arena_alloc_header_t header;
  if (arena_allocation_offset(arena, memory, size, &offset) && size == arena->used - offset && offset >= sizeof(header)) {
    mem_copy(&header, (uint8_t *)memory - sizeof(header), sizeof(header));
    if (header.prev_used <= offset - sizeof(header)) {
      arena_set_used(arena, header.prev_used);
    }
  }
}

static void *
arena_resize_allocation(arena_t *arena, void *memory, uint64_t old_size, uint64_t new_size, uint64_t alignment)
{
  if (!memory) {
    return (old_size > 0) ? NULL : arena_stack_push(arena, new_size, alignment);
  }

  if (new_size == 0) {
    arena_stack_pop(arena, memory, old_size);
    return NULL;
  }

  uint64_t offset;
  if (!arena_allocation_offset(arena, memory, old_size, &offset)) {
    return NULL;
  }

  if (!alignment) {
    alignment = 1;
  }

  bool is_last = (old_size == arena->used - offset);
  if ((uintptr_t)memory % alignment == 0) {
    if (new_size <= old_size) {
      if (is_last) {
        arena_set_used(arena, offset + new_size);
      }
      return memory;
    }

    if (is_last) {
      if (new_size > arena->reserved - offset || !arena_ensure_committed(arena, offset + new_size)) {
        return NULL;
      }
      arena->used = offset + new_size;
      return memory;
    }
  }

  void *result = arena_stack_push(arena, new_size, alignment);
  if (result) {
    mem_copy(result, memory, MIN_VAL(old_size, new_size));
  }
  return result;
}

static void * MOD_CALL
arena_allocator_proc(allocator_mode_t mode, uint64_t size, uint64_t old_size, void *old_memory, uint64_t alignment, void *data)
{
  arena_t *arena = (arena_t *)data;
  switch (mode) {
    case ALLOCATOR_MODE_ALLOCATE:
      return arena_stack_push(arena, size, alignment);

    case ALLOCATOR_MODE_FREE:
      arena_stack_pop(arena, old_memory, old_size);
      return NULL;

    case ALLOCATOR_MODE_RESIZE:
      return arena_resize_allocation(arena, old_memory, old_size, size, alignment);

    case ALLOCATOR_MODE_RESET:
      arena_reset(arena);
      return arena;

    default:
        return NULL;
  }
}

allocator_t
arena_allocator(arena_t *arena)
{
  allocator_t result = {0};
  if (arena) {
    result.proc = arena_allocator_proc;
    result.data = arena;
  }
  return result;
}

arena_t
arena_new_static(void *buf, uint64_t size)
{
  arena_t result = {0};
  if (buf && size > 0 && size <= UINTPTR_MAX - (uintptr_t)buf) {
    result.kind         = ARENA_KIND_STATIC;
    result.backing      = buf;
    result.reserved     = size;
    result.committed    = size;
    result.commit_size  = size;
    result.reserve_size = size;
  }
  return result;
}

arena_t
arena_new_dynamic(uint64_t reserve_size, uint64_t commit_size)
{
  arena_t  result    = {0};
  uint64_t page_size = mem_page_size();

  if (!reserve_size || !commit_size ||
      !round_up(reserve_size, page_size, &reserve_size) ||
      !round_up(commit_size, page_size, &commit_size) ||
      reserve_size < commit_size) {
    return result;
  }

  void *ptr = VirtualAlloc(NULL, (SIZE_T)reserve_size, MEM_RESERVE, PAGE_NOACCESS);
  if (ptr) {
    result.kind         = ARENA_KIND_DYNAMIC;
    result.backing      = ptr;
    result.reserved     = reserve_size;
    result.commit_size  = commit_size;
    result.reserve_size = reserve_size;
  }
  return result;
}

uint64_t
arena_get_used(arena_t *arena)
{
  return arena ? arena->used : 0;
}

uint64_t
arena_get_reserved(arena_t *arena)
{
  return arena ? arena->reserved : 0;
}

uint64_t
arena_get_committed(arena_t *arena)
{
  return arena ? arena->committed : 0;
}

void
arena_set_used(arena_t *arena, uint64_t new_used)
{
  if (arena && new_used < arena->used) {
    arena->used = new_used;
  }
}

void
arena_reset(arena_t *arena)
{
  arena_set_used(arena, 0);
}

void
arena_destroy(arena_t *arena)
{
  if (arena && arena->kind == ARENA_KIND_DYNAMIC && arena->backing) {
    if (VirtualFree(arena->backing, 0, MEM_RELEASE)) {
      mem_zero(arena, sizeof(*arena));
    }
  }
}

void *
arena_push_aligned(arena_t *arena, uint64_t size, uint64_t alignment)
{
  return arena_stack_push(arena, size, alignment);
}

void *
arena_push_zero_aligned(arena_t *arena, uint64_t size, uint64_t alignment)
{
  void *result = arena_push_aligned(arena, size, alignment);
  if (result) {
    mem_zero(result, size);
  }
  return result;
}

void
arena_pop_to(arena_t *arena, uint64_t new_used)
{
  if (arena && arena->backing) {
    arena_set_used(arena, new_used);
    if (arena->kind == ARENA_KIND_DYNAMIC && arena->commit_size) {
      uint64_t target = arena_commit_target(arena, arena->used);
      if (target < arena->committed) {
        if (VirtualFree((uint8_t *)arena->backing + target, (SIZE_T)(arena->committed - target), MEM_DECOMMIT)) {
          arena->committed = target;
        }
      }
    }
  }
}

void
arena_pop(arena_t *arena, uint64_t size)
{
  if (arena) {
    arena_pop_to(arena, (size > arena->used) ? 0 : arena->used - size);
  }
}

temp_t
temp_begin(void)
{
  allocator_t conflict = {0};
  return temp_begin_conflict(conflict);
}

temp_t
temp_begin_conflict(allocator_t conflict)
{
  arena_t *arena = temp_get_arena(conflict);
  return (temp_t){
    .alloc = arena_allocator(arena),
    .pos   = arena_get_used(arena),
  };
}

void
temp_end(temp_t temp)
{
  arena_t *arena = (arena_t *)temp.alloc.data;
  if (arena) {
    arena_set_used(arena, temp.pos);
  }
}

void
temp_rewind(temp_t temp)
{
  temp_end(temp);
}

void
temp_reset(void)
{
  for (int i = 0; i < TEMP_POOL_SIZE; ++i) {
    arena_reset(&g_temp_pool.arenas[i]);
  }
}

void
temp_destroy(void)
{
  for (int i = 0; i < TEMP_POOL_SIZE; ++i) {
    arena_destroy(&g_temp_pool.arenas[i]);
  }
}

