#include "overdub/allocator.h"
#include "overdub/types.h"

void *
allocator_alloc(allocator_t a, uint64_t size, uint64_t alignment)
{
  if (!a.proc) {
    return NULL;
  }
  return a.proc(ALLOCATOR_MODE_ALLOCATE, size, 0, NULL, alignment, a.data);
}

void *
allocator_resize(allocator_t a, void *memory, uint64_t old_size, uint64_t new_size, uint64_t alignment)
{
  if (!a.proc) {
    return NULL;
  }
  return a.proc(ALLOCATOR_MODE_RESIZE, new_size, old_size, memory, alignment, a.data);
}

void
allocator_free(allocator_t a, void *memory, uint64_t size, uint64_t alignment)
{
  if (a.proc) {
    (void)a.proc(ALLOCATOR_MODE_FREE, size, 0, memory, alignment, a.data);
  }
}

bool
allocator_reset(allocator_t a)
{
  if (!a.proc) {
    return false;
  }

  return a.proc(ALLOCATOR_MODE_RESET, 0, 0, NULL, 0, a.data) != NULL;
}

void *
allocator_alloc_zero(allocator_t a, uint64_t size, uint64_t alignment)
{
  void *result = allocator_alloc(a, size, alignment);
  if (result) {
    mem_zero(result, size);
  }
  return result;
}

void *
allocator_alloc_array(allocator_t a, uint64_t size, uint64_t count, uint64_t alignment)
{
  if (size != 0 && count > UINT64_MAX / size) {
    return NULL;
  }
  return allocator_alloc(a, size * count, alignment);
}

void *
allocator_alloc_array_zero(allocator_t a, uint64_t size, uint64_t count, uint64_t alignment)
{
  void *result = allocator_alloc_array(a, size, count, alignment);
  if (result) {
    mem_zero(result, size * count);
  }
  return result;
}

