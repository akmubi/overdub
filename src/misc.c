#include "overdub/types.h"
#include "overdub/str.h"
#include "overdub/arena.h"
#include "overdub/path.h"

#include "log.h"

#include <math.h>
#include <windows.h>

#include <dbghelp.h>

#define STACK_TRACE_MAX_FRAMES (64)

static void
debug_stacktrace_push_lines(str_list_t *lines, allocator_t a, uint32_t start_idx, uint32_t end_idx)
{
  static bool initialized = false;

  HANDLE process = GetCurrentProcess();
  if (!initialized) {
    SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);

    if (!SymInitialize(process, NULL, TRUE)) {
      str_list_push_str_fmt(a, lines, "SymInitialize failed (error: %lu)", GetLastError());
      return;
    }
    initialized = true;
  }

  void  *frames[STACK_TRACE_MAX_FRAMES] = {0};
  USHORT frame_count                    = CaptureStackBackTrace(2, STACK_TRACE_MAX_FRAMES, frames, NULL);

  if (end_idx >= frame_count) {
    end_idx = frame_count;
  }

  for (USHORT i = start_idx; i < end_idx; ++i) {
    DWORD64 addr = (DWORD64)(uintptr_t)frames[end_idx - i - 1]; // in reverse

    char            sym_buf[sizeof(SYMBOL_INFO) + MAX_SYM_NAME] = {0};
    SYMBOL_INFO    *sym                                         = (SYMBOL_INFO *)sym_buf;
    DWORD64         sym_disp                                    = 0;
    DWORD           line_disp                                   = 0;
    IMAGEHLP_LINE64 line                                        = {0};

    sym->SizeOfStruct = sizeof(SYMBOL_INFO);
    sym->MaxNameLen   = MAX_SYM_NAME;
    line.SizeOfStruct = sizeof(line);

    if (addr != 0) {
      --addr;
    }

    if (SymFromAddr(process, addr, &sym_disp, sym)) {
      if (SymGetLineFromAddr64(process, addr, &line_disp, &line)) {
        str_t name = path_base(str_from_cstr(line.FileName));
        int   num  = line.LineNumber;

        str_list_push_str_fmt(a, lines, "%012llX %s (%.*s:%d)", (uint64_t)addr, sym->Name, STR_ARG(name), num);
      } else {
        str_list_push_str_fmt(a, lines, "%012llX %s", (uint64_t)addr, sym->Name);
      }
    } else {
      str_list_push_str_fmt(a, lines, "%012llX <unknown>", (uint64_t)addr);
    }
  }
}

void
my_assert_msg(const char *expr, const char *file, int line, const char *fmt, ...)
{
  temp_t tmp = temp_begin();
  {
    str_list_t lines = {0};

    str_list_push_str_fmt(tmp.alloc, &lines, "Expression: %s", expr);
    str_list_push_str_fmt(tmp.alloc, &lines, "File: %s", file);
    str_list_push_str_fmt(tmp.alloc, &lines, "Line: %d", line);

    if (fmt && fmt[0] != '\0') {
      va_list args;
      va_start(args, fmt);
      str_list_push_str(tmp.alloc, &lines, str_vfmt(tmp.alloc, fmt, args));
      va_end(args);
    }

    str_list_push_str(tmp.alloc, &lines, STR_LIT("Stack trace:"));
    debug_stacktrace_push_lines(&lines, tmp.alloc, 0, 10);

    str_t result = str_list_join(tmp.alloc, lines, STR_NULL, STR_LIT("\n"), STR_NULL);

    LOG_ERROR("%.*s", STR_ARG(result));
    MessageBoxA(NULL, (const char *)result.data, "Assertion failed", MB_ICONERROR | MB_ABORTRETRYIGNORE | MB_SETFOREGROUND | MB_TOPMOST);
  }
  temp_end(tmp);
}

void
my_assert(const char *expr, const char *file, int line)
{
  temp_t tmp = temp_begin();
  {
    str_list_t lines = {0};

    str_list_push_str_fmt(tmp.alloc, &lines, "Expression: %s", expr);
    str_list_push_str_fmt(tmp.alloc, &lines, "File: %s", file);
    str_list_push_str_fmt(tmp.alloc, &lines, "Line: %d", line);

    str_list_push_str(tmp.alloc, &lines, STR_LIT("Stack trace:"));
    debug_stacktrace_push_lines(&lines, tmp.alloc, 0, 10);

    str_t result = str_list_join(tmp.alloc, lines, STR_NULL, STR_LIT("\n"), STR_NULL);

    LOG_ERROR("%.*s", STR_ARG(result));
    MessageBoxA(NULL, (const char *)result.data, "Assertion failed", MB_ICONERROR | MB_ABORTRETRYIGNORE | MB_SETFOREGROUND | MB_TOPMOST);
  }
  temp_end(tmp);
}

void *
mem_zero(void *ptr, uint64_t size)
{
#if __has_builtin(__builtin_memset) || COMPILER_GCC || COMPILER_CLANG
  __builtin_memset(ptr, 0, size);
#else
  uint8_t *buf = (uint8_t *)ptr;
  for (uint64_t i = 0; i < size; ++i) {
    buf[i] = 0;
  }
#endif
  return ptr;
}

void *
mem_set(void *ptr, uint8_t val, uint64_t size)
{
#if __has_builtin(__builtin_memset) || COMPILER_GCC || COMPILER_CLANG
  __builtin_memset(ptr, val, size);
#else
  uint8_t *buf = (uint8_t *)ptr;
  for (uint64_t i = 0; i < size; ++i) {
    buf[i] = val;
  }
#endif
  return ptr;
}

void *
mem_copy(void *dst, void *src, uint64_t size)
{
#if __has_builtin(__builtin_memcpy) || COMPILER_GCC || COMPILER_CLANG
  __builtin_memcpy(dst, src, size);
#else
  uint8_t *buf_dst = (uint8_t *)dst;
  uint8_t *buf_src = (uint8_t *)src;
  for (uint64_t i = 0; i < size; ++i) {
    buf_dst[i] = buf_src[i];
  }
#endif
  return dst;
}

void *
mem_move(void *dst, void *src, uint64_t size)
{
  uint8_t *d = (uint8_t *)dst;
  uint8_t *s = (uint8_t *)src;

  if (d == s || size == 0) {
    return dst;
  }

  if (d < s || d >= s + size) {
    /* no overlap or dst is before src - copy forward */
    for (uint64_t i = 0; i < size; ++i) {
      d[i] = s[i];
    }
  } else {
    /* dst overlaps src from behind - copy backward */
    for (uint64_t i = size; i > 0; --i) {
      d[i - 1] = s[i - 1];
    }
  }

  return dst;
}

uint64_t
time_now_us(void)
{
  static LARGE_INTEGER freq = {0};
  LARGE_INTEGER        now;

  if (freq.QuadPart == 0) {
    QueryPerformanceFrequency(&freq);
  }

  QueryPerformanceCounter(&now);
  return (uint64_t)((now.QuadPart * 1000000ull) / freq.QuadPart);
}

uint32_t
thread_current_id(void)
{
  return (uint32_t)GetCurrentThreadId();
}

int32_t
atomic_i32_increment(volatile int32_t *value)
{
  return (int32_t)InterlockedIncrement((volatile LONG *)value);
}

int32_t
atomic_i32_compare_exchange(volatile int32_t *value, int32_t exchange, int32_t comparand)
{
  return (int32_t)InterlockedCompareExchange((volatile LONG *)value, (LONG)exchange, (LONG)comparand);
}

bool
float_equal(float a, float b, float min_v, float step)
{
  if (step <= 0.0f) {
    return fabsf(a - b) <= 0.000001f;
  }

  int ai = (int)floorf(((a - min_v) / step) + 0.5f);
  int bi = (int)floorf(((b - min_v) / step) + 0.5f);

  return ai == bi;
}

