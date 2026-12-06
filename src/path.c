#include "overdub/types.h"
#include "overdub/path.h"
#include "overdub/arena.h"

#include <windows.h>

str_t
path_base(str_t path)
{
  uint64_t last_slash_idx = 0;
  if (str_rfind(path, STR_LIT("/"), STR_CMP_IGNORE_SLASHES, &last_slash_idx)) {
    path = str_slice(path, last_slash_idx + 1, path.len);
  }
  return path;
}

str_t
path_dir(str_t path)
{
  uint64_t last_slash_idx = 0;
  str_rfind(path, STR_LIT("/"), STR_CMP_IGNORE_SLASHES, &last_slash_idx);
  return str_slice(path, 0, last_slash_idx);
}

str_t
path_get_ext(str_t path)
{
  uint64_t dot_idx = 0;

  path = path_base(path);
  if (str_rfind(path, STR_LIT("."), 0, &dot_idx)) {
    path = str_slice(path, dot_idx + 1, path.len);
  } else {
    path = STR_NULL;
  }
  return path;
}

str_t
path_trim_ext(str_t path)
{
  uint64_t idx = 0;
  if (str_rfind_any(path, STR_LIT("./"), STR_CMP_IGNORE_SLASHES, &idx) && path.data[idx] == '.') {
    path = str_slice(path, 0, idx);
  }
  return path;
}

static bool
path_is_sep(uint8_t c)
{
  return c == '/' || c == '\\';
}

str_t
path_replace_slashes_inplace(str_t path, char ch)
{
  for (uint64_t i = 0; i < path.len; ++i) {
    if (path_is_sep(path.data[i])) {
      path.data[i] = ch;
    }
  }
  return path;
}

static str_t
path_trim_trailing_seps(str_t path)
{
  while (path.len > 0) {
    uint8_t c = path.data[path.len - 1];
    if (!path_is_sep(c)) {
      break;
    }

    /* keep "/" intact */
    if (path.len == 1) {
      break;
    }

    /* keep "C:/" intact */
    if (path.len == 3 &&
        ascii_is_alpha(path.data[0]) &&
        path.data[1] == ':' &&
        path_is_sep(path.data[2])) {
      break;
    }

    path.len -= 1;
  }

  return path;
}

bool
path_equal(str_t a, str_t b)
{
  a = path_trim_trailing_seps(a);
  b = path_trim_trailing_seps(b);
  return str_equal(a, b, STR_CMP_IGNORE_CASE|STR_CMP_IGNORE_SLASHES);
}

bool
path_has_prefix(str_t path, str_t prefix)
{
  path   = path_trim_trailing_seps(path);
  prefix = path_trim_trailing_seps(prefix);

  if (str_is_empty(prefix)) {
    return true;
  }

  if (prefix.len > path.len) {
    return false;
  }

  if (!str_has_prefix(path, prefix, STR_CMP_IGNORE_CASE|STR_CMP_IGNORE_SLASHES)) {
    return false;
  }

  /* exact match */
  if (prefix.len == path.len) {
    return true;
  }

  /* next char must be a separator, otherwise "C:/Game" matches "C:/GameX" */
  return path_is_sep(path.data[prefix.len]);
}

bool
path_make_relative(str_t path, str_t base, str_t *out)
{
  if (out) {
    *out = STR_NULL;
  }

  path = path_trim_trailing_seps(path);
  base = path_trim_trailing_seps(base);

  if (!path_has_prefix(path, base)) {
    return false;
  }

  if (base.len == path.len) {
    if (out) {
      *out = STR_NULL;
    }
    return true;
  }

  uint64_t start = base.len;
  while (start < path.len && path_is_sep(path.data[start])) {
    start += 1;
  }

  if (out) {
    *out = str_slice(path, start, path.len);
  }
  return true;
}

str_t
path_push_relative(allocator_t a, str_t path, str_t base)
{
  str_t rel = STR_NULL;
  if (!path_make_relative(path, base, &rel)) {
    return STR_NULL;
  }

  rel = str_copy(a, rel);
  return path_replace_slashes_inplace(rel, '/');
}

bool
path_is_abs(str_t path)
{
  // /mnt/c/Users/user/AppData
  if (str_has_prefix(path, STR_LIT("/"), STR_CMP_IGNORE_SLASHES)) {
    return true;
  }

  // D:\\Users\\user\\AppData
  if (path.len >= 3 && ascii_is_alpha(path.data[0]) && path.data[1] == ':' && path_is_sep(path.data[2])) {
    return true;
  }

  return false;
}

str_list_t
path_push_parts(allocator_t a, str_t path)
{
  str_t splits[] = {
    STR_LIT("/"),
    STR_LIT("\\"),
  };

  return str_split(a, path, COUNTOF(splits), splits);
}

str_t
path_module_dir(allocator_t a)
{
  wchar_t buf[MAX_PATH + 1] = {0};
  HMODULE h_mod              = NULL;

  GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                     GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                     (LPCWSTR)path_module_dir,
                     &h_mod);

  DWORD len = GetModuleFileNameW(h_mod, buf, COUNTOF(buf));
  if (len == 0 || len >= COUNTOF(buf)) {
    return (str_t){0};
  }

  str16_t full_path16 = str16_make((uint16_t *)buf, (uint64_t)len);
  str_t   full_path   = str_from_str16(a, full_path16);
  return path_dir(full_path);
}

str_t
path_join(allocator_t a, str_t head, str_t tail)
{
  str_t result = {0};
  if (str_is_empty(head)) {
    result = str_copy(a, tail);
  } else if (str_is_empty(tail)) {
    result = str_copy(a, head);
  } else {
    str_t sep = STR_LIT("/");

    if (str_has_suffix(head, sep, STR_CMP_IGNORE_SLASHES)) {
      head = str_slice(head, 0, head.len - 1);
    }

    if (str_has_prefix(tail, sep, STR_CMP_IGNORE_SLASHES)) {
      tail = str_slice(tail, 1, tail.len);
    }

    uint64_t len = head.len + sep.len + tail.len;
    uint8_t *buf = ALLOCATOR_ALLOC_ARRAY(a, uint8_t, len);
    if (buf) {
      mem_copy(buf + 0,                  head.data, head.len);
      mem_copy(buf + head.len,           sep.data,  sep.len);
      mem_copy(buf + head.len + sep.len, tail.data, tail.len);
      result = str_make(buf, len);
    }
  }

  // normalize
  return path_replace_slashes_inplace(result, '/');
}

str_t
path_absolute(allocator_t a, str_t path)
{
  if (str_is_empty(path)) {
    return STR_NULL;
  }

  /* reject embedded null characters */
  for (uint64_t i = 0; i < path.len; ++i) {
    if (path.data[i] == 0) {
      return STR_NULL;
    }
  }

  temp_t  tmp    = temp_begin_conflict(a);
  str_t   result = STR_NULL;
  str16_t input  = str16_from_str(tmp.alloc, path);

  if (input.data) {
    DWORD capacity = GetFullPathNameW(input.data, 0, NULL, NULL);
    if (capacity > 0) {
      wchar_t *buffer = ALLOCATOR_ALLOC_ARRAY(tmp.alloc, wchar_t, capacity);
      if (buffer) {
        DWORD length = GetFullPathNameW(input.data, capacity, buffer, NULL);
        if (length > 0 && length < capacity) {
          result = str_from_str16(a, str16_make((uint16_t *)buffer, length));
          if (result.data) {
            path_replace_slashes_inplace(result, '/');
          }
        }
      }
    }
  }

  temp_end(tmp);
  return result;
}

static uint64_t
path_root_length(str_t path)
{
  if (str_has_prefix(path, STR_LIT("//?/"), STR_CMP_IGNORE_SLASHES) ||
      str_has_prefix(path, STR_LIT("//./"), STR_CMP_IGNORE_SLASHES)) {
    return 0;
  }

  /* drive root: C:/ */
  if (path.len >= 3 && ascii_is_alpha(path.data[0]) && path.data[1] == ':' && path_is_sep(path.data[2])) {
    return 3;
  }

  /* UNC root: //server/share */
  if (path.len >= 2 && path_is_sep(path.data[0]) && path_is_sep(path.data[1])) {
    uint64_t i = 2;

    /* server name */
    while (i < path.len && !path_is_sep(path.data[i])) {
      i += 1;
    }

    if (i == 2 || i == path.len) {
      return 0;
    }

    i += 1;

    uint64_t share_begin = i;

    /* share name */
    while (i < path.len && !path_is_sep(path.data[i])) {
      i += 1;
    }

    if (i == share_begin) {
      return 0;
    }

    return i;
  }

  return 0;
}

str_t
path_parent(allocator_t a, str_t path)
{
  temp_t tmp = temp_begin_conflict(a);

  str_t result   = STR_NULL;
  str_t absolute = path_absolute(tmp.alloc, path);

  if (!str_is_empty(absolute)) {
    uint64_t root = path_root_length(absolute);
    if (root > 0) {
      uint64_t end = absolute.len;

      /* remove trailing separators, except at root */
      while (end > root && path_is_sep(absolute.data[end - 1])) {
        end -= 1;
      }

      if (end > root) {
        /* remove the final path component */
        while (end > root && !path_is_sep(absolute.data[end - 1])) {
          end -= 1;
        }

        /* remove the separator before that component */
        while (end > root && path_is_sep(absolute.data[end - 1])) {
          end -= 1;
        }

        result = str_copy(a, str_slice(absolute, 0, end));
      }
    }
  }

  temp_end(tmp);
  return result;
}
