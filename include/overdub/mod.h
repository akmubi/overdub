#ifndef OVERDUB_MOD_H
#define OVERDUB_MOD_H

#include "abi.h"
#include "allocator.h"
#include "str.h"
#include "input.h"
#include "unreal.h"
#include "sigscan.h"

#ifndef OVERDUB_NO_HELPERS
#include "types.h"
#include "arena.h"
#endif

MOD_EXTERN_C_BEGIN

/* Public ABI */

#define MOD_ABI_VERSION_EXPORT      "mod_abi_version"
#define MOD_ABI_VERSION_DATA_EXPORT "mod_abi_version_data"
#define MOD_ENTRY_EXPORT            "mod_entry"

typedef uint64_t mod_handle_t;
typedef uint64_t mod_cfg_handle_t;

#define MOD_HANDLE_INVALID     ((mod_handle_t)0)
#define MOD_CFG_HANDLE_INVALID ((mod_cfg_handle_t)0)

typedef uint64_t mod_version_t;

enum {
  MOD_ABI_VERSION_MAJOR = 4,
  MOD_ABI_VERSION_MINOR = 0,
  MOD_ABI_VERSION_PATCH = 0,
};

MOD_API mod_version_t
mod_get_abi_version(void);
MOD_API mod_version_t
mod_version_make(uint16_t major, uint16_t minor, uint32_t patch);
MOD_API uint16_t
mod_version_major(mod_version_t version);
MOD_API uint16_t
mod_version_minor(mod_version_t version);
MOD_API uint32_t
mod_version_patch(mod_version_t version);

typedef struct mod_color_s mod_color_t;
struct mod_color_s {
  uint8_t r, g, b, a;
};

typedef unsigned int log_level_t;
enum {
  MOD_LOG_LEVEL_DEBUG = 0,
  MOD_LOG_LEVEL_INFO  = 1,
  MOD_LOG_LEVEL_WARN  = 2,
  MOD_LOG_LEVEL_ERROR = 3,
};

MOD_API void
mod_log(mod_handle_t mod, log_level_t level, str_t msg);

struct nk_context;

typedef void (MOD_CALL *mod_tick_fn_t) (mod_handle_t mod, float delta);
typedef bool (MOD_CALL *mod_input_fn_t)(mod_handle_t mod, input_event_t *ev);

typedef bool (MOD_CALL *mod_pe_pre_fn_t) (mod_handle_t mod, uobject_t *obj, ufunc_t *func, void *params);
typedef void (MOD_CALL *mod_pe_post_fn_t)(mod_handle_t mod, uobject_t *obj, ufunc_t *func, void *params, bool consumed);

typedef bool (MOD_CALL *mod_func_invoke_pre_fn_t) (mod_handle_t mod, ufunc_t *func, uobject_t *obj, fframe_t *stack, void *result);
typedef void (MOD_CALL *mod_func_invoke_post_fn_t)(mod_handle_t mod, ufunc_t *func, uobject_t *obj, fframe_t *stack, void *result, bool consumed);

typedef void (MOD_CALL *mod_draw_panel_fn_t) (mod_handle_t mod, struct nk_context *ctx);
typedef void (MOD_CALL *mod_draw_config_fn_t)(mod_handle_t mod, struct nk_context *ctx);

typedef void (MOD_CALL *mod_log_fn_t)(mod_handle_t mod, log_level_t level, uint64_t frame, str_t text, void *user);

typedef uint32_t mod_action_t;
enum {
  MOD_ACTION_RELOAD,
  MOD_ACTION_RESTART,
  MOD_ACTION_START,
  MOD_ACTION_STOP,
  MOD_ACTION_LOAD,
  MOD_ACTION_UNLOAD,
  MOD_ACTION_LUA_START,
  MOD_ACTION_LUA_STOP,
  MOD_ACTION_ENABLE,
  MOD_ACTION_DISABLE,
  MOD_ACTION_MAX,
};

/* the strings are valid until the mod changes */
typedef struct mod_status_s mod_status_t;
struct mod_status_s {
  str_t id;
  str_t name;
  str_t dir;
  str_t dll_path;
  str_t dll_state;
  str_t dll_error;
  bool  enabled;
  bool  has_code;
  bool  has_lua;
  bool  builtin;
  bool  dll_active;
  bool  lua_active;
};

typedef bool (MOD_CALL *mod_init_fn_t)  (mod_handle_t mod);
typedef void (MOD_CALL *mod_deinit_fn_t)(mod_handle_t mod);
typedef void (MOD_CALL *mod_cmd_fn_t)   (mod_handle_t mod, str_t name, str_t args, void *user);

typedef struct mod_api_s mod_api_t;
struct mod_api_s {
  uint32_t                  struct_size;
  mod_init_fn_t             init;
  mod_deinit_fn_t           deinit;
  mod_tick_fn_t             tick;
  mod_input_fn_t            input;
  mod_pe_pre_fn_t           pe_pre;
  mod_pe_post_fn_t          pe_post;
  mod_func_invoke_pre_fn_t  func_invoke_pre;
  mod_func_invoke_post_fn_t func_invoke_post;
  mod_draw_panel_fn_t       draw_panel;
  mod_draw_config_fn_t      draw_config;
};

/* Mod identity and mod-owned registrations */
MOD_API str_t            mod_get_mod_dir      (mod_handle_t mod);
MOD_API str_t            mod_get_config_path  (mod_handle_t mod);
MOD_API str_t            mod_get_manifest_path(mod_handle_t mod);
MOD_API mod_cfg_handle_t mod_get_cfg_by_id    (mod_handle_t mod, str_t id);
MOD_API bool             mod_register_cmd     (mod_handle_t mod, str_t name, str_t description, mod_cmd_fn_t fn, void *user);
MOD_API uclass_t        *mod_define_class     (mod_handle_t mod, str_t name, const unreal_class_def_t *def);

/* UI and timing */
MOD_API struct nk_context *mod_get_nk_ctx       (void);
MOD_API void               mod_get_viewport_size(unsigned int *width, unsigned int *height);
MOD_API uint64_t           mod_get_frame_counter(void);
MOD_API float              mod_get_fps          (void);

/* Manifest-backed configuration */
MOD_API bool        mod_cfg_get_bool       (mod_cfg_handle_t cfg);
MOD_API int         mod_cfg_get_int        (mod_cfg_handle_t cfg);
MOD_API float       mod_cfg_get_float      (mod_cfg_handle_t cfg);
MOD_API int         mod_cfg_get_enum       (mod_cfg_handle_t cfg);
MOD_API uint64_t    mod_cfg_get_string_len (mod_cfg_handle_t cfg);
MOD_API uint64_t    mod_cfg_get_string_data(mod_cfg_handle_t cfg, void *buf, uint64_t cap);
MOD_API str_t       mod_cfg_get_str        (mod_cfg_handle_t cfg, allocator_t alloc);
MOD_API keybind_t   mod_cfg_get_keybind    (mod_cfg_handle_t cfg);
MOD_API mod_color_t mod_cfg_get_color      (mod_cfg_handle_t cfg);
MOD_API void        mod_cfg_set_bool       (mod_cfg_handle_t cfg, bool value);
MOD_API void        mod_cfg_set_int        (mod_cfg_handle_t cfg, int value);
MOD_API void        mod_cfg_set_float      (mod_cfg_handle_t cfg, float value);
MOD_API void        mod_cfg_set_enum       (mod_cfg_handle_t cfg, int value);
MOD_API void        mod_cfg_set_string     (mod_cfg_handle_t cfg, str_t value);
MOD_API void        mod_cfg_set_keybind    (mod_cfg_handle_t cfg, keybind_t value);
MOD_API void        mod_cfg_set_color      (mod_cfg_handle_t cfg, mod_color_t value);

/* Manager-owned arenas */
MOD_API arena_t *mod_get_perm     (mod_handle_t mod);
MOD_API arena_t *mod_arena_create (mod_handle_t mod, uint64_t reserve_size, uint64_t commit_size);
MOD_API void     mod_arena_destroy(mod_handle_t mod, arena_t *arena);

/* Manager-owned engine listeners and native hooks */
MOD_API bool          mod_register_uobject_listener  (mod_handle_t mod, uobject_listener_kind_t kind, uobject_on_notify_cb_t callback, void *user);
MOD_API void          mod_deregister_uobject_listener(mod_handle_t mod, uobject_listener_kind_t kind, uobject_on_notify_cb_t callback, void *user);
MOD_API sigscan_err_t mod_sigscan                    (sigscan_entry_t *entry);
MOD_API bool          mod_hook_create                (mod_handle_t mod, void *target, void *detour, void **original);
MOD_API bool          mod_hook_enable                (mod_handle_t mod, void *target);
MOD_API bool          mod_hook_disable               (mod_handle_t mod, void *target);
MOD_API bool          mod_hook_remove                (mod_handle_t mod, void *target);

/* Called on the thread that logs; the listener must not log */
MOD_API bool mod_register_log_listener  (mod_handle_t mod, mod_log_fn_t fn, void *user);
MOD_API void mod_deregister_log_listener(mod_handle_t mod, mod_log_fn_t fn, void *user);

/* Other mods and Overdub; an action runs after this frame's mod ticks */
MOD_API int          mod_list_count     (void);
MOD_API mod_handle_t mod_list_get       (int index);
MOD_API mod_handle_t mod_find           (str_t id);
MOD_API bool         mod_get_status     (mod_handle_t target, mod_status_t *status);
MOD_API bool         mod_request_action (mod_handle_t target, mod_action_t action);
MOD_API bool         mod_run_cmd        (str_t name, str_t args);
MOD_API str_t        mod_get_game_dir   (void);
MOD_API void        *mod_get_game_window(void);

typedef mod_version_t    (MOD_CALL *mod_abi_version_fn_t)(void);
typedef const mod_api_t *(MOD_CALL *mod_entry_fn_t)(void);

/* Helpers */

#ifndef OVERDUB_NO_HELPERS

#define MOD_VERSION_MAJOR(V) ((uint16_t)(((uint64_t)(V) >> 48) & 0x0000FFFFULL))
#define MOD_VERSION_MINOR(V) ((uint16_t)(((uint64_t)(V) >> 32) & 0x0000FFFFULL))
#define MOD_VERSION_PATCH(V) ((uint32_t)(((uint64_t)(V) >>  0) & 0xFFFFFFFFULL))

#define MAKE_MOD_VERSION(MAJOR, MINOR, PATCH)     \
  (                                               \
    (((uint64_t)(MAJOR) & 0x0000FFFFULL) << 48) | \
    (((uint64_t)(MINOR) & 0x0000FFFFULL) << 32) | \
    (((uint64_t)(PATCH) & 0xFFFFFFFFULL) <<  0)   \
  )

#define MOD_ABI_VERSION MAKE_MOD_VERSION(MOD_ABI_VERSION_MAJOR, MOD_ABI_VERSION_MINOR, MOD_ABI_VERSION_PATCH)

#define MOD_VERSION_FMT    "%hu.%hu.%u"
#define MOD_VERSION_ARG(V) MOD_VERSION_MAJOR(V), MOD_VERSION_MINOR(V), MOD_VERSION_PATCH(V)

static inline bool
mod_abi_compatible(mod_version_t host, mod_version_t mod)
{
  /* minor versions only add to the API */
  return MOD_VERSION_MAJOR(host) == MOD_VERSION_MAJOR(mod) &&
         MOD_VERSION_MINOR(host) >= MOD_VERSION_MINOR(mod);
}

#define MOD_LOG_ERROR(MOD, ...) mod_logf((MOD), MOD_LOG_LEVEL_ERROR, __VA_ARGS__)
#define MOD_LOG_WARN(MOD, ...)  mod_logf((MOD), MOD_LOG_LEVEL_WARN,  __VA_ARGS__)
#define MOD_LOG_INFO(MOD, ...)  mod_logf((MOD), MOD_LOG_LEVEL_INFO,  __VA_ARGS__)
#define MOD_LOG_DEBUG(MOD, ...) mod_logf((MOD), MOD_LOG_LEVEL_DEBUG, __VA_ARGS__)

MOD_API void
mod_logf(mod_handle_t mod, log_level_t level, const char *fmt, ...) ATTR_FORMAT(3, 4);
MOD_API void
mod_logv(mod_handle_t mod, log_level_t level, const char *fmt, va_list args);

#define MOD_ENTRY()               MOD_EXTERN_C MOD_EXPORT const mod_api_t *MOD_CALL mod_entry(void)
#define MOD_DECLARE_ABI_VERSION() MOD_EXTERN_C MOD_EXPORT const mod_version_t       mod_abi_version_data = MOD_ABI_VERSION

#endif /* OVERDUB_NO_HELPERS */

MOD_EXTERN_C_END

#endif /* OVERDUB_MOD_H */
