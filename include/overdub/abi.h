#ifndef OVERDUB_ABI_H
#define OVERDUB_ABI_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <float.h>
#include <stdarg.h>

#define MOD_CALL __cdecl

#if defined(OVERDUB_BUILD_DLL)
#  define MOD_API __declspec(dllexport)
#elif defined(OVERDUB_STATIC)
#  define MOD_API
#else
#  define MOD_API __declspec(dllimport)
#endif

#define MOD_EXPORT __declspec(dllexport)

#ifdef __cplusplus
# define MOD_EXTERN_C       extern "C"
# define MOD_EXTERN_C_BEGIN extern "C" {
# define MOD_EXTERN_C_END   }
#else
#  define MOD_EXTERN_C
#  define MOD_EXTERN_C_BEGIN
#  define MOD_EXTERN_C_END
#endif

/* -------------------------------- compiler -------------------------------- */

#if defined(_MSC_VER)
#  define COMPILER_MSVC 1
#else
#  define COMPILER_MSVC 0
#endif

#if defined(__clang__)
#  define COMPILER_CLANG 1
#else
#  define COMPILER_CLANG 0
#endif

#if defined(__GNUC__) && !COMPILER_CLANG
#  define COMPILER_GCC 1
#else
#  define COMPILER_GCC 0
#endif

/* -------------------------- feature-test helpers -------------------------- */

#ifndef __has_attribute
#  define __has_attribute(x) 0
#endif

#ifndef __has_builtin
#  define __has_builtin(x) 0
#endif

#ifndef __has_cpp_attribute
#  define __has_cpp_attribute(x) 0
#endif

#ifndef __has_include
#  define __has_include(x) 0
#endif

/* -------------------------------- alignof --------------------------------- */

#if COMPILER_MSVC
#  define ALIGNOF(T) __alignof(T)
#elif COMPILER_GCC || COMPILER_CLANG
#  define ALIGNOF(T) __alignof__(T)
#elif defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
#  define ALIGNOF(T) _Alignof(T)
#elif defined(__cplusplus)
#  define ALIGNOF(T) alignof(T)
#else
#  warning "alignof not supported"
#endif

/* ------------------------------- attributes ------------------------------- */

/* align specifier for variable declarations */
/* Usage: ALIGNED_VAR(uint8_t buf[1024], 64) = {0}; */
#if COMPILER_MSVC
#  define ALIGNED_VAR(DECL, N) __declspec(align(N)) DECL
#elif (COMPILER_GCC || COMPILER_CLANG)
#  define ALIGNED_VAR(DECL, N) DECL __attribute__((aligned(N)))
#else
#  define ALIGNED_VAR(DECL, N) DECL
#endif

/* align specifier for type declarations (struct/union/class) */
/* Usage:  ALIGNED_TYPE(struct, 32) Name { ...members... }; */
#if COMPILER_MSVC
#  define ALIGNED_TYPE(TYPE_KEYWORD, N) __declspec(align(N)) TYPE_KEYWORD
#elif COMPILER_GCC || COMPILER_CLANG
#  define ALIGNED_TYPE(TYPE_KEYWORD, N) TYPE_KEYWORD __attribute__((aligned(N)))
#else
#  define ALIGNED_TYPE(TYPE_KEYWORD, N) TYPE_KEYWORD
#endif

/* packed struct */
/* Usage:  PACKED_STRUCT(Name, { ...members... }); */
#if COMPILER_MSVC
#  define PACKED_STRUCT(NAME, BODY) __pragma(pack(push, 1)) struct NAME BODY __pragma(pack(pop))
#elif COMPILER_GCC || COMPILER_CLANG
#  define PACKED_STRUCT(NAME, BODY) struct __attribute__((packed)) NAME BODY
#else
#  define PACKED_STRUCT(NAME, BODY) struct NAME BODY
#endif

/* format(printf) for checking printf-like functions */
#if (COMPILER_GCC || COMPILER_CLANG) || __has_attribute(format)
/* 1-based indices: fmt starts at 'fmt_index', args at 'vararg_index' */
#  define ATTR_FORMAT(fmt_index, vararg_index) __attribute__((format(printf, fmt_index, vararg_index)))
#else
#  define ATTR_FORMAT(fmt_index, vararg_index)
#endif

/* ----------------------------- static assert ----------------------------- */

#ifndef OVERDUB_NO_STATIC_ASSERT
#  if defined(__cplusplus) && (__cplusplus >= 201103L)
#    define STATIC_ASSERT(COND, MSG) static_assert(COND, MSG)
#  elif COMPILER_MSVC && defined(__cplusplus)
#    define STATIC_ASSERT(COND, MSG) static_assert(COND, MSG)
#  elif defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
#    define STATIC_ASSERT(COND, MSG) _Static_assert(COND, MSG)
#  else
#    define STATIC_ASSERT_JOIN_IMPL(A, B) A##B
#    define STATIC_ASSERT_JOIN(A, B) STATIC_ASSERT_JOIN_IMPL(A, B)
#    define STATIC_ASSERT(COND, MSG) \
     typedef char STATIC_ASSERT_JOIN(static_assert_, __LINE__)[(COND) ? 1 : -1]
#  endif
#else
#  define STATIC_ASSERT(COND, MSG)
#endif

#endif /* OVERDUB_ABI_H */
