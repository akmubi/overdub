#ifndef OVERDUB_SIGSCAN_H
#define OVERDUB_SIGSCAN_H

#include "abi.h"

MOD_EXTERN_C_BEGIN

typedef uint8_t sig_kind_t;
enum {
  SIG_DIRECT,      // use match address + add
  SIG_RIPREL32_AT, // read disp32 at match+op_off, target = (op+4)+disp32
};

typedef int sigscan_err_t;
enum {
  SIG_ERR_OK                  = 0,
  SIG_ERR_INVALID_PATTERN     = -1,
  SIG_ERR_TARGET_NOT_READABLE = -2,
  SIG_ERR_NOT_FOUND           = -3,
};

MOD_API const char *
sig_err_to_str(sigscan_err_t err);

typedef struct sigscan_entry_s sigscan_entry_t;
struct sigscan_entry_s {
  const char *name;          // for debugging/logging
  const char *pattern;       // signature pattern, e.g. "40 55 56 ..."
  void      **pp;            // write back pointer, e.g. &ProcessEvent
  sig_kind_t  kind;          // entry kind
  uint8_t     op_off;        // offset of the operand inside the matched bytes
  uint8_t     deref;         // 0..2 times *(ptr)
  void       *result_addr;   // resulting address
  uintptr_t   match_rva;     // matched RVA
  uintptr_t   first_rvas[8]; // first RVAs to try
};

#ifndef OVERDUB_NO_HELPERS

#define SIG_ENTRY_DIRECT(PTR, PATTERN, ...) \
  {                                         \
    .name       = #PTR,                     \
    .pattern    = (PATTERN),                \
    .pp         = (void **)&PTR,            \
    .kind       = SIG_DIRECT,               \
    .op_off     = 0,                        \
    .deref      = 0,                        \
    .first_rvas = {__VA_ARGS__},            \
  }

#define SIG_ENTRY_MOV64_PTR(PTR, PATTERN, ...) \
  {                                            \
    .name       = #PTR,                        \
    .pattern    = (PATTERN),                   \
    .pp         = (void **)&PTR,               \
    .kind       = SIG_RIPREL32_AT,             \
    .op_off     = 3,                           \
    .deref      = 1,                           \
    .first_rvas = {__VA_ARGS__},               \
  }

#define SIG_ENTRY_MOV64_ADDR(PTR, PATTERN, ...) \
  {                                             \
    .name       = #PTR,                         \
    .pattern    = (PATTERN),                    \
    .pp         = (void **)&PTR,                \
    .kind       = SIG_RIPREL32_AT,              \
    .op_off     = 3,                            \
    .deref      = 0,                            \
    .first_rvas = {__VA_ARGS__},                \
  }

#define SIG_ENTRY_MOV32_PTR(PTR, PATTERN, ...) \
  {                                            \
    .name       = #PTR,                        \
    .pattern    = (PATTERN),                   \
    .pp         = (void **)&PTR,               \
    .kind       = SIG_RIPREL32_AT,             \
    .op_off     = 2,                           \
    .deref      = 1,                           \
    .first_rvas = {__VA_ARGS__},               \
  }

#define SIG_ENTRY_LEA_ADDR(PTR, PATTERN, ...) \
  {                                           \
    .name       = #PTR,                      \
    .pattern    = (PATTERN),                 \
    .pp         = (void **)&PTR,             \
    .kind       = SIG_RIPREL32_AT,           \
    .op_off     = 3,                         \
    .deref      = 0,                         \
    .first_rvas = {__VA_ARGS__},             \
  }

#define SIG_ENTRY_CALL_ARG(PTR, PATTERN, ...) \
  {                                           \
    .name       = #PTR,                       \
    .pattern    = (PATTERN),                  \
    .pp         = (void **)&PTR,              \
    .kind       = SIG_RIPREL32_AT,            \
    .op_off     = 1,                          \
    .deref      = 0,                          \
    .first_rvas = {__VA_ARGS__},              \
  }

#endif /* OVERDUB_NO_HELPERS */

MOD_EXTERN_C_END

#endif /* OVERDUB_SIGSCAN_H */

