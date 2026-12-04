#ifndef OVERDUB_NUKLEAR_H
#define OVERDUB_NUKLEAR_H

#include "abi.h"

#if defined(_MSC_VER)
#  pragma warning(push, 0)
#elif defined(__GNUC__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wunused-parameter"
#endif

#ifndef NK_API
#  define NK_API extern MOD_API
#endif

#include "nuklear/include/nuklear.h"

#if defined(_MSC_VER)
#  pragma warning(pop)
#elif defined(__GNUC__)
#  pragma GCC diagnostic pop
#endif

#endif /* OVERDUB_NUKLEAR_H */

