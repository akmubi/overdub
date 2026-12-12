#ifndef GLOBALS_H
#define GLOBALS_H

#include "overdub/types.h"
#include "overdub/input.h"
#include "overdub/unreal.h"
#include "overdub/pool.h"

#include "input.h"
#include "unreal.h"

#include "actions.h"
#include "costumes.h"
#include "mod_manager.h"
#include "sigscan.h"
#include "ui_console.h"
#include "ui_keybind_capture.h"
#include "ui_manager.h"
#include "ui_mod_manager.h"

typedef struct globals_s globals_t;
struct globals_s {
  arena_t     perm_arena;
  allocator_t perm;
  pool_t      string_pool;

  void    *module;
  bool     engine_inited;
  uint32_t game_thread_id;
  str_t    game_dir;

  sigscan_exec_span_t user_spans[16];
  int                 num_user_spans;
  void               *user_module_base;

  void *io_dispatcher;
  void *pak_file;

  fuobject_array_t    *uobjects;
  fname_pool_t        *name_pool;
  uworld_t           **gworld_ptr; // points to current world
  fnative_func_ptr_t  *natives;
  uobject_vtable_t    *uobject_vtable;
  fmalloc_t          **gmalloc_ptr;

  unreal_common_t     unreal;
  uobject_listener_t *listeners;

  ugameplay_tags_manager_t **gameplay_tags_manager_ptr;
  tmulticast_delegate_t     *on_gameplay_tag_tree_changed;

  fgameplay_tag_t custom_tags[CONFIG_MAX_CUSTOM_GAMEPLAY_TAGS];
  int             num_custom_tags;

  /* window */
  uint64_t hwnd;

  /* input */
  input_key_state_t keys[INPUT_KEY_MAX];
  bool              consumed_down[INPUT_KEY_MAX];
  float             analog_values[INPUT_KEY_MAX];
  float             wheel_delta;

  /* keybind registry */
  actions_t actions;

  /* mod manager */
  mod_manager_t mod_manager;

  costumes_t costumes;

  ui_manager_t ui_manager;

  float    fps;
  uint64_t frame_counter;
};

extern globals_t globals;

#endif /* GLOBALS_H */
