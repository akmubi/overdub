#include "overdub/allocator.h"
#include "overdub/arena.h"
#include "overdub/overdub.h"

#include "actions.h"
#include "builtin.h"
#include "game_input.h"
#include "globals.h"
#include "hook_chain.h"
#include "input.h"
#include "log.h"
#include "mod_manager.h"
#include "nk_d3d12.h"
#include "profiler.h"
#include "signatures.h"
#include "ui_manager.h"
#include "unreal.h"

#include "vendor_minhook.h"

#include <windows.h>

typedef HCURSOR(WINAPI *pfn_set_cursor_t)(HCURSOR);
typedef int(WINAPI *pfn_show_cursor_t)(BOOL);

static pfn_set_cursor_t  g_set_cursor_real  = NULL;
static pfn_show_cursor_t g_show_cursor_real = NULL;
static HCURSOR           g_arrow_cursor     = NULL;

static volatile LONG g_cursor_restore_requested = 0;
static volatile LONG g_ui_cursor_forced_visible = 0;

static HCURSOR WINAPI
set_cursor_hook(HCURSOR cursor)
{
  if (InterlockedCompareExchange(&g_ui_cursor_forced_visible, 0, 0)) {
    if (!g_arrow_cursor) {
      g_arrow_cursor = LoadCursorA(NULL, IDC_ARROW);
    }
    return g_set_cursor_real(g_arrow_cursor);
  }
  return g_set_cursor_real(cursor);
}

static int WINAPI
show_cursor_hook(BOOL show)
{
  int result = g_show_cursor_real(show);

  if (!show && InterlockedCompareExchange(&g_ui_cursor_forced_visible, 0, 0)) {
    InterlockedExchange(&g_cursor_restore_requested, 1);
  }

  return result;
}

static void
ui_force_os_cursor_visible_tick(void)
{
  if (!InterlockedCompareExchange(&g_ui_cursor_forced_visible, 0, 0)) {
    return;
  }

  if (!g_show_cursor_real || !g_set_cursor_real) {
    return;
  }

  if (!g_arrow_cursor) {
    g_arrow_cursor = LoadCursorA(NULL, IDC_ARROW);
  }

  for (int i = 0; i < 16; ++i) {
    CURSORINFO ci = {
      .cbSize = sizeof(ci),
    };

    if (GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING)) {
      break;
    }

    g_show_cursor_real(TRUE);
  }

  g_set_cursor_real(g_arrow_cursor);
  InterlockedExchange(&g_cursor_restore_requested, 0);
}

static void
on_uobject_created(uobject_t *object, int32_t idx, void *user)
{
  (void)idx;

  mod_manager_t *manager = user;
  if (manager && object) {
    mod_manager_dispatch_uobject_constructed(manager, object);
  }
}

static void
on_uobject_deleted(uobject_t *object, int32_t idx, void *user)
{
  mod_manager_t *manager = user;
  if (manager && object) {
    mod_manager_dispatch_uobject_deleted(manager, object, idx);
  }
}

static void
on_engine_init(void)
{
  LOG_INFO("Engine initialized");

  globals.game_thread_id = GetCurrentThreadId();
  LOG_DEBUG("on_engine_init: Thread ID: %lu", GetCurrentThreadId());

  input_key_map_init();
  LOG_INFO("Input key map initialized");

  enable_input_hooks();
  unreal_common_collect(&globals.unreal);
  game_input_init();
  unreal_register_uobject_listener(UOBJECT_LISTENER_KIND_CREATE, on_uobject_created, &globals.mod_manager);
  unreal_register_uobject_listener(UOBJECT_LISTENER_KIND_DELETE, on_uobject_deleted, &globals.mod_manager);

  globals.engine_inited = true;

  costumes_init(&globals.costumes);
  mod_manager_register_costumes(&globals.mod_manager, &globals.costumes);
  mod_manager_start_dlls(&globals.mod_manager);
  mod_manager_start_lua(&globals.mod_manager);
  mod_manager_start_blueprints(&globals.mod_manager);
}

static void
input_replay_injected(void);
static void
game_left_stick_sync(void);
static void
game_left_stick_neutralize(void);
static void
game_left_stick_reset(void);

static void
on_engine_tick_pre(float delta)
{
  if (!globals.engine_inited) {
    on_engine_init();
  }

  if (delta > 0.00001f) {
    float fps = 1.0f / delta;
    if (globals.fps <= 0.0f) {
      globals.fps = fps;
    } else {
      globals.fps += (fps - globals.fps) * 0.10f;
    }
  }

  input_replay_injected();

  actions_set_hold_ms(&globals.actions, (uint32_t)globals.mod_manager.cfg.gamepad_hold_ms);
  actions_tick(&globals.actions);

  ui_manager_on_frame_begin(&globals.ui_manager, globals.frame_counter, delta);
  game_left_stick_sync();

  /* no cursor while the player is on the controller */
  if (ui_manager_should_show_cursor(&globals.ui_manager) && !globals.ui_manager.gamepad_input) {
    InterlockedExchange(&g_ui_cursor_forced_visible, 1);
    InterlockedExchange(&g_cursor_restore_requested, 1);
  } else {
    InterlockedExchange(&g_ui_cursor_forced_visible, 0);
  }

  if (globals.engine_inited) {
    mod_manager_dispatch_tick(&globals.mod_manager, delta);
  }

  if (globals.num_custom_tags > 0) {
    temp_t tmp = temp_begin();
    {
      for (int i = 0; i < globals.num_custom_tags; ++i) {
        fname_t tag_name = globals.custom_tags[i].tag_name;
        if (!unreal_gameplay_tags_manager_add(tag_name)) {
          LOG_WARN("Failed to add GameplayTag: %.*s", STR_ARG(unreal_fname_to_str(tag_name, tmp.alloc)));
        }
      }

      unreal_gameplay_tags_manager_broadcast_tree_changed();
      globals.num_custom_tags = 0;
    }
    temp_end(tmp);
  }

#if defined BUILD_DEBUG
  if (keybind_str_is_pressed(STR_LIT("Ctrl+P"))) {
    profiler_log_report();
    profiler_reset();
  }
#endif
}

static void
send_deferred_key_ups(void);

static void
on_engine_tick_post(void)
{
  if (globals.ui_manager.inited && globals.ui_manager.ctx) {
    unsigned int vw = 0;
    unsigned int vh = 0;
    nk_d3d12_get_viewport_size(&vw, &vh);
    ui_manager_on_frame_end(&globals.ui_manager, vw, vh);
    game_left_stick_sync();
    nk_d3d12_commit(globals.ui_manager.ctx);
  }
  ui_force_os_cursor_visible_tick();
  send_deferred_key_ups();

  temp_reset();

  globals.frame_counter += 1;
  input_key_clear_transient_state();
}

static void
input_key_down(input_key_state_t *key)
{
  if (!key->down) {
    key->pressed = true;
  }
  key->down = true;
}

static void
input_key_up(input_key_state_t *key)
{
  if (key->down) {
    key->released = true;
  }
  key->down = false;
}

static void
input_sync_virtual_modifier(input_key_kind_t key)
{
  input_key_kind_t virt, left, right;

  switch (key) {
    case INPUT_KEY_LEFT_CTRL:
    case INPUT_KEY_RIGHT_CTRL: {
      virt  = INPUT_KEY_CTRL;
      left  = INPUT_KEY_LEFT_CTRL;
      right = INPUT_KEY_RIGHT_CTRL;
      break;
    }

    case INPUT_KEY_LEFT_SHIFT:
    case INPUT_KEY_RIGHT_SHIFT: {
      virt  = INPUT_KEY_SHIFT;
      left  = INPUT_KEY_LEFT_SHIFT;
      right = INPUT_KEY_RIGHT_SHIFT;
      break;
    }

    case INPUT_KEY_LEFT_ALT:
    case INPUT_KEY_RIGHT_ALT: {
      virt  = INPUT_KEY_ALT;
      left  = INPUT_KEY_LEFT_ALT;
      right = INPUT_KEY_RIGHT_ALT;
      break;
    }

    default: {
      return;
    }
  }

  input_key_state_t *state = &globals.keys[virt];
  bool down = globals.keys[left].down || globals.keys[right].down;

  if (down) {
    input_key_down(state);
  } else {
    input_key_up(state);
  }
}

/* gamepad key down events held back by the keybind registry */
typedef struct held_key_event_s held_key_event_t;

struct held_key_event_s {
  void         *self;
  fkey_event_t  key_event;
  input_event_t input;
  bool          ui_fed;
};

static held_key_event_t g_held_events[CONFIG_ACTIONS_MAX_HELD_EVENTS];
static int              g_held_first;
static int              g_held_count;

/* a press sent on by its own release: the game gets the release a frame later, or it never sees the button down */
typedef struct deferred_key_up_s deferred_key_up_t;

struct deferred_key_up_s {
  void        *self;
  fkey_event_t key_event;
};

static uint64_t          g_replayed_frame[INPUT_KEY_MAX];
static deferred_key_up_t g_deferred_ups[CONFIG_ACTIONS_MAX_HELD_EVENTS];
static int               g_deferred_up_count;

static void         *g_current_self;
static fkey_event_t *g_current_key_event;

static void
on_held_event_send_on(bool replay)
{
  if (g_held_count == 0) {
    return;
  }

  held_key_event_t held = g_held_events[g_held_first];

  g_held_first  = (g_held_first + 1) % CONFIG_ACTIONS_MAX_HELD_EVENTS;
  g_held_count -= 1;

  if (!replay) {
    return;
  }

  bool consumed = !held.ui_fed && ui_manager_on_input_event_pre(&globals.ui_manager, globals.frame_counter, &held.input);

  if (!consumed && globals.engine_inited) {
    consumed = mod_manager_dispatch_input(&globals.mod_manager, &held.input);
  }

  if (!consumed && !held.ui_fed) {
    ui_manager_on_input_event_nav(&globals.ui_manager, &held.input);
  }

  if (!consumed) {
    consumed = ui_manager_on_input_event_post(&globals.ui_manager, &held.input);
  }

  globals.consumed_down[held.input.key] = consumed;

  if (!consumed) {
    process_key_down_event_real(held.self, held.key_event);
    g_replayed_frame[held.input.key] = globals.frame_counter + 1;
  }
}

static void
send_deferred_key_ups(void)
{
  for (int i = 0; i < g_deferred_up_count; ++i) {
    process_key_up_event_real(g_deferred_ups[i].self, g_deferred_ups[i].key_event);
  }

  g_deferred_up_count = 0;
}

static void
on_action_fired_dispatch(input_event_t *ev)
{
  if (globals.engine_inited) {
    mod_manager_dispatch_input(&globals.mod_manager, ev);
  }
}

static bool
on_input_event(input_event_t *ev);

/* replayed when the engine's input comes, before the tick */
static input_event_t g_injected[32];
static int           g_injected_count;

void
input_inject(input_event_t *ev)
{
  if (g_injected_count < (int)COUNTOF(g_injected)) {
    g_injected[g_injected_count++] = *ev;
  }
}

static void
input_replay_injected(void)
{
  for (int i = 0; i < g_injected_count; ++i) {
    on_input_event(&g_injected[i]);
  }

  g_injected_count = 0;
}

static bool
on_input_event(input_event_t *ev)
{
  ASSERT(ev->key < INPUT_KEY_MAX);

  switch (ev->kind) {
    case INPUT_EVENT_KEY_DOWN:
    case INPUT_EVENT_MOUSE_DOWN:
    case INPUT_EVENT_MOUSE_DBLCLICK: {
      if (ev->key != INPUT_KEY_NONE) {
        input_key_down(&globals.keys[ev->key]);
        input_sync_virtual_modifier(ev->key);
      }
      break;
    }

    case INPUT_EVENT_KEY_UP:
    case INPUT_EVENT_MOUSE_UP: {
      if (ev->key != INPUT_KEY_NONE) {
        input_key_up(&globals.keys[ev->key]);
        input_sync_virtual_modifier(ev->key);
      }
      break;
    }

    case INPUT_EVENT_MOUSE_WHEEL: {
      if (ev->wheel_delta > 0.0f) {
        globals.keys[INPUT_KEY_MOUSE_WHEEL_UP].pressed = true;
      } else if (ev->wheel_delta < 0.0f) {
        globals.keys[INPUT_KEY_MOUSE_WHEEL_DOWN].pressed = true;
      }
      globals.wheel_delta += ev->wheel_delta;
      break;
    }

    case INPUT_EVENT_ANALOG: {
      if (ev->key != INPUT_KEY_NONE) {
        globals.analog_values[ev->key] = ev->analog_value;
      }
      break;
    }

    case INPUT_EVENT_APP_ACTIVATION: {
      if (!ev->app_activated) {
        /* out of focus, all held keys should be released */
        input_key_lost_focus();
        mem_zero(globals.analog_values, sizeof(globals.analog_values));
      }
      break;
    }
  }

  bool        consumed = false;
  const char *consumer = "Engine";

  ui_manager_note_input_device(&globals.ui_manager, ev);

  if (!ui_manager_keybind_capture_is_capturing(&globals.ui_manager)) {
    actions_event_result_t result = actions_on_input_event(&globals.actions, ev);

    if (result == ACTIONS_EVENT_HOLD) {
      /* the UI gets the press now, only mods and the game wait */
      ui_manager_on_input_event_pre(&globals.ui_manager, globals.frame_counter, ev);
      ui_manager_on_input_event_nav(&globals.ui_manager, ev);

      if (g_current_key_event && g_held_count < CONFIG_ACTIONS_MAX_HELD_EVENTS) {
        int slot = (g_held_first + g_held_count) % CONFIG_ACTIONS_MAX_HELD_EVENTS;

        g_held_events[slot] = (held_key_event_t){
          .self      = g_current_self,
          .key_event = *g_current_key_event,
          .input     = *ev,
          .ui_fed    = true,
        };
        g_held_count += 1;
      }

      consumed = true;
      consumer = "Actions (held)";
    } else if (result == ACTIONS_EVENT_CONSUME) {
      consumed = true;
      consumer = "Actions";

      /* the UI got the press while it was held back */
      if (ev->kind == INPUT_EVENT_KEY_UP) {
        ui_manager_on_input_event_pre(&globals.ui_manager, globals.frame_counter, ev);
        ui_manager_on_input_event_nav(&globals.ui_manager, ev);
      }
    }
  }

  /* after the registry: it may have just sent a held-back press on to the game */
  bool force_consume = false;
  if ((ev->kind == INPUT_EVENT_KEY_UP || ev->kind == INPUT_EVENT_MOUSE_UP) && ev->key != INPUT_KEY_NONE && globals.consumed_down[ev->key]) {
    globals.consumed_down[ev->key] = false;
    force_consume = !consumed;
  }

  if (!consumed && ui_manager_on_input_event_pre(&globals.ui_manager, globals.frame_counter, ev)) {
    consumed = true;
    consumer = "UI (pre)";
  }

  if (!consumed && globals.engine_inited && mod_manager_dispatch_input(&globals.mod_manager, ev)) {
    consumed = true;
    consumer = "Mods";
  }

  if (!consumed) {
    ui_manager_on_input_event_nav(&globals.ui_manager, ev);
  }

  if (!consumed && ui_manager_on_input_event_post(&globals.ui_manager, ev)) {
    consumed = true;
    consumer = "UI (post)";
  }

#if 0
  if (ev->kind != INPUT_EVENT_MOUSE_MOVE) {
    str_t kind_str = input_event_kind_to_str(ev->kind);
    if (ev->kind == INPUT_EVENT_KEY_CHAR) {
      LOG_WARN("%-10s: kind: %.*s, key: %u", consumer, STR_ARG(kind_str), ev->character);
    } else {
      LOG_WARN("%-10s: kind: %.*s, key: %.*s", consumer, STR_ARG(kind_str), STR_ARG(input_key_to_str(ev->key)));
    }
  }
#else
  (void)consumer;
#endif

  if (consumed && (ev->kind == INPUT_EVENT_KEY_DOWN || ev->kind == INPUT_EVENT_MOUSE_DOWN) && ev->key != INPUT_KEY_NONE) {
    globals.consumed_down[ev->key] = true;
  }

  return consumed || force_consume;
}

static DWORD WINAPI
dxgi_hook_thread(LPVOID param)
{
  (void)param;
  nk_d3d12_install_hooks();
  return 0;
}

static void
loader_init(HINSTANCE inst)
{
  uint64_t start = time_now_us();

  globals.perm_arena = arena_new_dynamic(CONFIG_PERM_ARENA_SIZE, 64 * KB);
  MASSERT(globals.perm_arena.backing != NULL, "failed to create global permanent arena");

  globals.module   = inst;
  globals.perm     = arena_allocator(&globals.perm_arena);
  globals.game_dir = path_module_dir(globals.perm);

  ASSERT(!str_is_empty(globals.game_dir));
  MASSERT(dir_exists(globals.game_dir), "invalid game directory: '%.*s'", STR_ARG(globals.game_dir));

  log_init(STR_LIT(CONFIG_LOG_FILE_NAME), CONFIG_LOG_LEVEL, false);
  nk_d3d12_preinit(globals.perm);
  ui_manager_preinit(&globals.ui_manager, &globals.mod_manager, globals.perm);

  hook_chain_init();
  signatures_init();

  globals.listeners = ALLOCATOR_ALLOC_ARRAY_ZERO(globals.perm, uobject_listener_t, CONFIG_UOBJECT_ARRAY_MAX_LISTENERS);
  ASSERT(globals.listeners != NULL);

  globals.string_pool = pool_create(globals.perm, 4 * KB);
  actions_init(&globals.actions, on_held_event_send_on, on_action_fired_dispatch, game_input_key_can_wait);
  mod_manager_init(&globals.mod_manager, globals.game_dir);
  mod_manager_startup_load_cfg(&globals.mod_manager);

  ui_manager_register_actions(&globals.ui_manager, &globals.actions);

  {
    register_builtin_uobject_search(&globals.mod_manager);
    register_builtin_ufunction_tracer(&globals.mod_manager);
    register_builtin_cheats(&globals.mod_manager);
  }
  mod_manager_startup_load_mods(&globals.mod_manager);

  LOG_DEBUG("perm arena: committed/reserved: %llu/%llu", globals.perm_arena.committed, globals.perm_arena.reserved);

  /* cursor hook */
  HMODULE user32 = GetModuleHandleA("user32.dll");
  ASSERT(user32 != NULL);

  pfn_set_cursor_t set_cursor_addr = (pfn_set_cursor_t)(void *)GetProcAddress(user32, "SetCursor");
  MH_CreateHook((LPVOID)set_cursor_addr, (LPVOID)set_cursor_hook, (LPVOID *)&g_set_cursor_real);
  MH_EnableHook((LPVOID)set_cursor_addr);

  pfn_show_cursor_t show_cursor_addr = (pfn_show_cursor_t)(void *)GetProcAddress(user32, "ShowCursor");
  MH_CreateHook((LPVOID)show_cursor_addr, (LPVOID)show_cursor_hook, (LPVOID *)&g_show_cursor_real);
  MH_EnableHook((LPVOID)show_cursor_addr);

  LOG_DEBUG("init time (us): %llu", time_now_us() - start);

  HANDLE thread = CreateThread(NULL, 0, dxgi_hook_thread, NULL, 0, NULL);
  if (thread) {
    CloseHandle(thread);
  }
}

BOOL WINAPI
DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
  (void)reserved;

  if (reason == DLL_PROCESS_ATTACH) {
    ASSERT(MH_Initialize() == MH_OK);
    loader_init(inst);
  }
  return TRUE;
}

static bool
aes_key_is_zero(const faes_key_t *key)
{
  if (!key) {
    return true;
  }

  for (int i = 0; i < COUNTOF(key->key); ++i) {
    if (key->key[i] != 0) {
      return false;
    }
  }
  return true;
}

static void
dump_asset_aes_key(const faes_key_t *key)
{
  static bool dumped = false;
  if (!dumped) {
    if (!aes_key_is_zero(key)) {
      temp_t tmp = temp_begin();
      {
        LOG_INFO("Asset AES key: 0x%.*s", STR_ARG(str_hex(tmp.alloc, (void *)key->key, sizeof(key->key), STR_LIT(""))));
      }
      temp_end(tmp);
      dumped = true;
    }
  }
}

/* ===================================================== HOOKS ====================================================== */

bool __fastcall
pak_file_mount_hook(void *self, const wchar_t *pak_filename, int pak_order, const wchar_t *path, bool load_index)
{
  LOG_DEBUG("===> PAK MOUNT (BEGIN)");
  if (!globals.pak_file) {
    globals.pak_file = self;
  }

  temp_t tmp    = temp_begin();
  bool   result = false;
  {
    str_t pak_filename_str = str_from_str16(tmp.alloc, str16_from_wstr(pak_filename));
    str_t path_str         = str_from_str16(tmp.alloc, str16_from_wstr(path));

    /* A pak put next to the game's (in Content/Paks, without a mod.ini) is a mod: it goes above the game's paks, as
     * the mods' assets do, or the game's own files would win over it. */
    str_t base     = path_base(pak_filename_str);
    bool  game_pak = str_has_prefix(base, STR_LIT("Hibiki-WindowsNoEditor"), STR_CMP_IGNORE_CASE) ||
                    str_has_prefix(base, STR_LIT("global"), STR_CMP_IGNORE_CASE);
    bool  pak_only = unreal_pak_is_standalone(pak_filename_str);
    if ((pak_only || !game_pak) && pak_order < CONFIG_MOD_ASSET_BASE_PRIORITY) {
      pak_order = CONFIG_MOD_ASSET_BASE_PRIORITY;
    }

    LOG_DEBUG("Pak filename: %.*s", STR_ARG(pak_filename_str));
    LOG_DEBUG("Pak order:    %u", pak_order);
    LOG_DEBUG("Path:         %.*s", STR_ARG(path_str));
    LOG_DEBUG("Load index:   %d", load_index);

    if (pak_only) {
      unreal_pak_only_mount_push();
    }
    result = pak_file_mount_real(self, pak_filename, pak_order, path, load_index);
    if (pak_only) {
      unreal_pak_only_mount_pop();
    }
    LOG_DEBUG("OK:           %s", result ? "true" : "false");
    LOG_DEBUG("===> PAK MOUNT (END)");
  }
  temp_end(tmp);

  LOG_DEBUG("pak_file_mount_hook: Thread ID: %lu", GetCurrentThreadId());

  static bool mod_manager_assets_mounted = false;
  if (!mod_manager_assets_mounted) {
    /* NOTE: set before mounting to prevent recursive re-entry */
    mod_manager_assets_mounted = true;
    mod_manager_mount_assets(&globals.mod_manager);
  }

  return result;
}

fio_status_t *__fastcall
io_dispatcher_mount_hook(void *self, fio_status_t *st, fio_env_t *env, fguid_t *guid, faes_key_t *key)
{
  LOG_DEBUG("===> IOSTORE MOUNT (BEGIN)");
  if (!globals.io_dispatcher) {
    globals.io_dispatcher = self;
  }

  fio_status_t *ret = st;
  if (unreal_is_pak_only_mount_active()) {
    mem_zero(st, sizeof(*st));
    LOG_DEBUG("Skipping IoStore mount: the .pak has no complete .utoc/.ucas pair");
  } else {
    ret = io_dispatcher_mount_real(self, st, env, guid, key);

    if (ret && ret->err_code == IO_ERROR_OK) {
      dump_asset_aes_key(key);
    }
  }

  temp_t tmp = temp_begin();
  {
    str_t path_str = str_from_str16(tmp.alloc, str16_make(env->path.data, env->path.len));

    LOG_DEBUG("Path:   %.*s", STR_ARG(path_str));
    LOG_DEBUG("Order:  %u", env->order);
    LOG_DEBUG("GUID:   %u.%u.%u.%u", guid->a, guid->b, guid->c, guid->d);
    LOG_DEBUG("Status: %.*s", STR_ARG(unreal_fio_status_to_str(*ret, tmp.alloc)));
    LOG_DEBUG("===> IOSTORE MOUNT (END)");
  }
  temp_end(tmp);
  return ret;
}

bool __fastcall
pak_precacher_add_new_block_hook(void *self)
{
  *((uint8_t *)self + 0x2C0) = 0;
  return pak_precacher_add_new_block_real(self);
}

void __fastcall
game_engine_tick_hook(void *self, float delta, bool idle_mode)
{
  on_engine_tick_pre(delta);
  game_engine_tick_real(self, delta, idle_mode);
  on_engine_tick_post();
}

void __fastcall
process_event_hook(uobject_t *self, ufunc_t *func, void *params)
{
  if (!unreal_is_in_game_thread() || !globals.engine_inited) {
    process_event_real(self, func, params);
    return;
  }

  bool consumed = mod_manager_dispatch_process_event_pre(&globals.mod_manager, self, func, params);
  if (!consumed) {
    process_event_real(self, func, params);
  }
  mod_manager_dispatch_process_event_post(&globals.mod_manager, self, func, params, consumed);
}

void __fastcall
conditional_post_load_hook(uobject_t *self)
{
  bool on_game_thread  = unreal_is_in_game_thread();
  bool can_dispatch    = self && globals.engine_inited && on_game_thread;
  bool has_hooks       = can_dispatch && mod_manager_has_post_load_hooks(&globals.mod_manager);
  bool should_dispatch = has_hooks && (self->obj_flags & RF_NEED_POST_LOAD) != 0;

  if (should_dispatch) {
    mod_manager_dispatch_post_load(&globals.mod_manager, self, false);
  }

  conditional_post_load_real(self);

  if (should_dispatch) {
    mod_manager_dispatch_post_load(&globals.mod_manager, self, true);
  }
}

void __fastcall
ufunction_invoke_hook(ufunc_t *func, uobject_t *obj, fframe_t *stack, void *result)
{
  if (!unreal_is_in_game_thread() || !globals.engine_inited) {
    ufunction_invoke_real(func, obj, stack, result);
    return;
  }

  bool consumed = mod_manager_dispatch_ufunction_invoke_pre(&globals.mod_manager, func, obj, stack, result);
  if (!consumed) {
    ufunction_invoke_real(func, obj, stack, result);
  }
  mod_manager_dispatch_ufunction_invoke_post(&globals.mod_manager, func, obj, stack, result, consumed);
}

bool __fastcall
process_mouse_move_event_hook(void *self, fpointer_event_t mouse_event, bool is_synthetic)
{
  input_event_t input_event = input_event_from_pointer_event(INPUT_EVENT_MOUSE_MOVE, &mouse_event);

  if (is_synthetic) {
    input_event.delta_x = 0.0f;
    input_event.delta_y = 0.0f;
  }

  if (on_input_event(&input_event)) {
    return true;
  }
  return process_mouse_move_event_real(self, mouse_event, is_synthetic);
}

bool __fastcall
process_mouse_button_down_event_hook(void *self, void *platform_win, fpointer_event_t mouse_event)
{
  input_event_t input_event = input_event_from_pointer_event(INPUT_EVENT_MOUSE_DOWN, &mouse_event);
  if (on_input_event(&input_event)) {
    return true;
  }
  return process_mouse_button_down_event_real(self, platform_win, mouse_event);
}

bool __fastcall
process_mouse_button_up_event_hook(void *self, fpointer_event_t mouse_event)
{
  input_event_t input_event = input_event_from_pointer_event(INPUT_EVENT_MOUSE_UP, &mouse_event);
  if (on_input_event(&input_event)) {
    return true;
  }
  return process_mouse_button_up_event_real(self, mouse_event);
}

bool __fastcall
process_mouse_button_double_click_event_hook(void *self, void *platform_win, fpointer_event_t mouse_event)
{
  input_event_t input_event = input_event_from_pointer_event(INPUT_EVENT_MOUSE_DBLCLICK, &mouse_event);
  if (on_input_event(&input_event)) {
    return true;
  }
  return process_mouse_button_double_click_event_real(self, platform_win, mouse_event);
}

bool __fastcall
process_mouse_wheel_or_gesture_event_hook(void *self, fpointer_event_t wheel_event, fpointer_event_t *gesture_event)
{
  (void)gesture_event;

  input_event_t input_event = input_event_from_pointer_event(INPUT_EVENT_MOUSE_WHEEL, &wheel_event);
  if (on_input_event(&input_event)) {
    return true;
  }
  return process_mouse_wheel_or_gesture_event_real(self, wheel_event, gesture_event);
}

bool __fastcall
process_key_char_event_hook(void *self, fcharacter_event_t character_event)
{
  input_event_t input_event = input_event_from_character_event(&character_event);
  if (on_input_event(&input_event)) {
    return true;
  }
  return process_key_char_event_real(self, character_event);
}

bool __fastcall
process_key_down_event_hook(void *self, fkey_event_t key_event)
{
  input_event_t input_event = input_event_from_key_event(INPUT_EVENT_KEY_DOWN, &key_event);

  g_current_self      = self;
  g_current_key_event = &key_event;

  bool consumed       = on_input_event(&input_event);
  g_current_key_event = NULL;

  if (consumed) {
    return true;
  }
  return process_key_down_event_real(self, key_event);
}

bool __fastcall
process_key_up_event_hook(void *self, fkey_event_t key_event)
{
  input_event_t input_event = input_event_from_key_event(INPUT_EVENT_KEY_UP, &key_event);
  if (on_input_event(&input_event)) {
    return true;
  }

  bool replayed_now = input_event.key != INPUT_KEY_NONE && g_replayed_frame[input_event.key] == globals.frame_counter + 1;

  if (replayed_now && g_deferred_up_count < CONFIG_ACTIONS_MAX_HELD_EVENTS) {
    g_deferred_ups[g_deferred_up_count++] = (deferred_key_up_t){self, key_event};
    return true;
  }

  return process_key_up_event_real(self, key_event);
}

typedef struct game_stick_axis_s {
  void                 *self;
  fanalog_input_event_t event;
  float                 delivered_value;
  bool                  valid;
} game_stick_axis_t;

static struct {
  input_stick_owner_t owner;
  game_stick_axis_t   axes[2];
} g_left_stick;

static int
game_left_stick_axis(input_key_kind_t key)
{
  switch (key) {
    case INPUT_KEY_GAMEPAD_LEFT_X: return  0;
    case INPUT_KEY_GAMEPAD_LEFT_Y: return  1;
    default:                       return -1;
  }
}

static void
game_left_stick_neutralize(void)
{
  for (int i = 0; i < 2; ++i) {
    game_stick_axis_t *axis = &g_left_stick.axes[i];
    if (!axis->valid || axis->delivered_value == 0.0f) {
      continue;
    }

    fanalog_input_event_t event = axis->event;

    event.analog_value    = 0.0f;
    axis->delivered_value = 0.0f;

    process_analog_input_event_real(axis->self, event);
#if defined(BUILD_DEBUG)
    LOG_DEBUG("Neutralizing game left stick axis %d", i);
#endif
  }
}

static void
game_left_stick_sync(void)
{
  input_stick_owner_t previous = g_left_stick.owner;

  float x         = input_key_get_analog_value(INPUT_KEY_GAMEPAD_LEFT_X);
  float y         = input_key_get_analog_value(INPUT_KEY_GAMEPAD_LEFT_Y);
  bool  requested = ui_manager_wants_left_stick(&globals.ui_manager);

  g_left_stick.owner = input_stick_owner_update(previous, requested, x, y);
#if defined(BUILD_DEBUG)
  if (previous != g_left_stick.owner) {
    LOG_DEBUG("Left stick ownership: %d -> %d, x=%.3f, y=%.3f", (int)previous, (int)g_left_stick.owner, x, y);
  }
#endif

  if (previous == INPUT_STICK_OWNER_GAME && g_left_stick.owner != INPUT_STICK_OWNER_GAME) {
    game_left_stick_neutralize();
  }
}

static void
game_left_stick_reset(void)
{
  game_left_stick_neutralize();
  mem_zero(&g_left_stick, sizeof(g_left_stick));
}

bool __fastcall
process_analog_input_event_hook(void *self, fanalog_input_event_t analog_input_event)
{
  input_event_t input_event = input_event_from_analog_event(&analog_input_event);

  int index = game_left_stick_axis(input_event.key);

  /*
   * Preserve the existing dispatch path for
   * all analog controls other than the left stick.
   */
  if (index < 0) {
    if (on_input_event(&input_event)) {
      return true;
    }

    return process_analog_input_event_real(self, analog_input_event);
  }

  game_stick_axis_t *axis = &g_left_stick.axes[index];

  /* retain the original engine event metadata before dispatching the physical input */
  axis->self  = self;
  axis->event = analog_input_event;
  axis->valid = true;

  /* remember whether gameplay was suppressed before receiving this event */
  bool previously_suppressed = g_left_stick.owner != INPUT_STICK_OWNER_GAME;

  /* always dispatch the physical event */
  /* this updates Overdub's input state, UI device tracking and mod callbacks */
  bool consumed = on_input_event(&input_event);

  game_left_stick_sync();

  /* both axes remain suppressed until the complete stick returns to neutral */
  /* suppress the neutral transition event too */
  /* the next physical event belongs to gameplay */
  if (previously_suppressed || g_left_stick.owner != INPUT_STICK_OWNER_GAME) {
    return true;
  }

  if (consumed) {
    return true;
  }

  axis->delivered_value = analog_input_event.analog_value;
  return process_analog_input_event_real(self, analog_input_event);
}

bool __fastcall
process_app_activation_event_hook(void *self, bool app_activated)
{
  if (!app_activated) {
    game_left_stick_reset();
  }

  input_event_t input_event = input_event_from_app_activation_event(app_activated);
  if (on_input_event(&input_event)) {
    return true;
  }
  return process_app_activation_event_real(self, app_activated);
}

void __fastcall
d3d12_viewport_init_hook(void *self)
{
  d3d12_viewport_init_real(self);

  uint8_t *adapter = *(uint8_t **)((uint8_t *)self + 0x18);
  if (!adapter) {
    return;
  }

  uint8_t *device = *(uint8_t **)(adapter + 0x828);
  if (!device) {
    return;
  }

  uint8_t *inner = *(uint8_t **)(device + 0x38);
  if (!inner) {
    return;
  }

  ID3D12CommandQueue *queue = *(ID3D12CommandQueue **)(inner + 0x28);
  if (queue) {
    nk_d3d12_set_command_queue(queue);
  }
}

