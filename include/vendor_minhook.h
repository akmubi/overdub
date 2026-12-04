#ifndef VENDOR_MINHOOK_H
#define VENDOR_MINHOOK_H

#include "overdub/types.h"

#if COMPILER_MSVC
#  pragma warning(push, 0)
#elif COMPILER_GCC
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wunused-parameter"
#endif

#include "minhook/include/MinHook.h"

#if COMPILER_MSVC
#  pragma warning(pop)
#elif COMPILER_GCC
#  pragma GCC diagnostic pop
#endif

#endif /* VENDOR_MINHOOK_H */

