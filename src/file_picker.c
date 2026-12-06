#include "overdub/file_picker.h"
#include "overdub/file.h"
#include "overdub/path.h"
#include "overdub/arena.h"
#include "overdub/str.h"

#include <windows.h>
#include <stdlib.h>
#include <limits.h>

static void *
picker_alloc(nk_handle userdata, void *old, nk_size size)
{
  (void)userdata;
  (void)old;

  return size ? HeapAlloc(GetProcessHeap(), 0, (SIZE_T)size) : NULL;
}

static void
picker_free(nk_handle userdata, void *memory)
{
  (void)userdata;

  if (memory) {
    HeapFree(GetProcessHeap(), 0, memory);
  }
}

static int
picker_compare_entries(const void *a, const void *b)
{
  const struct nk_file_picker_entry *left  = a;
  const struct nk_file_picker_entry *right = b;

  if (left->directory != right->directory) {
    return left->directory ? -1 : 1;
  }

  str_t left_name  = str_from_cstr(left->name);
  str_t right_name = str_from_cstr(right->name);

  int result = str_compare(left_name, right_name, STR_CMP_IGNORE_CASE);

  if (!result) {
    result = str_compare(left_name, right_name, 0);
  }

  return result;
}

static int
picker_list(nk_handle userdata, const struct nk_allocator *allocator, const char *directory, struct nk_file_picker_listing *out)
{
  (void)userdata;

  *out = (struct nk_file_picker_listing){0};

  temp_t tmp = temp_begin();

  dir_entry_list_t source = {0};

  uint32_t error = dir_list_ex(str_from_cstr(directory), tmp.alloc, &source);
  if (error || source.count == 0) {
    temp_end(tmp);
    return (int)error;
  }

  uint64_t bytes = (uint64_t)source.count * sizeof(struct nk_file_picker_entry);
  for (int i = 0; i < source.count; ++i) {
    uint64_t strings = source.items[i].name.len + 1 + source.items[i].path.len + 1;
    if (strings > UINT64_MAX - bytes) {
      temp_end(tmp);
      return ERROR_ARITHMETIC_OVERFLOW;
    }

    bytes += strings;
  }

  if ((uint64_t)(nk_size)bytes != bytes) {
    temp_end(tmp);
    return ERROR_ARITHMETIC_OVERFLOW;
  }

  struct nk_file_picker_entry *entries = allocator->alloc(allocator->userdata, NULL, (nk_size)bytes);
  if (!entries) {
    temp_end(tmp);
    return ERROR_NOT_ENOUGH_MEMORY;
  }

  char *strings = (char *)(entries + source.count);
  for (int i = 0; i < source.count; ++i) {
    const dir_entry_t *entry = &source.items[i];

    entries[i].directory = entry->kind == DIR_ENTRY_DIR;
    entries[i].name      = strings;

    mem_copy(strings, entry->name.data, entry->name.len);

    strings[entry->name.len] = 0;
    strings                 += entry->name.len + 1;

    entries[i].path = strings;

    mem_copy(strings, entry->path.data, entry->path.len);

    strings[entry->path.len] = 0;
    strings                 += entry->path.len + 1;
  }

  qsort(entries, source.count, sizeof(*entries), picker_compare_entries);

  out->entries = entries;
  out->count   = source.count;
  out->memory  = entries;

  temp_end(tmp);

  return 0;
}

static int
picker_places(nk_handle userdata, const struct nk_allocator *allocator, struct nk_file_picker_places *out)
{
  (void)userdata;

  *out = (struct nk_file_picker_places){0};

  static const struct {
    const char *name;
    file_known_folder_t folder;
  } known[] = {
    {"Home",      FILE_KNOWN_FOLDER_HOME     },
    {"Desktop",   FILE_KNOWN_FOLDER_DESKTOP  },
    {"Documents", FILE_KNOWN_FOLDER_DOCUMENTS},
    {"Downloads", FILE_KNOWN_FOLDER_DOWNLOADS},
    {"Music",     FILE_KNOWN_FOLDER_MUSIC    },
    {"Pictures",  FILE_KNOWN_FOLDER_PICTURES },
    {"Videos",    FILE_KNOWN_FOLDER_VIDEOS   },
  };

  struct {
    str_t name;
    str_t path;
  } places[COUNTOF(known) + 1 + 26];

  int count = 0;

  temp_t tmp = temp_begin();

  for (int i = 0; i < COUNTOF(known); ++i) {
    str_t path = file_get_known_folder(tmp.alloc, known[i].folder);
    if (!str_is_empty(path) && dir_exists(path)) {
      places[count].name = str_from_cstr(known[i].name);
      places[count].path = path;

      count += 1;
    }
  }

  str_t game_path = path_module_dir(tmp.alloc);
  if (!str_is_empty(game_path) && dir_exists(game_path)) {
    places[count].name = STR_LIT("Game binaries");
    places[count].path = game_path;
    count += 1;
  }

  uint32_t drives = file_get_logical_drives();
  for (int i = 0; i < 26; ++i) {
    if (!(drives & (1u << i))) {
      continue;
    }

    char root[] = {
      (char)('A' + i),
      ':',
      '/',
      0
    };

    str_t path = str_copy(tmp.alloc, str_from_cstr(root));
    if (str_is_empty(path)) {
      continue;
    }

    places[count].name = path;
    places[count].path = path;

    count += 1;
  }

  if (!count) {
    temp_end(tmp);
    return 0;
  }

  uint64_t bytes = (uint64_t)count * sizeof(struct nk_file_picker_place);
  for (int i = 0; i < count; ++i) {
    bytes += places[i].name.len + 1;
    bytes += places[i].path.len + 1;
  }

  struct nk_file_picker_place *entries = allocator->alloc(allocator->userdata, NULL, (nk_size)bytes);
  if (!entries) {
    temp_end(tmp);
    return ERROR_NOT_ENOUGH_MEMORY;
  }

  char *strings = (char *)(entries + count);
  for (int i = 0; i < count; ++i) {
    entries[i].name = strings;

    mem_copy(strings, places[i].name.data, places[i].name.len);

    strings[places[i].name.len] = 0;
    strings                    += places[i].name.len + 1;

    entries[i].path = strings;

    mem_copy(strings, places[i].path.data, places[i].path.len);
    strings[places[i].path.len] = 0;
    strings                    += places[i].path.len + 1;
  }

  out->entries = entries;
  out->count   = count;
  out->memory  = entries;

  temp_end(tmp);

  return 0;
}

static char *
picker_copy_string(const struct nk_allocator *allocator, str_t text)
{
  if (str_is_empty(text)) {
    return NULL;
  }

  if (text.len >= (uint64_t)(nk_size)-1) {
    return NULL;
  }

  char *result = allocator->alloc(allocator->userdata, NULL, (nk_size)text.len + 1);
  if (result) {
    mem_copy(result, text.data, text.len);
    result[text.len] = 0;
  }

  return result;
}

static char *
picker_resolve(nk_handle userdata, const struct nk_allocator *allocator, const char *directory, const char *path)
{
  (void)userdata;

  if (!path || !path[0]) {
    return NULL;
  }

  temp_t tmp = temp_begin();

  str_t input = str_from_cstr(path);

  if (input.len >= 2 && ascii_is_alpha(input.data[0]) && input.data[1] == ':' && !path_is_abs(input)) {
    temp_end(tmp);
    return NULL;
  }

  if (!path_is_abs(input) && directory && directory[0]) {
    input = path_join(tmp.alloc, str_from_cstr(directory), input);
  }

  str_t absolute = path_absolute(tmp.alloc, input);
  char *result   = picker_copy_string(allocator, absolute);

  temp_end(tmp);

  return result;
}

static char *
picker_parent(nk_handle userdata, const struct nk_allocator *allocator, const char *path)
{
  (void)userdata;

  temp_t tmp = temp_begin();

  str_t parent = path_parent(tmp.alloc, str_from_cstr(path));
  char *result = picker_copy_string(allocator, parent);

  temp_end(tmp);

  return result;
}

static nk_bool
picker_exists(nk_handle userdata, const char *path, nk_bool directory)
{
  (void)userdata;

  if (!path || !path[0]) {
    return nk_false;
  }

  return directory ? dir_exists(str_from_cstr(path)) : file_exists(str_from_cstr(path));
}

nk_bool
file_picker_init(struct nk_file_picker *picker)
{
  const struct nk_allocator allocator = {
    .alloc = picker_alloc,
    .free  = picker_free,
  };

  const struct nk_file_picker_fs fs = {
    .list    = picker_list,
    .places  = picker_places,
    .resolve = picker_resolve,
    .parent  = picker_parent,
    .exists  = picker_exists,
  };

  return nk_file_picker_init(picker, &allocator, &fs);
}
