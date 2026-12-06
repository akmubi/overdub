#ifndef OVERDUB_FILE_H
#define OVERDUB_FILE_H

#include "abi.h"
#include "str.h"
#include "allocator.h"

MOD_EXTERN_C_BEGIN

typedef uint8_t dir_entry_kind_t;
enum {
  DIR_ENTRY_FILE,
  DIR_ENTRY_DIR,
};

typedef struct dir_entry_s dir_entry_t;
struct dir_entry_s {
  str_t            name; // filename only, no path
  str_t            path; // full path
  dir_entry_kind_t kind;
  uint64_t         size; // file size in bytes (0 for dirs)
};

typedef struct dir_entry_list_s dir_entry_list_t;
struct dir_entry_list_s {
  dir_entry_t *items;
  int          count;
};

MOD_API bool
file_exists(str_t path);
MOD_API uint64_t
file_size(str_t path);

MOD_API str_t
file_read_all(str_t path, allocator_t a);
MOD_API bool
file_write(str_t s, str_t path);
MOD_API bool
file_write_lines(str_list_t lines, str_t path);
MOD_API bool
file_copy(str_t dst, str_t src);
MOD_API bool
file_delete(str_t path);

MOD_API bool
dir_exists(str_t path);

/* create a directory (does nothing if it already exists) */
MOD_API bool
dir_create(str_t path);

/* create a directory and all parent directories */
MOD_API bool
dir_create_recursive(str_t path);

/* list the contents of a directory (excludes "." and "..") */
MOD_API dir_entry_list_t
dir_list(str_t path, allocator_t a);

/* list contents matching a wildcard pattern (e.g. "*.dll") */
MOD_API dir_entry_list_t
dir_list_filter(str_t path, str_t pattern, allocator_t a);

/* delete a directory (must be empty) */
MOD_API bool
dir_delete(str_t path);

/* delete a directory and all its contents recursively */
MOD_API bool
dir_delete_recursive(str_t path);

/*
 * Returns zero on success, including an empty directory.
 * Otherwise returns a Win32 error code.
 *
 * The returned entries are owned by the supplied allocator.
 * On failure, out is empty.
 */
MOD_API uint32_t
dir_list_ex(str_t path, allocator_t a, dir_entry_list_t *out);

/*
 * Returns a bitmask of available logical drives.
 * Bit 0 represents A:, bit 25 represents Z:.
 */
MOD_API uint32_t
file_get_logical_drives(void);

typedef uint32_t file_known_folder_t;

enum {
  FILE_KNOWN_FOLDER_HOME,
  FILE_KNOWN_FOLDER_DESKTOP,
  FILE_KNOWN_FOLDER_DOCUMENTS,
  FILE_KNOWN_FOLDER_DOWNLOADS,
  FILE_KNOWN_FOLDER_MUSIC,
  FILE_KNOWN_FOLDER_PICTURES,
  FILE_KNOWN_FOLDER_VIDEOS,
};

MOD_API str_t
file_get_known_folder(allocator_t a, file_known_folder_t folder);

MOD_EXTERN_C_END

#endif /* OVERDUB_FILE_H */

