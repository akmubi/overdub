#ifndef OVERDUB_PATH_H
#define OVERDUB_PATH_H

#include "abi.h"
#include "str.h"
#include "allocator.h"

MOD_EXTERN_C_BEGIN

MOD_API str_t
path_base(str_t path);
MOD_API str_t
path_dir(str_t path);
MOD_API str_t
path_get_ext(str_t path);
MOD_API str_t
path_trim_ext(str_t path);
MOD_API str_t
path_replace_slashes_inplace(str_t path, char ch);

MOD_API bool
path_equal(str_t a, str_t b);
MOD_API bool
path_has_prefix(str_t path, str_t prefix);
MOD_API bool
path_make_relative(str_t path, str_t base, str_t *out);
MOD_API str_t
path_push_relative(allocator_t a, str_t path, str_t base);

MOD_API bool
path_is_abs(str_t path);

MOD_API str_list_t
path_push_parts(allocator_t a, str_t path);

MOD_API str_t
path_module_dir(allocator_t a);

MOD_API str_t
path_join(allocator_t a, str_t head, str_t tail);

/* Resolve an absolute, normalized filesystem path. */
MOD_API str_t
path_absolute(allocator_t a, str_t path);
/* Returns an empty string when already at a filesystem root. */
MOD_API str_t
path_parent(allocator_t a, str_t path);

MOD_EXTERN_C_END

#endif /* OVERDUB_PATH_H */

