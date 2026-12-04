#ifndef SIGSCAN_H
#define SIGSCAN_H

#include "overdub/types.h"
#include "overdub/allocator.h"
#include "overdub/sigscan.h"

MOD_EXTERN_C_BEGIN

/* executable section walker */
typedef struct sigscan_exec_span_s sigscan_exec_span_t;
struct sigscan_exec_span_s {
  char      name[8];
  uint8_t  *base;
  uint64_t  size;
  uintptr_t rva;
};

MOD_API int
sigscan_build_exec_spans(sigscan_exec_span_t *spans, int max_spans, void *module_base);

MOD_API bool
sigscan_snapshot_exec_spans(sigscan_exec_span_t *spans, int num_spans, allocator_t alloc);

MOD_API sigscan_err_t
sigscan_scan_entry(sigscan_exec_span_t *spans, int num_spans, void *module_base, sigscan_entry_t *entry);

MOD_EXTERN_C_END

#endif /* SIGSCAN_H */

