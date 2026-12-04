#ifndef OVERDUB_TYPES_H
#define OVERDUB_TYPES_H

#include "abi.h"

/* ------------------------------ thread_local ------------------------------ */

#if COMPILER_MSVC
#  define THREAD_LOCAL __declspec(thread)
#elif COMPILER_GCC || COMPILER_CLANG
#  define THREAD_LOCAL __thread
#elif defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
#  define THREAD_LOCAL _Thread_local
#elif defined(__cplusplus) && (__cplusplus >= 201103L)
#  define THREAD_LOCAL thread_local
#else
#  warning "thread_local not supported"
#endif

/* ------------------------------- endianness ------------------------------- */

#if (COMPILER_GCC || COMPILER_CLANG)
#  if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && defined(__ORDER_BIG_ENDIAN__)
#    define ENDIAN_LITTLE (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
#    define ENDIAN_BIG    (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#  else
#    define ENDIAN_LITTLE 0
#    define ENDIAN_BIG    0
#  endif
#elif COMPILER_MSVC
#  define ENDIAN_LITTLE 1
#  define ENDIAN_BIG    0
#else
#  define ENDIAN_LITTLE 0
#  define ENDIAN_BIG    0
#endif

/* ----------------------------- function name ------------------------------ */

/* short, portable name */
#if defined(__cplusplus)
#  define FUNC_NAME __func__
#elif defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199901L)
#  define FUNC_NAME __func__
#elif COMPILER_MSVC
#  define FUNC_NAME __FUNCTION__
#else
#  define FUNC_NAME "(unknown)"
#endif

/* full signature when available */
#if (COMPILER_GCC || COMPILER_CLANG)
#  define FUNC_SIG __PRETTY_FUNCTION__
#elif COMPILER_MSVC
#  define FUNC_SIG __FUNCSIG__
#else
#  define FUNC_SIG FUNC_NAME
#endif

/* -------------------------- debugbreak / assert --------------------------- */

#if COMPILER_MSVC
#  define DEBUGBREAK() __debugbreak()
#elif __has_builtin(__builtin_debugtrap)
#  define DEBUGBREAK() __builtin_debugtrap()
#elif __has_builtin(__builtin_trap)
#  define DEBUGBREAK() __builtin_trap()
#else
#  include <signal.h>
#  define DEBUGBREAK() raise(SIGTRAP)
#endif

MOD_API void
my_assert_msg(const char *expr, const char *file, int line, const char *fmt, ...) ATTR_FORMAT(4, 5);
MOD_API void
my_assert(const char *expr, const char *file, int line);

#if defined BUILD_DEBUG
#  define ASSERT(COND)                        \
    do {                                      \
      if (!(COND)) {                          \
        my_assert(#COND, __FILE__, __LINE__); \
      }                                       \
    } while (0)
#  define MASSERT(COND, ...)                                   \
    do {                                                       \
      if (!(COND)) {                                           \
        my_assert_msg(#COND, __FILE__, __LINE__, __VA_ARGS__); \
      }                                                        \
    } while (0)
#else
#  define ASSERT(COND) \
    do {               \
      (void)(COND);    \
    } while (0)
#  define MASSERT(COND, ...) \
    do {                     \
      (void)(COND);          \
    } while (0)
#endif

/* ---------------------------------- misc ---------------------------------- */

#ifndef ON
#  define ON 1
#endif

#ifndef OFF
#  define OFF 0
#endif

#define AS_BOOL(x) !!(x)
#define FLAG(bit)  (1 << (bit))

#define IN_RANGE(v, min, max) (((v) >= (min)) && ((v) <= (max)))

#define MAX_VAL(a, b) (((a) > (b)) ? (a) : (b))
#define MIN_VAL(a, b) (((a) < (b)) ? (a) : (b))

#define CLAMP(v, min, max)   (((v) > (max)) ? (max) : (((v) < (min)) ? (min) : (v)))
#define CLAMP_TOP(v, max)    MIN_VAL(v, max)
#define CLAMP_BOTTOM(v, min) MAX_VAL(v, min)

#ifndef COUNTOF
#  define COUNTOF(array) (int)(sizeof(array) / sizeof((array)[0]))
#endif

#define BOOL_AS_STR(v) ((v) ? "true" : "false")

/* align specifier for variable declarations */
/* Usage: ALIGNED_VAR(uint8_t buf[1024], 64) = {0}; */
#if COMPILER_MSVC
#  define ALIGNED_VAR(DECL, N) __declspec(align(N)) DECL
#elif (COMPILER_GCC || COMPILER_CLANG)
#  define ALIGNED_VAR(DECL, N) DECL __attribute__((aligned(N)))
#else
#  define ALIGNED_VAR(DECL, N) DECL
#endif

// alignment must be a power-of-two
#define ALIGN_DOWN(size, alignment) ((size) & ~((alignment) - 1))
#define ALIGN_UP(size, alignment)   ALIGN_DOWN(size + alignment - 1, alignment)

#define IS_POW2(v) (((v) & ((v) - 1)) == 0)

#define CAT2(a, b) a##b
#define CAT(a, b)  CAT2(a, b)

#define UNIQUE_NAME(prefix) CAT(prefix, __LINE__)

#define ENSURE_STR_LIT(x) "" x ""

#define KB (1024 * 1ULL)
#define MB (1024 * KB)
#define GB (1024 * MB)
#define TB (1024 * GB)

#define QUEUE_PUSH(f, l, n) \
  ((f) == 0 ? (((f) = (l) = (n)), ((n)->next = 0)) : ((l)->next = (n), (l) = (n), ((n)->next = 0)))
#define QUEUE_PUSH_FRONT(f, l, n) \
  ((f) == 0 ? (((f) = (l) = (n)), ((n)->next = 0)) : ((n)->next = (f)), ((f) = (n)))
#define QUEUE_POP(f, l) \
  ((f) == (l) ? ((f) = 0, (l) = 0) : ((f) = (f)->next))

#define STACK_PUSH(f, n) \
  ((n)->next = (f), (f) = (n))
#define STACK_POP(f) \
  ((f) == 0 ? 0 : ((f) = (f)->next))

/* -------------------------------- helpers --------------------------------- */

void *
mem_zero(void *ptr, uint64_t size);
void *
mem_set(void *ptr, uint8_t val, uint64_t size);
void *
mem_copy(void *dst, void *src, uint64_t size);
void *
mem_move(void *dst, void *src, uint64_t size);

uint64_t
time_now_us(void);
uint32_t
thread_current_id(void);
int32_t
atomic_i32_increment(volatile int32_t *value);
int32_t
atomic_i32_compare_exchange(volatile int32_t *value, int32_t exchange, int32_t comparand);
bool
float_equal(float a, float b, float min_val, float step);

static inline uint64_t
time_snap_up(uint64_t t, uint32_t q)
{
  return (q == 0) ? (t) : (t + q - 1) / (q * q);
}

static inline uint64_t
time_us_to_ms(uint64_t us)
{
  return (us + 999) / 1000;
}

#endif /* OVERDUB_TYPES_H */

