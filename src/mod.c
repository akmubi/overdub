#include "overdub/mod.h"
#include "overdub/str.h"
#include "overdub/unreal.h"

#include "log.h"
#include "globals.h"
#include "input.h"
#include "mod_manager.h"
#include "sigscan.h"

#include <stdarg.h>

mod_version_t
mod_get_abi_version(void)
{
  return MAKE_MOD_VERSION(MOD_ABI_VERSION_MAJOR, MOD_ABI_VERSION_MINOR, MOD_ABI_VERSION_PATCH);
}

mod_version_t
mod_version_make(uint16_t major, uint16_t minor, uint32_t patch)
{
  return MAKE_MOD_VERSION(major, minor, patch);
}

uint16_t
mod_version_major(mod_version_t version)
{
  return MOD_VERSION_MAJOR(version);
}

uint16_t
mod_version_minor(mod_version_t version)
{
  return MOD_VERSION_MINOR(version);
}

uint32_t
mod_version_patch(mod_version_t version)
{
  return MOD_VERSION_PATCH(version);
}

void
mod_log(mod_handle_t mod, log_level_t level, str_t msg)
{
  (void)mod;
  log_emits(level, LOG_SINK_DEFAULT, msg);
}

void
mod_logf(mod_handle_t mod, log_level_t level, const char *fmt, ...)
{
  va_list args;
  va_start(args, fmt);
  mod_logv(mod, level, fmt, args);
  va_end(args);
}

void
mod_logv(mod_handle_t mod, log_level_t level, const char *fmt, va_list args)
{
  (void)mod;
  log_emitv(level, LOG_SINK_DEFAULT, fmt, args);
}

str_t
mod_get_mod_dir(mod_handle_t mod)
{
  return mod_manager_get_mod_dir(&globals.mod_manager, mod);
}

str_t
mod_get_config_path(mod_handle_t mod)
{
  return mod_manager_get_config_path(&globals.mod_manager, mod);
}

str_t
mod_get_manifest_path(mod_handle_t mod)
{
  return mod_manager_get_manifest_path(&globals.mod_manager, mod);
}

mod_cfg_handle_t
mod_get_cfg_by_id(mod_handle_t mod, str_t id)
{
  return mod_cfg_get_by_id(&globals.mod_manager, mod, id);
}

bool
mod_register_cmd(mod_handle_t mod, str_t name, str_t description, mod_cmd_fn_t fn, void *user)
{
  return mod_manager_register_cmd(&globals.mod_manager, mod, name, description, fn, user);
}

uclass_t *
mod_define_class(mod_handle_t mod, str_t name, const unreal_class_def_t *def)
{
  mod_t *owner = mod_handle_resolve(&globals.mod_manager, mod);
  if (!owner) {
    LOG_ERROR("Cannot define Unreal class '%.*s': invalid mod handle", STR_ARG(name));
    return NULL;
  }
  return unreal_reflect_define_class_owned((unreal_reflect_owner_t)mod, owner->manifest.info.id, name, def);
}

struct nk_context *
mod_get_nk_ctx(void)
{
  return globals.ui_manager.ctx;
}

void
mod_get_viewport_size(unsigned int *width, unsigned int *height)
{
  if (width)  *width  = globals.ui_manager.vw;
  if (height) *height = globals.ui_manager.vh;
}

uint64_t
mod_get_frame_counter(void)
{
  return globals.frame_counter;
}

float
mod_get_fps(void)
{
  return globals.fps;
}

bool
mod_cfg_get_bool(mod_cfg_handle_t cfg)
{
  return mod_manager_cfg_get_bool(&globals.mod_manager, cfg);
}

int
mod_cfg_get_int(mod_cfg_handle_t cfg)
{
  return mod_manager_cfg_get_int(&globals.mod_manager, cfg);
}

float
mod_cfg_get_float(mod_cfg_handle_t cfg)
{
  return mod_manager_cfg_get_float(&globals.mod_manager, cfg);
}

int
mod_cfg_get_enum(mod_cfg_handle_t cfg)
{
  return mod_manager_cfg_get_enum(&globals.mod_manager, cfg);
}

uint64_t
mod_cfg_get_string_len(mod_cfg_handle_t cfg)
{
  return mod_manager_cfg_get_string_len(&globals.mod_manager, cfg);
}

uint64_t
mod_cfg_get_string_data(mod_cfg_handle_t cfg, void *buf, uint64_t cap)
{
  return mod_manager_cfg_get_string_data(&globals.mod_manager, cfg, buf, cap);
}

str_t
mod_cfg_get_str(mod_cfg_handle_t cfg, allocator_t alloc)
{
  uint64_t len = mod_cfg_get_string_len(cfg);
  if (len == 0) {
    return STR_NULL;
  }

  uint8_t *data = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, uint8_t, len + 1);
  if (!data) {
    return STR_NULL;
  }

  return str_make(data, mod_cfg_get_string_data(cfg, data, len));
}

keybind_t
mod_cfg_get_keybind(mod_cfg_handle_t cfg)
{
  return mod_manager_cfg_get_keybind(&globals.mod_manager, cfg);
}

mod_color_t
mod_cfg_get_color(mod_cfg_handle_t cfg)
{
  return mod_manager_cfg_get_color(&globals.mod_manager, cfg);
}

void
mod_cfg_set_bool(mod_cfg_handle_t cfg, bool value)
{
  mod_manager_cfg_set_bool(&globals.mod_manager, cfg, value);
}

void
mod_cfg_set_int(mod_cfg_handle_t cfg, int value)
{
  mod_manager_cfg_set_int(&globals.mod_manager, cfg, value);
}

void
mod_cfg_set_float(mod_cfg_handle_t cfg, float value)
{
  mod_manager_cfg_set_float(&globals.mod_manager, cfg, value);
}

void
mod_cfg_set_enum(mod_cfg_handle_t cfg, int value)
{
  mod_manager_cfg_set_enum(&globals.mod_manager, cfg, value);
}

void
mod_cfg_set_string(mod_cfg_handle_t cfg, str_t value)
{
  mod_manager_cfg_set_string(&globals.mod_manager, cfg, value);
}

void
mod_cfg_set_keybind(mod_cfg_handle_t cfg, keybind_t value)
{
  mod_manager_cfg_set_keybind(&globals.mod_manager, cfg, value);
}

void
mod_cfg_set_color(mod_cfg_handle_t cfg, mod_color_t value)
{
  mod_manager_cfg_set_color(&globals.mod_manager, cfg, value);
}

arena_t *
mod_get_perm(mod_handle_t mod)
{
  return mod_get_perm_arena(&globals.mod_manager, mod);
}

arena_t *
mod_arena_create(mod_handle_t mod, uint64_t reserve_size, uint64_t commit_size)
{
  return mod_dll_arena_alloc(&globals.mod_manager, mod, reserve_size, commit_size);
}

void
mod_arena_destroy(mod_handle_t mod, arena_t *arena)
{
  mod_dll_arena_free(&globals.mod_manager, mod, arena);
}

bool
mod_register_uobject_listener(mod_handle_t mod, uobject_listener_kind_t kind, uobject_on_notify_cb_t callback, void *user)
{
  return mod_dll_uobject_listener_register(&globals.mod_manager, mod, kind, callback, user);
}

void
mod_deregister_uobject_listener(mod_handle_t mod, uobject_listener_kind_t kind, uobject_on_notify_cb_t callback, void *user)
{
  mod_dll_uobject_listener_deregister(&globals.mod_manager, mod, kind, callback, user);
}

sigscan_err_t
mod_sigscan(sigscan_entry_t *entry)
{
  if (!entry) {
    return SIG_ERR_NOT_FOUND;
  }
  return sigscan_scan_entry(globals.user_spans, globals.num_user_spans, globals.user_module_base, entry);
}

bool
mod_hook_create(mod_handle_t mod, void *target, void *detour, void **original)
{
  return mod_dll_hook_create(&globals.mod_manager, mod, target, detour, original);
}

bool
mod_hook_enable(mod_handle_t mod, void *target)
{
  return mod_dll_hook_enable(&globals.mod_manager, mod, target);
}

bool
mod_hook_disable(mod_handle_t mod, void *target)
{
  return mod_dll_hook_disable(&globals.mod_manager, mod, target);
}

bool
mod_hook_remove(mod_handle_t mod, void *target)
{
  return mod_dll_hook_remove(&globals.mod_manager, mod, target);
}

bool
mod_register_log_listener(mod_handle_t mod, mod_log_fn_t fn, void *user)
{
  if (!mod_handle_resolve(&globals.mod_manager, mod)) {
    return false;
  }

  return log_listener_add(mod, (log_listener_fn_t)fn, user);
}

void
mod_deregister_log_listener(mod_handle_t mod, mod_log_fn_t fn, void *user)
{
  if (fn) {
    log_listener_remove(mod, (log_listener_fn_t)fn, user);
  }
}

int
mod_list_count(void)
{
  return globals.mod_manager.mod_count;
}

mod_handle_t
mod_list_get(int index)
{
  if (index < 0 || index >= globals.mod_manager.mod_count) {
    return MOD_HANDLE_INVALID;
  }

  return mod_handle_make(&globals.mod_manager.mods[index]);
}

mod_handle_t
mod_find(str_t id)
{
  return mod_manager_find_mod(&globals.mod_manager, id);
}

bool
mod_get_status(mod_handle_t target, mod_status_t *status)
{
  mod_t *m = mod_handle_resolve(&globals.mod_manager, target);
  if (!m || !status) {
    return false;
  }

  *status = (mod_status_t){
    .id         = m->manifest.info.id,
    .name       = m->manifest.info.name,
    .dir        = m->mod_dir,
    .dll_path   = m->manifest.dll.path,
    .dll_state  = mod_dll_state_to_str(m->dll.state),
    .dll_error  = str_make(m->dll.err_msg.msg, MAX_VAL(m->dll.err_msg.len, 0)),
    .enabled    = m->enabled,
    .has_code   = m->has_code,
    .has_lua    = m->has_lua,
    .builtin    = m->dll.is_builtin,
    .dll_active = m->dll.active,
    .lua_active = m->lua.active,
  };
  return true;
}

bool
mod_request_action(mod_handle_t target, mod_action_t action)
{
  return mod_manager_request_action(&globals.mod_manager, target, action);
}

bool
mod_run_cmd(str_t name, str_t args)
{
  return mod_manager_dispatch_command(&globals.mod_manager, name, args);
}

str_t
mod_get_game_dir(void)
{
  return globals.game_dir;
}

void *
mod_get_game_window(void)
{
  return (void *)(uintptr_t)globals.hwnd;
}

