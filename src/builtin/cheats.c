#include "builtin.h"

#include "overdub/file.h"
#include "overdub/mod.h"
#include "overdub/path.h"
#include "overdub/unreal.h"

#include "globals.h"
#include "log.h"
#include "ui_nuklear.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define CFG_DISABLE_TUTORIALS     "disable-tutorials"
#define CFG_RESTORE_JUKEBOX       "restore-jukebox-state"
#define CFG_SKIP_TUTORIALS        "skip-tutorials"
#define CFG_DISABLE_AUTOSAVES     "disable-autosaves"
#define CFG_HIDEOUT_PHOTO_MODE    "hideout-photo-mode"
#define CFG_FREE_CAMERA_KEYBIND   "free-camera-keybind"
#define CFG_ENABLE_INFINITE_JUMPS "enable-infinite-jumps"
#define CFG_INFINITE_DASH         "infinite-dash"
#define CFG_GOD_MODE              "god-mode"
#define CFG_INFINITE_HEALTH       "infinite-health"
#define CFG_INFINITE_REVERB       "infinite-reverb-gauge"
#define CFG_SCORE_MULTIPLIER      "score-multiplier"
#define CFG_PLAYER_DAMAGE         "player-damage-multiplier"
#define CFG_ENEMY_DAMAGE          "enemy-damage-multiplier"
#define CFG_LOCK_BATTLE_TIMER     "lock-battle-timer"
#define CFG_PERFECT_ACCURACY      "perfect-accuracy"
#define CFG_ENEMY_HEALTH          "enemy-health-multiplier"
#define CFG_RHYTHM_RANK           "rhythm-rank-multiplier"
#define CFG_FREE_CAMERA_SPEED     "free-camera-speed"
#define CFG_FREE_CAMERA_FOV       "free-camera-fov"
#define MOD_ID                    "cheats"

typedef enum {
  JBOX_PLAYBACK_STOPPED = 0,
  JBOX_PLAYBACK_PLAYING = 1,
  JBOX_PLAYBACK_PAUSED  = 2,
} jbox_playback_state_t;

static const char *
jbox_playback_state_to_str(jbox_playback_state_t state)
{
  switch (state) {
  case JBOX_PLAYBACK_STOPPED:
    return "stopped";
  case JBOX_PLAYBACK_PLAYING:
    return "playing";
  case JBOX_PLAYBACK_PAUSED:
    return "paused";
  }
  return "<unknown>";
}

typedef uint8_t jbox_repeat_mode_t;
enum {
  JBOX_REPEAT_MODE_OFF      = 0,
  JBOX_REPEAT_MODE_PLAYLIST = 1,
  JBOX_REPEAT_MODE_SONG     = 2,
};

typedef struct jbox_gallery_product_info_s jbox_gallery_product_info_t;
struct jbox_gallery_product_info_s {
  uint8_t opaque[0x08];
};

typedef struct jbox_purchased_info_s jbox_purchased_info_t;
struct jbox_purchased_info_s {
  uint8_t opaque[0x10];
};

typedef struct jbox_music_data_t jbox_music_data_t;
struct jbox_music_data_t {
  void           *vftable;    // 0x00, FTableRowBase
  fgameplay_tag_t product_id; // 0x08
  uobject_t      *music_data; // 0x10, UAkAudioEvent
  fstring_t       str_key;    // 0x18
};
STATIC_ASSERT(sizeof(jbox_music_data_t) == 0x28, "size mismatch");
STATIC_ASSERT(offsetof(jbox_music_data_t, product_id) == 0x08, "invalid offset");
STATIC_ASSERT(offsetof(jbox_music_data_t, music_data) == 0x10, "invalid offset");
STATIC_ASSERT(offsetof(jbox_music_data_t, str_key) == 0x18, "invalid offset");

typedef struct {
  uint8_t opaque[0x28];
} tsoft_class_ptr_t;
STATIC_ASSERT(sizeof(tsoft_class_ptr_t) == 0x28, "size mismatch");

typedef TARRAY(jbox_gallery_product_info_t) jbox_gallery_product_info_array_t;
typedef TARRAY(jbox_purchased_info_t) jbox_purchased_info_array_t;
typedef TARRAY(int32_t) int32_array_t;
typedef TARRAY(jbox_music_data_t) jbox_music_data_array_t;

typedef struct ahbk_jukebox_controller_s jbox_controller_t;
struct ahbk_jukebox_controller_s {
  uobject_t                         base;
  uint8_t                           unknown_0[0x210];         // 0x228
  fmulticast_script_delegate_t      on_stop_music;            // 0x238
  fmulticast_script_delegate_t      on_play_music;            // 0x248
  uint8_t                           unknown_258[0x50];        // 0x258
  fmulticast_script_delegate_t      on_repeat_mode_changed;   // 0x2A8
  fmulticast_script_delegate_t      on_shuffle_changed;       // 0x2B8
  uint8_t                           unknown_2c8[0x10];        // 0x2C8
  int32_t                           selected_music_idx;       // 0x2D8
  int32_t                           playing_music_idx;        // 0x2DC
  int32_t                           previous_music_idx;       // 0x2E0
  uint8_t                           unknown_2e4;              // 0x2E4
  uint8_t                           shuffle_enabled;          // 0x2E5
  uint8_t                           unknown_2e6[0x06];        // 0x2E6
  jbox_playback_state_t             playback_state;           // 0x2EC
  uint32_t                          playing_id;               // 0x2F0
  jbox_repeat_mode_t                repeat_mode;              // 0x2F4
  uint8_t                           padding_2f5[3];           // 0x2F5
  jbox_gallery_product_info_array_t sound_gallery_list;       // 0x2F8
  jbox_purchased_info_array_t       purchase_gallery_list;    // 0x308
  int32_array_t                     shuffle_index_list;       // 0x318
  fweak_object_ptr_t                jukebox_camera;           // 0x328
  uobject_t                        *jukebox_widget;           // 0x330
  uobject_t                        *string_table;             // 0x338
  uobject_t                        *music_data_table;         // 0x340
  uobject_t                        *stop_audio;               // 0x348
  uobject_t                        *menu_in_event;            // 0x350
  uobject_t                        *menu_out_event;           // 0x358
  tsoft_class_ptr_t                 jukebox_widget_class;     // 0x360
  float                             play_previous_music_time; // 0x388
  int32_t                           history_saved_num;        // 0x38C
  jbox_music_data_array_t           music_data_list;          // 0x390
  jbox_music_data_t                 playing_music_data;       // 0x3A0
  jbox_music_data_array_t           previous_music_data_list; // 0x3C8
  uint8_t                           unknown_3d8[0x10];        // 0x3D8
};
STATIC_ASSERT(offsetof(jbox_controller_t, on_stop_music) == 0x238, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, on_play_music) == 0x248, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, on_repeat_mode_changed) == 0x2A8, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, on_shuffle_changed) == 0x2B8, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, selected_music_idx) == 0x2D8, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, playing_music_idx) == 0x2DC, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, previous_music_idx) == 0x2E0, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, shuffle_enabled) == 0x2E5, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, playback_state) == 0x2EC, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, playing_id) == 0x2F0, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, repeat_mode) == 0x2F4, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, sound_gallery_list) == 0x2F8, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, shuffle_index_list) == 0x318, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, stop_audio) == 0x348, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, music_data_list) == 0x390, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, playing_music_data) == 0x3A0, "invalid offset");
STATIC_ASSERT(offsetof(jbox_controller_t, previous_music_data_list) == 0x3C8, "invalid offset");
STATIC_ASSERT(sizeof(jbox_controller_t) == 0x3E8, "controller size mismatch");

typedef struct {
  fname_t product_id;
  uint8_t playback_state;
  uint8_t repeat_mode;
  bool    shuffle_enabled;
} jbox_state_t;

typedef bool(__fastcall *jbox_play_music_fn_t)(void *self, fgameplay_tag_t *product_id, bool save_previous);

typedef struct cheats_jbox_s cheats_jbox_t;
struct cheats_jbox_s {
  jbox_state_t         saved_state;
  jbox_controller_t   *controller;
  bool                 should_restore_state;
  jbox_play_music_fn_t play_music;
  str_t                state_path;
  bool                 in_arcade_mode;
  fname_t              controller_cls_name;
};

typedef struct cheats_cfg_s cheats_cfg_t;
struct cheats_cfg_s {
  mod_cfg_handle_t disable_tutorials_h;
  mod_cfg_handle_t restore_jbox_h;
  mod_cfg_handle_t hideout_photo_mode_h;
  mod_cfg_handle_t skip_tutorials_h;
  mod_cfg_handle_t disable_autosaves_h;
  mod_cfg_handle_t free_camera_keybind_h;
  mod_cfg_handle_t enable_infinite_jumps_h;
  mod_cfg_handle_t infinite_dash_h;
  mod_cfg_handle_t god_mode_h;
  mod_cfg_handle_t infinite_health_h;
  mod_cfg_handle_t infinite_reverb_h;
  mod_cfg_handle_t score_multiplier_h;
  mod_cfg_handle_t player_damage_h;
  mod_cfg_handle_t enemy_damage_h;
  mod_cfg_handle_t lock_battle_timer_h;
  mod_cfg_handle_t perfect_accuracy_h;
  mod_cfg_handle_t enemy_health_h;
  mod_cfg_handle_t rhythm_rank_h;
  mod_cfg_handle_t free_camera_speed_h;
  mod_cfg_handle_t free_camera_fov_h;
};

typedef struct cheats_checkpoint_s cheats_checkpoint_t;
struct cheats_checkpoint_s {
  str_t       level;
  fname_t     spawn;
  const char *label;
  bool        hideout;
};

typedef struct cheats_stage_s cheats_stage_t;
struct cheats_stage_s {
  const char *label;
  int         first;
  int         count;
};

typedef struct cheats_item_s cheats_item_t;
struct cheats_item_s {
  fgameplay_tag_t id;
  str_t           tag;
  str_t           name;
  int             category;
  int32_t         store; // EHbkInventoryCategory of the item's class
};

/* the Items sections in the order shown; the costumes are grouped by character under one node */
static const struct {
  const char *prefix;
  const char *label;
  bool        costume;
} g_item_categories[] = {
  {"Inventory.Variable.",      "Variable",      false},
  {"Inventory.Chip.",          "Chip",          false},
  {"Inventory.SpecialAttack.", "SpecialAttack", false},
  {"Inventory.Ability.",       "Ability",       false},
  {"Inventory.Attack.",        "Attack",        false},
  {"Inventory.Combo.",         "Combo",         false},
  {"Inventory.Partner.",       "Partner",       false},
  {"Inventory.Costume.808.",   "808",           true },
  {"Inventory.Costume.CHA.",   "Chai",          true },
  {"Inventory.Costume.CNM.",   "CNMN",          true },
  {"Inventory.Costume.KOR.",   "Korsica",       true },
  {"Inventory.Costume.MAC.",   "Macaron",       true },
  {"Inventory.Costume.PEP.",   "Peppermint",    true },
  {"Inventory.File.",          "File",          false},
};

/* EHbkInventoryCategory::LatestVariableItem: used up when taken, like life gauges and reverb cores */
#define CHEATS_STORE_USED_UP 3

/* where an item the player has is in the inventory lists */
typedef struct cheats_owned_s cheats_owned_t;
struct cheats_owned_s {
  tarray_uint8_t *list;
  int32_t         index;
};

/* how the inventory lists are laid out, read with the lists */
typedef struct cheats_inventory_s cheats_inventory_t;
struct cheats_inventory_s {
  fprop_t *item_prop; // FHbkInventoryItem
  int32_t  id_offset;
  int32_t  count_offset;
};

/* the game flag manager's own setter: it adds the category and the flag when they are missing */
typedef void(__fastcall *cheats_set_flag_fn_t)(uobject_t *manager, uint8_t container, fname_t category, fname_t name, int32_t value, bool unknown);

/* the flag manager's containers: what is saved with the game, and with its stage progress */
#define CHEATS_FLAGS_GAME     0
#define CHEATS_FLAGS_PROGRESS 1

typedef void(__fastcall *cheats_equip_controller_fn_t)(uobject_t *manager);
typedef bool(__fastcall *cheats_equip_fn_t           )(uobject_t *controller, uint8_t wearer, uobject_t *costume);
typedef uint8_t(__fastcall *cheats_equip_attack_fn_t )(uobject_t *controller, fgameplay_tag_t *tag, int32_t slot);

/* EHbkProductStateType::Purchased */
#define CHEATS_PRODUCT_PURCHASED 4

typedef struct cheats_s cheats_t;
struct cheats_s {
  cheats_cfg_t       cfg;
  cheats_jbox_t      jbox;
  allocator_t        perm;
  bool               inited;
  int                tutorial_close_ticks;
  fweak_object_ptr_t chip_store_weak;
  uint64_t           chip_store_talk_end_us;
  uobject_t         *closed_tutorials[16];
  int                closed_tutorial_next;

  /* where the dodge cooldown, the on-beat dodge chain and the "air dash used" bit are on the player character */
  int32_t dash_cooldown_offset;
  int32_t dash_chain_offset;
  int32_t air_dash_offset;

  uobject_t *player_manager;
  double     player_manager_search_time;
  uobject_t *gauge;
  double     gauge_search_time;
  uobject_t *health_bar;
  double     health_bar_search_time;
  uobject_t *hud_player; // the player the gauge and the health bar were found for

  cheats_item_t     *items;
  int                item_count;
  int32_t           *item_slots; // the item index + 1 by tag hash, a power of two long
  int32_t            item_slot_count;
  int32_t           *owned;      // how many of each item the player has
  cheats_owned_t    *owned_at;
  bool              *not_kept;   // given, and not kept by the game (the costume sets)
  cheats_inventory_t inventory;

  enum nk_collapse_states item_open[COUNTOF(g_item_categories)];
  enum nk_collapse_states costume_open;
  enum nk_collapse_states abilities_open;
  enum nk_collapse_states partners_open;

  cheats_checkpoint_t *checkpoints;
  int                  checkpoint_count;
  cheats_stage_t      *stages;
  int                  stage_count;
  int                  stage_index;
  int                  checkpoint_index;
  int                  teleport_request; // checkpoint + 1, taken on the next tick
  bool                 teleport_saving;
  fweak_object_ptr_t   free_camera_weak;
  bool                 free_camera_on;
  bool                 free_camera_has_view;
  float                free_camera_location[3];
  float                free_camera_rotation[3];
  float                free_camera_mouse_x;
  float                free_camera_mouse_y;
  bool                 free_camera_cursor_seen;
  uint32_t             free_camera_cursor_x;
  uint32_t             free_camera_cursor_y;
  uint64_t             free_camera_time_us;
  bool                 teleport_saw_save;
  int                  teleport_frames;
  bool                 god_mode_on;
  bool                 infinite_health_on;
  cheats_set_flag_fn_t set_flag;

  cheats_equip_controller_fn_t equip_create;
  cheats_equip_controller_fn_t equip_release;
  cheats_equip_fn_t            equip;
  cheats_equip_attack_fn_t     equip_attack;

  /* the player whose reactions that break super armor are put away, and how many there were */
  uobject_t *god_player;
  fweak_object_ptr_t god_player_weak;
  int32_t    god_reaction_tags;
  int32_t    god_reaction_parents;

  /* where the battle manager keeps its score scale and the result of the battle going on */
  int32_t    score_scale_offset;
  int32_t    battle_result_offset;
  uobject_t *battle_manager;
  double     battle_manager_search_time;
  bool       score_scale_on;

  /* the battle settings, read once a tick for the hooks */
  float      score_multiplier;
  float      player_damage_multiplier;
  float      enemy_damage_multiplier;
  float      enemy_health_multiplier;
  float      rhythm_rank_multiplier;
  bool       lock_battle_timer;
  bool       perfect_accuracy;
  uobject_t *player_health[2]; // the player's health components: what hurts them is the enemies' damage
  uobject_t *undead_checked;   // the player's health component the undead flag was last set on
};

static cheats_t g_cheats = {0};

/* FHbkBattleResultParam */
#define CHEATS_RESULT_BATTLE_TIME   0x10
#define CHEATS_RESULT_ACTION_INPUTS 0x18
#define CHEATS_RESULT_JUST_TIMINGS  0x1C
#define CHEATS_RESULT_SIZE          0x3C

typedef float(__fastcall *cheats_add_health_fn_t  )(uobject_t *damage, float value);
typedef void (__fastcall *cheats_end_battle_fn_t  )(uobject_t *manager, bool skip_result);
typedef void (__fastcall *cheats_rhythm_meter_fn_t)(uobject_t *manager, uint8_t type, float amount);

static cheats_add_health_fn_t   g_add_health_real   = NULL;
static cheats_end_battle_fn_t   g_end_battle_real   = NULL;
static cheats_rhythm_meter_fn_t g_rhythm_meter_real = NULL;

typedef uint64_t(__fastcall *cheats_clock_fn_t)(void *self, float delta);

static const struct {
  const char *name;
  const char *pattern;
  uintptr_t   rva[3];
  const char *field_pattern;
  uintptr_t   field_rva[3];
  int32_t     field_disp_at;
  int32_t     field_offset;
} g_clocks[] = {
  {"the Rhythm Tower timer",             "40 53 48 83 EC 30 48 8B 01 48 8B D9 0F 29 74 24 20 0F 28 F1 FF 90 60 01 00 00 48 8B C8 E8 ? ? ? ? 48 85 C0 75 ? 32 C0",                   {0x01B73100, 0x01CE5FF0, 0x01C6AFA0}, NULL, {0}, 0, 0},
  {"the Spectra Room timer",             "40 53 48 83 EC 40 80 B9 C4 01 00 00 00 48 8B D9 0F 29 74 24 30 0F 28 F1 0F 84 ? ? ? ? 80 B9 51 02 00 00 01",                              {0x02056B50, 0x021C13C0, 0x021456D0}, NULL, {0}, 0, 0},
  {"the Power Up! Tower Up! clock",      "40 53 48 83 EC 30 48 8B D9 0F 29 74 24 20 48 63 49 78 45 32 C0 0F 28 F1 48 8D 41 26",                                                     {0x01B5C670, 0x01CCF550, 0x01C53FD0}, "83 7B 70 02 75 10 F3 0F 58 B3 ? ? ? ? F3 0F 11 B3",           {0x01B5C6FB, 0x01CCF5DB, 0x01C5405B}, 10, 0   },
  {"the Power Up! Tower Up! challenge",  "40 57 48 83 EC 30 48 8B 01 48 8B F9 0F 29 74 24 20 0F 28 F1 FF 90 60 01 00 00 48 8B C8 E8 ? ? ? ? 48 85 C0 0F 84 ? ? ? ? 80 B8 1D 07 00", {0x0201CA00, 0x021873A0, 0x0210B620}, NULL,                                                          {0},                                  0,  0x60},
  {"the Power Up! Tower Up! air battle", "40 53 48 83 EC 40 83 79 54 02 48 8B D9 0F 29 74 24 30 0F 28 F1 0F 85 ? ? ? ? 80 79 53 00 0F 85",                                          {0x0201BC00, 0x021865A0, 0x0210A820}, NULL,                                                          {0},                                  0,  0x60},
  {"the BPM Rush clock",                 "41 57 48 83 EC 40 0F 29 74 24 20 0F 28 F1 48 89 5C 24 50 48 89 74 24 60 48 8B F1 E8 ? ? ? ? 45 33 FF 41 8B DF 39 9E ? ? ? ? 0F 8E",       {0x0187CD20, 0x019F09D0, 0x01974850}, "44 38 BE ? ? ? ? 74 ? 0F 28 C6 F3 0F 58 86 ? ? ? ? 0F 2F 05", {0x0187CDF1, 0x019F0AA1, 0x01974921}, 16, 0   },
};

static cheats_clock_fn_t g_clock_real[COUNTOF(g_clocks)];
static int32_t           g_clock_field[COUNTOF(g_clocks)];

static uint64_t
cheats_clock(int clock, void *self, float delta)
{
  int32_t field = g_clock_field[clock];

  if (!g_cheats.lock_battle_timer) {
    return g_clock_real[clock](self, delta);
  }

  if (field <= 0) {
    return g_clock_real[clock](self, 0.0f);
  }

  uint64_t result = g_clock_real[clock](self, delta);
  *(float *)((uint8_t *)self + field) = 0.001f;
  return result;
}

#define CHEATS_CLOCK_HOOK(N)                                                \
  static uint64_t __fastcall cheats_clock_hook_##N(void *self, float delta) \
  {                                                                         \
    return cheats_clock(N, self, delta);                                    \
  }

CHEATS_CLOCK_HOOK(0)
CHEATS_CLOCK_HOOK(1)
CHEATS_CLOCK_HOOK(2)
CHEATS_CLOCK_HOOK(3)
CHEATS_CLOCK_HOOK(4)
CHEATS_CLOCK_HOOK(5)

static void *const g_clock_hooks[COUNTOF(g_clocks)] = {
  (void *)cheats_clock_hook_0,
  (void *)cheats_clock_hook_1,
  (void *)cheats_clock_hook_2,
  (void *)cheats_clock_hook_3,
  (void *)cheats_clock_hook_4,
  (void *)cheats_clock_hook_5,
};

typedef int64_t(__fastcall *cheats_pause_menu_fn_t)(uobject_t *menu, uint8_t *items, char unknown);
#define CHEATS_PAUSE_ITEM_PHOTO_MODE 6

static cheats_pause_menu_fn_t g_pause_menu_real = NULL;

typedef void(__fastcall *cheats_tutorial_skip_tick_fn_t)(uobject_t *task, float delta);

static cheats_tutorial_skip_tick_fn_t g_tutorial_skip_tick_real = NULL;

typedef void(__fastcall *cheats_save_activate_fn_t)(uobject_t *action);
typedef void(__fastcall *cheats_save_complete_fn_t)(uobject_t *action, bool success);

static cheats_save_activate_fn_t g_save_activate_real = NULL;
static cheats_save_complete_fn_t g_save_complete      = NULL;

static bool
fname_is(fname_t name, str_t text)
{
  return unreal_fname_match_text(name, text, false, true);
}

static bool
uobject_class_is(uobject_t *obj, str_t cls_name)
{
  if (!obj || !obj->cls) {
    return false;
  }

  return fname_is(obj->cls->name, cls_name);
}

static bool
ufunc_is(ufunc_t *func, str_t func_name)
{
  if (!func) {
    return false;
  }

  return fname_is(func->name, func_name);
}

static bool
should_disable_tutorials(cheats_t *cheats)
{
  return cheats && cheats->inited && mod_manager_cfg_get_bool(&globals.mod_manager, cheats->cfg.disable_tutorials_h);
}

static bool
should_restore_jbox_music(cheats_t *cheats)
{
  return cheats && cheats->inited && mod_manager_cfg_get_bool(&globals.mod_manager, cheats->cfg.restore_jbox_h);
}

static bool
jbox_play_music(jbox_controller_t *controller, jbox_state_t state)
{
  ASSERT(controller != NULL);
  ASSERT(unreal_uobject_is_valid((uobject_t *)controller));

  if (!g_cheats.jbox.play_music) {
    return false;
  }

  controller->repeat_mode     = state.repeat_mode;
  controller->shuffle_enabled = state.shuffle_enabled;

  fgameplay_tag_t product_id = {
    .tag_name = state.product_id,
  };

  return g_cheats.jbox.play_music(controller, &product_id, false);
}

static void
cheats_save_jbox_state(jbox_state_t *state, str_t state_path)
{
  if (str_is_empty(state_path)) {
    return;
  }

  temp_t tmp = temp_begin();
  {
    str_list_t lines = {0};
    {
      str_t product_id = unreal_fname_to_str(state->product_id, tmp.alloc);

      str_list_push_str    (tmp.alloc, &lines, STR_LIT("[state]"));
      str_list_push_str_fmt(tmp.alloc, &lines, "product_id      = %.*s", STR_ARG(product_id));
      str_list_push_str_fmt(tmp.alloc, &lines, "playback_state  = %d", state->playback_state);
      str_list_push_str_fmt(tmp.alloc, &lines, "repeat_mode     = %d", state->repeat_mode);
      str_list_push_str_fmt(tmp.alloc, &lines, "shuffle_enabled = %s", BOOL_AS_STR(state->shuffle_enabled));
    }
    file_write_lines(lines, state_path);
  }
  temp_end(tmp);
}

static void
cheats_load_jbox_state(jbox_state_t *state, str_t state_path)
{
  if (str_is_empty(state_path) || !file_exists(state_path)) {
    return;
  }

  mem_set(state, 0, sizeof(*state));

  temp_t tmp = temp_begin();
  {
    str_t text = file_read_all(state_path, tmp.alloc);
    if (!str_is_empty(text)) {
      str_array_t        lines    = ini_split_lines(tmp.alloc, text);
      ini_section_list_t sections = ini_parse_sections(tmp.alloc, lines);
      for (ini_section_t *section = sections.first; section; section = section->next) {
        if (str_equal_icase(section->name, STR_LIT("state"))) {
          for (str_node_t *node = section->lines.first; node; node = node->next) {
            str_t key   = {0};
            str_t value = {0};
            if (!ini_parse_kv(node->str, &key, &value)) {
              continue;
            }

            if (str_equal_icase(key, STR_LIT("product_id"))) {
              state->product_id = unreal_fname_from_str(value, FNAME_FIND);
            } else if (str_equal_icase(key, STR_LIT("playback_state"))) {
              str_parse_u8(value, &state->playback_state);
              state->playback_state = CLAMP(state->playback_state, JBOX_PLAYBACK_STOPPED, JBOX_PLAYBACK_PAUSED);
            } else if (str_equal_icase(key, STR_LIT("repeat_mode"))) {
              str_parse_u8(value, &state->repeat_mode);
              state->repeat_mode = CLAMP(state->repeat_mode, JBOX_REPEAT_MODE_OFF, JBOX_REPEAT_MODE_SONG);
            } else if (str_equal_icase(key, STR_LIT("shuffle_enabled"))) {
              state->shuffle_enabled = str_parse_bool(value, false);
            }
          }
        }
      }
    }
  }
  temp_end(tmp);
}

static void
cheats_on_jbox_controller_create(uobject_t *obj, int32_t idx, void *user)
{
  (void)idx;
  (void)user;

  cheats_t *cheats = &g_cheats;

  if (obj && obj->cls && unreal_fname_equal(obj->cls->name, cheats->jbox.controller_cls_name, true) && !unreal_uobject_is_default(obj)) {
    cheats->jbox.controller           = (jbox_controller_t *)obj;
    cheats->jbox.should_restore_state = true;
  }
}

static void
cheats_on_jbox_controller_delete(uobject_t *obj, int32_t idx, void *user)
{
  (void)idx;
  (void)user;

  cheats_t *cheats = &g_cheats;

  if (cheats->jbox.controller && cheats->jbox.controller == (jbox_controller_t *)obj) {
    cheats->jbox.controller           = NULL;
    cheats->jbox.in_arcade_mode       = false;
    cheats->jbox.should_restore_state = false;
  }
}

static void MOD_CALL
cheats_cmd_gears(mod_handle_t h, str_t name, str_t args, void *user);
static void MOD_CALL
cheats_cmd_give(mod_handle_t h, str_t name, str_t args, void *user);
static void MOD_CALL
cheats_cmd_teleport(mod_handle_t h, str_t name, str_t args, void *user);
static void MOD_CALL
cheats_cmd_unstuck(mod_handle_t h, str_t name, str_t args, void *user);
static void MOD_CALL
cheats_cmd_freecam(mod_handle_t h, str_t name, str_t args, void *user);
static void MOD_CALL
cheats_cmd_wear(mod_handle_t h, str_t name, str_t args, void *user);
static void MOD_CALL
cheats_cmd_unlock(mod_handle_t h, str_t name, str_t args, void *user);
static int64_t __fastcall
cheats_pause_menu_hook(uobject_t *menu, uint8_t *items, char unknown);
static bool
cheats_call_set(uobject_t *self, str_t func, str_t param, int64_t value);
static void
cheats_toggle_free_camera(cheats_t *cheats);
static void
cheats_end_tutorial_task(uobject_t *task);
static bool
cheats_scan_inventory(cheats_t *cheats);
static uobject_t *
cheats_player_controller(cheats_t *cheats);
static bool
cheats_call_bool(uobject_t *self, str_t func);
static void __fastcall
cheats_tutorial_skip_tick_hook(uobject_t *task, float delta);
static void __fastcall
cheats_save_activate_hook(uobject_t *action);
static bool
cheats_skip_autosave(uobject_t *action);
static float __fastcall
cheats_add_health_hook(uobject_t *damage, float value);
static void __fastcall
cheats_end_battle_hook(uobject_t *manager, bool skip_result);
static void __fastcall
cheats_rhythm_meter_hook(uobject_t *manager, uint8_t type, float amount);
static void
cheats_update_undead(cheats_t *cheats);
static void
cheats_free_camera_view(cheats_t *cheats, ufunc_t *func, void *params);
static void
cheats_init_battle(mod_handle_t h, cheats_t *cheats);

static bool MOD_CALL
cheats_init(mod_handle_t h)
{
  cheats_t *cheats = &g_cheats;
  mem_zero(cheats, sizeof(*cheats));

  cheats->perm = arena_allocator(mod_get_perm(h));
  ASSERT(cheats->perm.data != NULL);

  cheats->cfg.disable_tutorials_h     = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_DISABLE_TUTORIALS));
  cheats->cfg.restore_jbox_h          = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_RESTORE_JUKEBOX));
  cheats->cfg.hideout_photo_mode_h    = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_HIDEOUT_PHOTO_MODE));
  cheats->cfg.skip_tutorials_h        = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_SKIP_TUTORIALS));
  cheats->cfg.disable_autosaves_h     = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_DISABLE_AUTOSAVES));
  cheats->cfg.free_camera_keybind_h   = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_FREE_CAMERA_KEYBIND));
  cheats->cfg.enable_infinite_jumps_h = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_ENABLE_INFINITE_JUMPS));
  cheats->cfg.infinite_dash_h         = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_INFINITE_DASH));
  cheats->cfg.god_mode_h              = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_GOD_MODE));
  cheats->cfg.infinite_health_h       = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_INFINITE_HEALTH));
  cheats->cfg.infinite_reverb_h       = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_INFINITE_REVERB));
  cheats->cfg.score_multiplier_h      = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_SCORE_MULTIPLIER));
  cheats->cfg.player_damage_h         = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_PLAYER_DAMAGE));
  cheats->cfg.enemy_damage_h          = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_ENEMY_DAMAGE));
  cheats->cfg.lock_battle_timer_h     = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_LOCK_BATTLE_TIMER));
  cheats->cfg.perfect_accuracy_h      = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_PERFECT_ACCURACY));
  cheats->cfg.enemy_health_h          = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_ENEMY_HEALTH));
  cheats->cfg.rhythm_rank_h           = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_RHYTHM_RANK));
  cheats->cfg.free_camera_speed_h     = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_FREE_CAMERA_SPEED));
  cheats->cfg.free_camera_fov_h       = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_FREE_CAMERA_FOV));

  cheats->score_multiplier         = 1.0f;
  cheats->player_damage_multiplier = 1.0f;
  cheats->enemy_damage_multiplier  = 1.0f;
  cheats->enemy_health_multiplier  = 1.0f;
  cheats->rhythm_rank_multiplier   = 1.0f;

  cheats_init_battle(h, cheats);

  /* the offsets are read from the code that uses them: or byte [rdi+air], 1, comiss xmm7, [rbx+cooldown] and inc dword [rbx+chain] */
  void           *air_dash          = NULL;
  void           *dash_cooldown     = NULL;
  void           *dash_chain        = NULL;
  sigscan_entry_t air_dash_sig      = SIG_ENTRY_DIRECT(air_dash,      "0F B6 87 ? ? ? ? 80 8F ? ? ? ? 01 24 CF 0C 4C",                                                    0x02143C4C, 0x020C752C, 0x01FD8E4C);
  sigscan_entry_t dash_cooldown_sig = SIG_ENTRY_DIRECT(dash_cooldown, "0F 57 FF 0F 2F BB ? ? ? ? 0F 82 ? ? ? ? 80 A3",                                                    0x02142176, 0x020C5A56, 0x01FD7366);
  sigscan_entry_t dash_chain_sig    = SIG_ENTRY_DIRECT(dash_chain,    "FF 83 ? ? ? ? 48 8B CB E8 ? ? ? ? 48 8B 16 48 8B C8 E8 ? ? ? ? 84 C0 74 ? 8B 83 ? ? ? ? 83 F8 04", 0x0214297A, 0x020C625A, 0x01FD7B83);

  if (mod_sigscan(&air_dash_sig) == SIG_ERR_OK && air_dash_sig.result_addr) {
    cheats->air_dash_offset = *(int32_t *)((uint8_t *)air_dash_sig.result_addr + 9);
  }

  if (mod_sigscan(&dash_cooldown_sig) == SIG_ERR_OK && dash_cooldown_sig.result_addr) {
    cheats->dash_cooldown_offset = *(int32_t *)((uint8_t *)dash_cooldown_sig.result_addr + 6);
  }

  mod_register_cmd(h, STR_LIT("cheats.gears"),    STR_LIT("[<amount> | +<amount>]: show or change the gears"), cheats_cmd_gears, NULL);
  mod_register_cmd(h, STR_LIT("cheats.give"),     STR_LIT("<item tag> [count]: give an item, e.g. Variable.LifeTank"), cheats_cmd_give, NULL);
  mod_register_cmd(h, STR_LIT("cheats.teleport"), STR_LIT("<checkpoint>: load the save at a checkpoint, e.g. ST02_CP0010"), cheats_cmd_teleport, NULL);
  mod_register_cmd(h, STR_LIT("cheats.freecam"),  STR_LIT("turn the free camera on or off"), cheats_cmd_freecam, NULL);
  mod_register_cmd(h, STR_LIT("cheats.wear"),     STR_LIT("wear a costume: cheats.wear <Inventory.Costume tag>"), cheats_cmd_wear, NULL);
  mod_register_cmd(h, STR_LIT("cheats.unstuck"),  STR_LIT("give the controls back when the player is stuck"), cheats_cmd_unstuck, NULL);
  mod_register_cmd(h, STR_LIT("cheats.unlock"),   STR_LIT("<everything | arcade>: unlock everything, or the arcade only"), cheats_cmd_unlock, NULL);

  if (mod_sigscan(&dash_chain_sig) == SIG_ERR_OK && dash_chain_sig.result_addr) {
    cheats->dash_chain_offset = *(int32_t *)((uint8_t *)dash_chain_sig.result_addr + 2);
  }

  if (!cheats->air_dash_offset || !cheats->dash_cooldown_offset || !cheats->dash_chain_offset) {
    LOG_WARN("cheats: the dash code was not found, infinite dash is off");
  }

  void           *set_flag     = NULL;
  sigscan_entry_t set_flag_sig = SIG_ENTRY_DIRECT(set_flag, "4C 8B DC 4D 89 43 18 53 41 57 48 83 EC 68 0F B6 C2 49 8B D9 45 0F B7 D0 4C 8B F9 49 89 6B 08", 0x020495B0, 0x01ED5570, 0x01FCB4B0);

  if (mod_sigscan(&set_flag_sig) == SIG_ERR_OK && set_flag_sig.result_addr) {
    cheats->set_flag = (cheats_set_flag_fn_t)set_flag_sig.result_addr;
  } else {
    LOG_WARN("cheats: the game flag setter was not found, some unlocks are off");
  }

  void *jbox_play_music_addr = NULL;
  sigscan_entry_t jbox_play_music_sig = SIG_ENTRY_DIRECT(jbox_play_music_addr, "48 89 5C 24 ? 48 89 7C 24 ? 41 56 48 83 EC ? 4C 8B F2 48 8B F9", 0x01784340, 0x018F8040, 0x0187BD80);
  mod_sigscan(&jbox_play_music_sig);
  cheats->jbox.play_music = jbox_play_music_addr;

  void           *equip_create      = NULL;
  void           *equip_release     = NULL;
  void           *equip             = NULL;
  sigscan_entry_t equip_create_sig  = SIG_ENTRY_DIRECT(equip_create,  "40 57 48 81 EC 80 00 00 00 48 83 B9",                                                  0x0D020710, 0x01FFB0B0, 0x01F7C9B0);
  sigscan_entry_t equip_release_sig = SIG_ENTRY_DIRECT(equip_release, "40 53 48 83 EC 20 48 8B D9 48 8B 89 ? ? ? ? 48 85 C9 74 ? 80 B9 ? ? ? ? ? 75 ? 80 B9", 0x01E898A0, 0x01FFAE30, 0x01F7C730);
  sigscan_entry_t equip_sig         = SIG_ENTRY_DIRECT(equip,         "4C 89 44 24 ? 48 89 4C 24 ? 55 41 55 41 56",                                           0x01E92FF0, 0x02004A10, 0x01F862F0);

  if (mod_sigscan(&equip_create_sig) == SIG_ERR_OK && mod_sigscan(&equip_release_sig) == SIG_ERR_OK && mod_sigscan(&equip_sig) == SIG_ERR_OK) {
    cheats->equip_create  = (cheats_equip_controller_fn_t)equip_create_sig.result_addr;
    cheats->equip_release = (cheats_equip_controller_fn_t)equip_release_sig.result_addr;
    cheats->equip         = (cheats_equip_fn_t)equip_sig.result_addr;
  } else {
    LOG_WARN("cheats: the costume shop's equip code was not found, costumes can not be worn from here");
  }

  void           *equip_attack     = NULL;
  sigscan_entry_t equip_attack_sig = SIG_ENTRY_DIRECT(equip_attack, "48 89 5C 24 08 48 89 7C 24 10 4C 8B 89 ? ? ? ? 48 8B FA 48 63 81 ? ? ? ? 48 8B D9 4D 8D 1C C1 4D 3B CB 74 ? 4C 8B 12 66 0F 1F 44 00 00 49 8B 01 4C 39 50 28 74", 0x01E92A70, 0x02004490, 0x01F85D70);

  if (cheats->equip_create && mod_sigscan(&equip_attack_sig) == SIG_ERR_OK) {
    cheats->equip_attack = (cheats_equip_attack_fn_t)equip_attack_sig.result_addr;
  } else {
    LOG_WARN("cheats: the store's special attack slots were not found, special attacks can not be equipped from here");
  }

  void           *save_activate     = NULL;
  void           *save_complete     = NULL;
  sigscan_entry_t save_activate_sig = SIG_ENTRY_DIRECT(save_activate, "40 53 56 57 48 83 EC 30 48 89 CE", 0x0D7264B0);
  sigscan_entry_t save_complete_sig = SIG_ENTRY_DIRECT(save_complete, "48 89 5C 24 ? 57 48 83 EC 20 48 83 79 ? ? 0F B6 FA 48 8B D9 74 ? 48 8B 49 ? E8 ? ? ? ? 48 85 C0 74 ? 48 8B C8 E8 ? ? ? ? 4C 8B C0 48 85 C0 74 ? 8B 40 ? 3B 05 ? ? ? ? 7D ? 99 0F B7 D2 03 C2", 0x020348B0, 0x0219F260, 0x02123520);

  if (mod_sigscan(&save_complete_sig) == SIG_ERR_OK && save_complete_sig.result_addr) {
    g_save_complete = (cheats_save_complete_fn_t)save_complete_sig.result_addr;
  }

  if (g_save_complete &&
      mod_sigscan(&save_activate_sig) == SIG_ERR_OK &&
      save_activate_sig.result_addr &&
      (!mod_hook_create(h, save_activate_sig.result_addr, (void *)cheats_save_activate_hook, (void **)&g_save_activate_real) ||
       !mod_hook_enable(h, save_activate_sig.result_addr))) {
    g_save_activate_real = NULL;
  }

  if (!g_save_complete) {
    LOG_WARN("cheats: the game's save code was not found, autosaves can not be turned off");
  }

  void           *tutorial_skip     = NULL;
  sigscan_entry_t tutorial_skip_sig = SIG_ENTRY_DIRECT(tutorial_skip, "40 55 56 48 8D 6C 24 ? 48 81 EC E8 00 00 00 0F B6 81", 0x01B3F8F0, 0x01CB2930, 0x01C373B0);

  if (mod_sigscan(&tutorial_skip_sig) != SIG_ERR_OK || !tutorial_skip_sig.result_addr ||
      !mod_hook_create(h, tutorial_skip_sig.result_addr, (void *)cheats_tutorial_skip_tick_hook, (void **)&g_tutorial_skip_tick_real) ||
      !mod_hook_enable(h, tutorial_skip_sig.result_addr)) {
    LOG_WARN("cheats: the tutorial skip question was not found, tutorials can not be skipped");
  }

  void           *pause_menu     = NULL;
  sigscan_entry_t pause_menu_sig = SIG_ENTRY_DIRECT(pause_menu, "48 8B C4 44 88 40 18 48 89 48 08 57 48 81 EC 80 00 00 00 48 89 58 10 48 8B F9 4C 89 60 E0 45 0F B6 E0", 0x01E06B00, 0x01F784E0, 0x01EF9A10);

  if (mod_sigscan(&pause_menu_sig) != SIG_ERR_OK || !pause_menu_sig.result_addr ||
      !mod_hook_create(h, pause_menu_sig.result_addr, (void *)cheats_pause_menu_hook, (void **)&g_pause_menu_real) ||
      !mod_hook_enable(h, pause_menu_sig.result_addr)) {
    LOG_WARN("cheats: the pause menu was not found, photo mode in the hideout is off");
  }

  cheats->jbox.state_path = path_join(cheats->perm, mod_get_mod_dir(h), STR_LIT("jukebox_state.ini"));
  cheats_load_jbox_state(&cheats->jbox.saved_state, cheats->jbox.state_path);

  cheats->jbox.controller_cls_name = unreal_fname_from_str(STR_LIT("JukeBoxController_BP_C"), FNAME_FIND);

  mod_register_uobject_listener(h, UOBJECT_LISTENER_KIND_CREATE, cheats_on_jbox_controller_create, NULL);
  mod_register_uobject_listener(h, UOBJECT_LISTENER_KIND_DELETE, cheats_on_jbox_controller_delete, NULL);

  uclass_t *jbox_controller_cls = unreal_uclass_find(STR_LIT("JukeBoxController_BP_C"), false, true);
  if (jbox_controller_cls) {
    cheats->jbox.controller = (jbox_controller_t *)unreal_uobject_find_first_of(jbox_controller_cls);
    if (cheats->jbox.controller) {
      cheats->jbox.should_restore_state = true;
    }
  }

  cheats->inited = true;
  return true;
}

static void MOD_CALL
cheats_deinit(mod_handle_t h)
{
  (void)h;

  cheats_t *cheats = &g_cheats;
  mem_zero(cheats, sizeof(*cheats));
}

static bool
cheats_process_event_pre(mod_handle_t h, uobject_t *self, ufunc_t *func, void *params)
{
  (void)h;
  (void)self;

  bool should_consume = false;

  cheats_t *cheats = &g_cheats;

  if (cheats->free_camera_on && ufunc_is(func, STR_LIT("Blueprint_StartToLeaveMap"))) {
    cheats_toggle_free_camera(cheats);
  }

  if (should_disable_tutorials(cheats) && ufunc_is(func, STR_LIT("WidgetAnimationEvt_OpenAnimation_K2Node_WidgetAnimationEvent"))) {
    should_consume = true;
  }

  if (mod_manager_cfg_get_bool(&globals.mod_manager, cheats->cfg.enable_infinite_jumps_h)) {
    if (func && unreal_fname_match_text(func->name, STR_LIT("CanJumpInternal"), false, true)) {
      *((uint8_t *)params) = 1;
      should_consume = true;
    }
  }

  return should_consume;
}

static void
cheats_process_event_post(mod_handle_t h, uobject_t *self, ufunc_t *func, void *params, bool consumed)
{
  (void)h;
  (void)params;
  (void)consumed;

  cheats_t *cheats = &g_cheats;

  if (cheats->free_camera_on && self == unreal_fweak_object_resolve(cheats->free_camera_weak) && ufunc_is(func, STR_LIT("BlueprintModifyCamera"))) {
    cheats_free_camera_view(cheats, func, params);
  }

  if (should_disable_tutorials(cheats) && uobject_class_is(self, STR_LIT("DrawNewTutorial_UI_C")) && ufunc_is(func, STR_LIT("Construct"))) {
    cheats->tutorial_close_ticks = 2;
  }

  if (ufunc_is(func, STR_LIT("OnEndTutorialTalk")) && uobject_class_is(self, STR_LIT("ChipPageBase_UI_C"))) {
    unreal_fweak_object_from_object(self, &cheats->chip_store_weak);
    cheats->chip_store_talk_end_us = time_now_us();
  }

  if (should_restore_jbox_music(cheats)) {
    if (uobject_class_is(self, STR_LIT("SM_Arcade_BP_C"))) {
      if (ufunc_is(func, STR_LIT("OnNotifyBegin_59884126489B8A771076CBBF9EB59637"))) {
        cheats->jbox.in_arcade_mode = true;
      } else if (ufunc_is(func, STR_LIT("OnCloseArcadeMenu_855C3BCC4FA558B3F4D02C834A70C17B"))) {
        cheats->jbox.in_arcade_mode       = false;
        cheats->jbox.should_restore_state = true;
      }
    }
  }
}

static bool
cheats_ufunction_invoke_pre(mod_handle_t h, ufunc_t *func, uobject_t *self, fframe_t *stack, void *result)
{
  (void)h;
  (void)result;

  if (g_save_activate_real || !ufunc_is(func, STR_LIT("Activate")) || !uobject_class_is(self, STR_LIT("HbkSaveGameBlueprintAsyncSaveGame")) || !cheats_skip_autosave(self)) {
    return false;
  }

  if (stack && stack->code) {
    stack->code += 1;
  }
  return true;
}

static void
cheats_ufunction_invoke_post(mod_handle_t h, ufunc_t *func, uobject_t *self, fframe_t *stack, void *result, bool consumed)
{
  (void)h;
  (void)stack;
  (void)result;
  (void)consumed;

  cheats_t *cheats = &g_cheats;

  if (should_disable_tutorials(cheats)) {
    if (uobject_class_is(self, STR_LIT("HbkShowNewTutorialTask")) && ufunc_is(func, STR_LIT("Activate"))) {
      cheats_end_tutorial_task(self);
      return;
    }
  }
}

/* Some tutorials are started from the game's code, where Activate is not seen, but every
 * pop-up builds a DrawNewTutorial_UI_C. Then the tasks showing a tutorial are ended a tick
 * later, as if the player closed it. A task shows something while this byte is set. */
#define CHEATS_TUTORIAL_TASK_SHOWING_OFFSET 0xAC

static void
cheats_end_tutorial_task(uobject_t *task)
{
  ufunc_t *end = unreal_ustruct_find_func((ustruct_t *)task->cls, STR_LIT("OnDisplayEndClear"));
  if (end) {
    unreal_process_event(task, end, NULL);
  }
}

/* The other tutorial tasks have no showing byte and stay around once closed, so the ones closed here are remembered.
 * They take the player's control away while shown. */
static const struct {
  const char *task;
  const char *close;
} g_tutorial_tasks[] = {
  {"HbkShowTutorialTask",           "OnDisplayEndTutorial"},
  {"HbkShowTutorialTaskWithTime",   "OnDisplayEndTutorial"},
  {"HbkShowNewTutorialProcessTask", "OnDisplayEndClear"   },
};

static bool
cheats_is_item_tutorial(uobject_t *obj)
{
  return uobject_class_is(obj, STR_LIT("HbkTakeItemTutorialTask"));
}

static bool
cheats_remember_closed(cheats_t *cheats, uobject_t *obj)
{
  for (int i = 0; i < COUNTOF(cheats->closed_tutorials); ++i) {
    if (cheats->closed_tutorials[i] == obj) {
      return false;
    }
  }

  cheats->closed_tutorials[cheats->closed_tutorial_next] = obj;
  cheats->closed_tutorial_next = (cheats->closed_tutorial_next + 1) % COUNTOF(cheats->closed_tutorials);
  return true;
}

static bool
cheats_close_other_tutorial(cheats_t *cheats, uobject_t *obj)
{
  for (int i = 0; i < COUNTOF(g_tutorial_tasks); ++i) {
    if (!uobject_class_is(obj, str_from_cstr(g_tutorial_tasks[i].task))) {
      continue;
    }

    ufunc_t *close = unreal_ustruct_find_func((ustruct_t *)obj->cls, str_from_cstr(g_tutorial_tasks[i].close));
    if (!close) {
      return false;
    }

    if (!cheats_remember_closed(cheats, obj)) {
      return false;
    }

    unreal_process_event(obj, close, NULL);
    return true;
  }

  return false;
}

static void
cheats_close_shown_tutorials(void)
{
  cheats_t  *cheats     = &g_cheats;
  int        closed     = 0;
  int        count      = unreal_uobject_array_count();
  bool       locked_out = cheats_call_bool(cheats_player_controller(cheats), STR_LIT("IsInhibitControl"));
  bool       shown_new  = false;
  uobject_t *items[4];
  int        item_count = 0;

  for (int idx = 0; idx < count; ++idx) {
    uobject_t *obj = unreal_uobject_array_get_obj(idx);
    if (!obj || !obj->cls || (obj->obj_flags & RF_CLASS_DEFAULT_OBJECT) || !unreal_uobject_is_valid(obj)) {
      continue;
    }

    if (cheats_is_item_tutorial(obj)) {
      if (item_count < COUNTOF(items)) {
        items[item_count++] = obj;
      }
      continue;
    }

    if (!uobject_class_is(obj, STR_LIT("HbkShowNewTutorialTask"))) {
      closed += locked_out && cheats_close_other_tutorial(cheats, obj);
      continue;
    }

    if (((ustruct_t *)obj->cls)->props_size <= CHEATS_TUTORIAL_TASK_SHOWING_OFFSET ||
        ((const uint8_t *)obj)[CHEATS_TUTORIAL_TASK_SHOWING_OFFSET] == 0) {
      continue;
    }

    cheats_end_tutorial_task(obj);
    shown_new = true;
    closed += 1;
  }

  ufunc_t *close_item = item_count > 0 ? unreal_ustruct_find_func((ustruct_t *)items[0]->cls, STR_LIT("OnCloseTutorial")) : NULL;
  for (int i = 0; i < item_count && close_item && locked_out; ++i) {
    if (cheats_remember_closed(cheats, items[i]) && !shown_new) {
      unreal_process_event(items[i], close_item, NULL);
      closed += 1;
    }
  }

  LOG_INFO("tutorial pop-up: %d task(s) ended", closed);
}

static uobject_t *
cheats_find_live(str_t class_name)
{
  uclass_t *cls = unreal_uclass_find(class_name, false, true);
  if (!cls) {
    return NULL;
  }

  for (int i = 0, count = unreal_uobject_array_count(); i < count; ++i) {
    uobject_t *obj = unreal_uobject_array_get_obj(i);

    if (obj && unreal_uobject_is_a(obj, cls) && !unreal_uobject_is_default(obj) && unreal_uobject_is_valid(obj)) {
      return obj;
    }
  }

  return NULL;
}

static uobject_t *
cheats_player_manager(cheats_t *cheats)
{
  if (cheats->player_manager && unreal_uobject_is_valid(cheats->player_manager)) {
    return cheats->player_manager;
  }

  cheats->player_manager = NULL;

  /* the object array is long: it is looked through at most once a second */
  double now = (double)time_now_us() / 1e6;
  if (now - cheats->player_manager_search_time < 1.0) {
    return NULL;
  }

  cheats->player_manager_search_time = now;

  cheats->player_manager = cheats_find_live(STR_LIT("HbkPlayerCharacterManager"));
  return cheats->player_manager;
}

typedef struct cheats_call_s cheats_call_t;
struct cheats_call_s {
  uobject_t *self;
  ufunc_t   *func;
  uint8_t    params[128];
};

static bool
cheats_call_begin(cheats_call_t *call, uobject_t *self, str_t name)
{
  mem_zero(call, sizeof(*call));
  call->self = self;
  call->func = self && self->cls ? unreal_ustruct_find_func((ustruct_t *)self->cls, name) : NULL;
  return call->func && call->func->params_size <= sizeof(call->params);
}

static void *
cheats_call_param(cheats_call_t *call, str_t name)
{
  fprop_t *prop = unreal_ustruct_find_prop((ustruct_t *)call->func, name);
  return prop ? call->params + prop->offset_internal : NULL;
}

static void
cheats_call(cheats_call_t *call)
{
  unreal_process_event(call->self, call->func, call->params);
}

static uobject_t *
cheats_player_character(cheats_t *cheats)
{
  cheats_call_t call;
  if (!cheats_call_begin(&call, cheats_player_manager(cheats), STR_LIT("GetCurrentPlayerCharacter"))) {
    return NULL;
  }

  cheats_call(&call);

  uobject_t **player = cheats_call_param(&call, STR_LIT("ReturnValue"));
  return player && *player && unreal_uobject_is_valid(*player) ? *player : NULL;
}

/* -1 when there is no player (title screen, loading) */
static int
cheats_get_money(cheats_t *cheats)
{
  if (!cheats_player_character(cheats)) {
    return -1;
  }

  cheats_call_t call;
  if (!cheats_call_begin(&call, cheats_player_manager(cheats), STR_LIT("GetMoney"))) {
    return -1;
  }

  cheats_call(&call);

  int32_t *money = cheats_call_param(&call, STR_LIT("ReturnValue"));
  return money ? *money : -1;
}

static void
cheats_set_money(cheats_t *cheats, int64_t money)
{
  cheats_call_t call;
  if (!cheats_call_begin(&call, cheats_player_manager(cheats), STR_LIT("SetMoney"))) {
    return;
  }

  int32_t *new_money = cheats_call_param(&call, STR_LIT("NewMoney"));
  if (new_money) {
    *new_money = (int32_t)CLAMP(money, 0, 99999999);
    cheats_call(&call);
    LOG_INFO("cheats: gears set to %d", *new_money);
  }
}

static bool
cheats_give_item(cheats_t *cheats, cheats_item_t *item, int count)
{
  uobject_t    *player = cheats_player_character(cheats);
  cheats_call_t call;

  if (!player || !cheats_call_begin(&call, cheats_player_manager(cheats), STR_LIT("PlayerTakeItem"))) {
    return false;
  }

  uobject_t      **context = cheats_call_param(&call, STR_LIT("WorldContextObject"));
  fgameplay_tag_t *id      = cheats_call_param(&call, STR_LIT("InventoryId"));
  int32_t         *amount  = cheats_call_param(&call, STR_LIT("Count"));
  bool            *taken   = cheats_call_param(&call, STR_LIT("ReturnValue"));

  if (!context || !id || !amount) {
    return false;
  }

  *context = player;
  *id      = item->id;
  *amount  = count;
  cheats_call(&call);

  LOG_INFO("cheats: gave %d x %.*s (%.*s)", count, STR_ARG(item->name), STR_ARG(item->tag));
  return !taken || *taken;
}

/* The dodge cooldown never runs and the air dash is never used up. On the beat, the third dodge of a
 * chain is refused: the chain is kept at its start. */
static void
cheats_infinite_dash(cheats_t *cheats)
{
  if (cheats->dash_cooldown_offset <= 0 || cheats->dash_chain_offset <= 0 || cheats->air_dash_offset <= 0) {
    return;
  }

  uobject_t *player = cheats_player_character(cheats);
  int32_t end = MAX_VAL(MAX_VAL(cheats->dash_cooldown_offset, cheats->dash_chain_offset) + 4, cheats->air_dash_offset + 1);
  if (!player || ((ustruct_t *)player->cls)->props_size < end) {
    return;
  }

  uint8_t *bytes    = (uint8_t *)player;
  float   *cooldown = (float *)(bytes + cheats->dash_cooldown_offset);

  int32_t *chain    = (int32_t *)(bytes + cheats->dash_chain_offset);

  if (*cooldown > 0.0f) {
    *cooldown = 0.0f;
  }

  if (*chain > 0) {
    *chain = 0;
  }

  bytes[cheats->air_dash_offset] &= (uint8_t)~1u;
}

static str_t
cheats_text(ftext_t *text, allocator_t alloc)
{
  if (!text || !text->text_data.obj) {
    return STR_NULL;
  }

  itext_data_t *data = text->text_data.obj;
  if (!data->vtable || !data->vtable->get_display_string) {
    return STR_NULL;
  }

  fstring_t *display = data->vtable->get_display_string(data);
  return display ? unreal_fstring_to_str(*display, alloc) : STR_NULL;
}

static int
cheats_item_compare(const void *a, const void *b)
{
  const cheats_item_t *x = a;
  const cheats_item_t *y = b;

  if (x->category != y->category) {
    return x->category - y->category;
  }

  return str_compare(x->tag, y->tag, 0);
}

/* every item the game knows: the inventory data asset maps each tag to its class, which names it */
static void
cheats_load_items(cheats_t *cheats)
{
  if (cheats->items) {
    return;
  }

  uobject_t *asset = cheats_find_live(STR_LIT("HbkInventoryDataAsset"));
  if (!asset) {
    return;
  }

  fprop_map_t *prop = (fprop_map_t *)unreal_ustruct_find_prop((ustruct_t *)asset->cls, STR_LIT("InventoryMap"));
  if (!prop) {
    return;
  }

  void   *map   = (uint8_t *)asset + prop->base.offset_internal;
  int32_t count = unreal_map_num(map, prop);
  int32_t max   = unreal_map_max_index(map, prop);
  if (count <= 0 || max <= 0) {
    return;
  }

  cheats->items      = ALLOCATOR_ALLOC_ARRAY_ZERO(cheats->perm, cheats_item_t, count);
  cheats->item_count = 0;

  for (int32_t i = 0; i < max && cheats->item_count < count; ++i) {
    const fgameplay_tag_t *key   = unreal_map_get_key(map, prop, i);
    uclass_t             **value = unreal_map_get_value(map, prop, i);
    if (!key || !value) {
      continue;
    }

    cheats_item_t item = {
      .id       = *key,
      .tag      = unreal_fname_to_str(key->tag_name, cheats->perm),
      .category = -1,
    };

    for (int c = 0; c < COUNTOF(g_item_categories); ++c) {
      if (str_has_prefix(item.tag, str_from_cstr(g_item_categories[c].prefix), 0)) {
        item.category = c;
      }
    }

    if (item.category < 0) {
      continue;
    }

    uobject_t *cdo   = *value ? (*value)->cdo : NULL;
    fprop_t   *name  = cdo ? unreal_ustruct_find_prop((ustruct_t *)cdo->cls, STR_LIT("InventoryObjectNameText")) : NULL;
    fprop_t   *store = cdo ? unreal_ustruct_find_prop((ustruct_t *)cdo->cls, STR_LIT("InventoryCategory")) : NULL;

    item.store = store ? *((uint8_t *)cdo + store->offset_internal) : 0;

    item.name = name ? cheats_text((ftext_t *)((uint8_t *)cdo + name->offset_internal), cheats->perm) : STR_NULL;
    if (str_is_empty(item.name)) {
      item.name = item.tag;
    }

    cheats->items[cheats->item_count++] = item;
  }

  qsort(cheats->items, (size_t)cheats->item_count, sizeof(cheats->items[0]), cheats_item_compare);

  cheats->item_slot_count = 1;
  while (cheats->item_slot_count < cheats->item_count * 2) {
    cheats->item_slot_count *= 2;
  }

  cheats->item_slots = ALLOCATOR_ALLOC_ARRAY_ZERO(cheats->perm, int32_t, cheats->item_slot_count);
  cheats->owned      = ALLOCATOR_ALLOC_ARRAY_ZERO(cheats->perm, int32_t, cheats->item_count);
  cheats->owned_at   = ALLOCATOR_ALLOC_ARRAY_ZERO(cheats->perm, cheats_owned_t, cheats->item_count);
  cheats->not_kept   = ALLOCATOR_ALLOC_ARRAY_ZERO(cheats->perm, bool, cheats->item_count);

  uint32_t mask = (uint32_t)cheats->item_slot_count - 1;
  for (int i = 0; i < cheats->item_count; ++i) {
    uint32_t at = unreal_fname_hash(cheats->items[i].id.tag_name) & mask;
    while (cheats->item_slots[at]) {
      at = (at + 1) & mask;
    }

    cheats->item_slots[at] = i + 1;
  }

  LOG_INFO("cheats: %d items", cheats->item_count);
}

/* -1 when the game has no such item */
static int
cheats_item_find(cheats_t *cheats, fname_t tag)
{
  if (!cheats->item_slots) {
    return -1;
  }

  uint32_t mask = (uint32_t)cheats->item_slot_count - 1;
  for (uint32_t at = unreal_fname_hash(tag) & mask;; at = (at + 1) & mask) {
    int32_t slot = cheats->item_slots[at];

    if (!slot) {
      return -1;
    }

    if (unreal_fname_equal(cheats->items[slot - 1].id.tag_name, tag, false)) {
      return slot - 1;
    }
  }
}

static int
cheats_item_find_tag(cheats_t *cheats, str_t tag)
{
  cheats_load_items(cheats);
  return cheats_item_find(cheats, unreal_fname_from_str(tag, FNAME_FIND));
}

static void *
cheats_prop_ptr(void *container, ustruct_t *type, str_t name, fprop_t **out_prop)
{
  fprop_t *prop = container && type ? unreal_ustruct_find_prop(type, name) : NULL;

  if (out_prop) {
    *out_prop = prop;
  }

  return prop ? (uint8_t *)container + prop->offset_internal : NULL;
}

static uobject_t *
cheats_object_prop(uobject_t *obj, str_t name)
{
  uobject_t **value = obj ? cheats_prop_ptr(obj, (ustruct_t *)obj->cls, name, NULL) : NULL;
  return value && *value && unreal_uobject_is_valid(*value) ? *value : NULL;
}

static void *
cheats_struct_prop(void *container, ustruct_t *type, str_t name, ustruct_t **out_type)
{
  fprop_t *prop  = NULL;
  void    *value = cheats_prop_ptr(container, type, name, &prop);

  if (!value || unreal_fprop_get_kind(prop) != UNREAL_PROP_KIND_STRUCT) {
    return NULL;
  }

  *out_type = (ustruct_t *)((fprop_struct_t *)prop)->script_struct;
  return value;
}

static bool
cheats_call_bool(uobject_t *self, str_t func)
{
  cheats_call_t call;
  if (!cheats_call_begin(&call, self, func)) {
    return false;
  }

  cheats_call(&call);

  bool *value = cheats_call_param(&call, STR_LIT("ReturnValue"));
  return value && *value;
}

/* Super armor keeps the player from reacting to a hit. The reactions that break it (being blown off) are
 * emptied from the player's list while god mode is on, and put back after. */
static void
cheats_god_reactions(cheats_t *cheats, uobject_t *player, bool enable)
{
  cheats_call_t call;
  if (cheats_call_bool(player, STR_LIT("IsSuperArmor")) != enable && cheats_call_begin(&call, player, STR_LIT("SetSuperArmor"))) {
    bool *armor = cheats_call_param(&call, STR_LIT("SuperArmor"));

    if (armor) {
      *armor = enable;
      cheats_call(&call);
    }
  }

  bool                       same = cheats->god_player == player;
  fgameplay_tag_container_t *tags = cheats_prop_ptr(player, (ustruct_t *)player->cls, STR_LIT("OverReactionTags"), NULL);

  if (!tags) {
    return;
  }

  if (enable && (!same || tags->gameplay_tags.num > 0 || tags->parent_tags.num > 0)) {
    cheats->god_player           = player;
    unreal_fweak_object_from_object(player, &cheats->god_player_weak);
    cheats->god_reaction_tags    = tags->gameplay_tags.num;
    cheats->god_reaction_parents = tags->parent_tags.num;
    tags->gameplay_tags.num      = 0;
    tags->parent_tags.num        = 0;
  } else if (!enable && same) {
    /* the arrays still hold them */
    tags->gameplay_tags.num = MIN_VAL(cheats->god_reaction_tags, tags->gameplay_tags.max);
    tags->parent_tags.num   = MIN_VAL(cheats->god_reaction_parents, tags->parent_tags.max);
    cheats->god_player      = NULL;
  }
}

/* The damage component's correction list scales every hit to nothing (one entry, no tags, rate 0). The hits
 * are taken as usual otherwise, so parries work, and with super armor the player does not react to them. The
 * player also can not die and is kept at full health. */
static void
cheats_god_mode(cheats_t *cheats, bool enable)
{
  uobject_t *player = cheats_player_character(cheats);
  uobject_t *damage = cheats_object_prop(player, STR_LIT("HbkDamage"));
  if (!damage) {
    return;
  }

  /* a player from a level since left has nothing to put back */
  if (cheats->god_player && unreal_fweak_object_resolve(cheats->god_player_weak) != cheats->god_player) {
    cheats->god_player = NULL;
  }

  cheats_god_reactions(cheats, player, enable);
  cheats_update_undead(cheats);

  ustruct_t *type      = (ustruct_t *)damage->cls;
  fprop_t   *list_prop = NULL;
  float     *health    = cheats_prop_ptr(damage, type, STR_LIT("CurrentHealth"), NULL);
  float     *maximum   = cheats_prop_ptr(damage, type, STR_LIT("MaxHealth"), NULL);

  TARRAY(uint8_t) *list = cheats_prop_ptr(damage, type, STR_LIT("DamageCorrectionList"), &list_prop);

  /* set through the game's own setter, which copies the list */
  cheats_call_t call;
  if (list && unreal_fprop_get_kind(list_prop) == UNREAL_PROP_KIND_ARRAY && (enable ? list->num == 0 : list->num > 0) &&
      cheats_call_begin(&call, damage, STR_LIT("SetDamageCorrectionList"))) {
    fprop_t *inner = ((fprop_array_t *)list_prop)->inner;
    TARRAY(uint8_t) *param = cheats_call_param(&call, STR_LIT("InDamageCorrectionList"));
    uint8_t entry[128] = {0};

    if (param && inner && unreal_fprop_get_kind(inner) == UNREAL_PROP_KIND_STRUCT && inner->elem_size <= (int32_t)sizeof(entry)) {
      ustruct_t *entry_type = (ustruct_t *)((fprop_struct_t *)inner)->script_struct;
      uint8_t   *kind       = cheats_prop_ptr(entry, entry_type, STR_LIT("CorrectionType"), NULL);
      float     *rate       = cheats_prop_ptr(entry, entry_type, STR_LIT("CorrectionValue"), NULL);

      if (kind && rate) {
        *kind = 0; // EHbkDamageCorrectionType::Rate
        *rate = 0.0f;

        param->data = enable ? entry : NULL;
        param->num  = enable ? 1 : 0;
        param->max  = param->num;
        cheats_call(&call);
      }
    }
  }

  /* healed through the game, so the health bar follows */
  if (enable && health && maximum && *health < *maximum && cheats_call_begin(&call, damage, STR_LIT("AddHealth"))) {
    float *value = cheats_call_param(&call, STR_LIT("Value"));

    if (value) {
      *value = *maximum - *health;
      cheats_call(&call);
    }
  }

  cheats->god_mode_on = enable;
}

/* A new level has a new player: the gauge and the health bar of the last one stay valid for a while */
static void
cheats_check_hud_player(cheats_t *cheats)
{
  uobject_t *player = cheats_player_character(cheats);

  if (player != cheats->hud_player) {
    cheats->hud_player             = player;
    cheats->gauge                  = NULL;
    cheats->health_bar             = NULL;
    cheats->gauge_search_time      = 0.0;
    cheats->health_bar_search_time = 0.0;
  }
}

/* The HUD's health bar, which also draws the reverb gauge. Only the one on screen has a player: the others
 * (templates, widgets not shown) can not be updated. It is looked for at most once a second. */
static uobject_t *
cheats_health_bar(cheats_t *cheats)
{
  cheats_check_hud_player(cheats);

  if (cheats->health_bar && unreal_uobject_is_valid(cheats->health_bar)) {
    return cheats->health_bar;
  }

  cheats->health_bar = NULL;

  double now = (double)time_now_us() / 1e6;
  if (now - cheats->health_bar_search_time < 1.0) {
    return NULL;
  }

  cheats->health_bar_search_time = now;

  uclass_t *cls = unreal_uclass_find(STR_LIT("HbkHealthBarWidget"), false, true);
  for (int i = 0, count = cls ? unreal_uobject_array_count() : 0; i < count; ++i) {
    uobject_t    *obj = unreal_uobject_array_get_obj(i);
    cheats_call_t call;

    if (!obj || !unreal_uobject_is_a(obj, cls) || unreal_uobject_is_default(obj) || !unreal_uobject_is_valid(obj) ||
        !cheats_call_begin(&call, obj, STR_LIT("GetOwningPlayer"))) {
      continue;
    }

    cheats_call(&call);

    uobject_t **player = cheats_call_param(&call, STR_LIT("ReturnValue"));
    if (player && *player) {
      cheats->health_bar = obj;
      break;
    }
  }

  return cheats->health_bar;
}

/* the bar draws its own count of reverb bars, and fills them up to it once started */
static void
cheats_redraw_reverb(cheats_t *cheats, int bars)
{
  uobject_t    *bar   = cheats_health_bar(cheats);
  int32_t      *count = bar ? cheats_prop_ptr(bar, (ustruct_t *)bar->cls, STR_LIT("DeathblowGaugeNum"), NULL) : NULL;
  cheats_call_t call;

  if (count && cheats_call_begin(&call, bar, STR_LIT("StartDeathblowGauge"))) {
    *count = bars;
    cheats_call(&call);
  }
}

/* The player's health is the player controller's: the character's own damage component does not change */
static uobject_t *
cheats_player_damage(cheats_t *cheats)
{
  uobject_t    *player = cheats_player_character(cheats);
  cheats_call_t call;

  if (player && cheats_call_begin(&call, player, STR_LIT("GetController"))) {
    cheats_call(&call);

    uobject_t **controller = cheats_call_param(&call, STR_LIT("ReturnValue"));
    uobject_t  *damage     = controller && *controller ? cheats_object_prop(*controller, STR_LIT("HbkDamage")) : NULL;

    if (damage) {
      return damage;
    }
  }

  return cheats_object_prop(player, STR_LIT("HbkDamage"));
}

static void
cheats_update_undead(cheats_t *cheats)
{
  bool       on           = mod_manager_cfg_get_bool(&globals.mod_manager, cheats->cfg.god_mode_h) ||
                            mod_manager_cfg_get_bool(&globals.mod_manager, cheats->cfg.infinite_health_h);
  uobject_t *components[] = {
    cheats_player_damage(cheats),
    cheats_object_prop(cheats_player_character(cheats), STR_LIT("HbkDamage")),
  };

  for (int i = 0; i < COUNTOF(components); ++i) {
    fprop_t *undead = NULL;
    void    *value  = components[i] ? cheats_prop_ptr(components[i], (ustruct_t *)components[i]->cls, STR_LIT("bUnDeadMode"), &undead) : NULL;

    if (value) {
      unreal_fprop_write_bool(undead, value, on);
    }
  }
}

/* Hits land and hurt as usual, but the player can not die and the health is filled up again at once */
static void
cheats_infinite_health(cheats_t *cheats, bool enable)
{
  uobject_t *damage = cheats_player_damage(cheats);
  if (!damage) {
    return;
  }

  cheats_update_undead(cheats);

  ustruct_t *type    = (ustruct_t *)damage->cls;
  float     *health  = cheats_prop_ptr(damage, type, STR_LIT("CurrentHealth"), NULL);
  float     *maximum = cheats_prop_ptr(damage, type, STR_LIT("MaxHealth"), NULL);

  cheats_call_t call;
  if (enable && health && maximum && *health < *maximum && cheats_call_begin(&call, damage, STR_LIT("AddHealth"))) {
    float *value = cheats_call_param(&call, STR_LIT("Value"));

    if (value) {
      *value = *maximum - *health;
      cheats_call(&call);
    }
  }

  cheats->infinite_health_on = enable;
}

/* the reverb gauge is on the player controller; it is looked for at most once a second */
static uobject_t *
cheats_reverb_gauge(cheats_t *cheats)
{
  cheats_check_hud_player(cheats);

  if (cheats->gauge && unreal_uobject_is_valid(cheats->gauge)) {
    return cheats->gauge;
  }

  cheats->gauge = NULL;

  double now = (double)time_now_us() / 1e6;
  if (now - cheats->gauge_search_time < 1.0 || !cheats_player_character(cheats)) {
    return NULL;
  }

  cheats->gauge_search_time = now;
  cheats->gauge             = cheats_find_live(STR_LIT("HbkPlayerGaugeComponent"));
  return cheats->gauge;
}

static int
cheats_call_int(uobject_t *self, str_t func)
{
  cheats_call_t call;
  if (!cheats_call_begin(&call, self, func)) {
    return 0;
  }

  cheats_call(&call);

  int32_t *value = cheats_call_param(&call, STR_LIT("ReturnValue"));
  return value ? *value : 0;
}

static float
cheats_call_float(uobject_t *self, str_t func)
{
  cheats_call_t call;
  if (!cheats_call_begin(&call, self, func)) {
    return 0.0f;
  }

  cheats_call(&call);

  float *value = cheats_call_param(&call, STR_LIT("ReturnValue"));
  return value ? *value : 0.0f;
}

static void
cheats_infinite_reverb(cheats_t *cheats)
{
  uobject_t *gauge = cheats_reverb_gauge(cheats);
  if (!gauge) {
    return;
  }

  /* the capacity is one bar of the gauge */
  float         full  = cheats_call_float(gauge, STR_LIT("GetGaugeCapacity")) * (float)cheats_call_int(gauge, STR_LIT("GetGaugeMax"));
  float         value = cheats_call_float(gauge, STR_LIT("GetAccumulatedGaugeValue"));
  cheats_call_t call;

  if (value < full && cheats_call_begin(&call, gauge, STR_LIT("AccumulateGaugeValue"))) {
    float *add = cheats_call_param(&call, STR_LIT("AddValue"));

    if (add) {
      *add = full - value;
      cheats_call(&call);
      cheats_redraw_reverb(cheats, cheats_call_int(gauge, STR_LIT("GetAccumulatedGaugeCount")));
    }
  }
}

static bool
cheats_hook(mod_handle_t h, void *target, void *detour, void **original)
{
  return target && mod_hook_create(h, target, detour, original) && mod_hook_enable(h, target);
}

static void
cheats_init_battle(mod_handle_t h, cheats_t *cheats)
{
  void           *battle_result     = NULL;
  void           *score_scale       = NULL;
  sigscan_entry_t battle_result_sig = SIG_ENTRY_DIRECT(battle_result, "48 8D B7 ? ? ? ? 0F 29 70 ? 0F 57 F6 0F 29 78 ? F3 0F 10 3D ? ? ? ? 44 88 A7 ? ? ? ? 8B 87 ? ? ? ? C7 87 ? ? ? ? 00 00 C8 42 85 C0 7E ? 66 0F 6E 8F", 0x01EAAE47, 0x0201E8C7, 0x01FA0317);
  sigscan_entry_t score_scale_sig   = SIG_ENTRY_DIRECT(score_scale,   "48 8D 8F ? ? ? ? 8B 41 0C 44 89 79 08 4C 8B B4 24 ? ? ? ? 85 C0 79 05 E8 ? ? ? ? 48 8B 07 48 8B CF C7 87 ? ? ? ? 00 00 80 3F FF 90",                  0x01EAC3C8, 0x0201FE48, 0x01FA1898);

  if (mod_sigscan(&battle_result_sig) == SIG_ERR_OK && battle_result_sig.result_addr) {
    uint8_t *code   = battle_result_sig.result_addr;
    int32_t  result = *(int32_t *)(code + 0x03);
    int32_t  inputs = *(int32_t *)(code + 0x23);
    int32_t  just   = *(int32_t *)(code + 0x39);

    if (inputs == result + CHEATS_RESULT_ACTION_INPUTS && just == result + CHEATS_RESULT_JUST_TIMINGS) {
      cheats->battle_result_offset = result;
    }
  }

  if (mod_sigscan(&score_scale_sig) == SIG_ERR_OK && score_scale_sig.result_addr) {
    cheats->score_scale_offset = *(int32_t *)((uint8_t *)score_scale_sig.result_addr + 0x27);
  }

  if (cheats->battle_result_offset <= 0) {
    LOG_WARN("cheats: the battle results were not found, the battle timer and the accuracy can not be locked");
  }

  if (cheats->score_scale_offset <= 0) {
    LOG_WARN("cheats: the battle score scale was not found, the score multiplier is off");
  }

  void           *add_health     = NULL;
  void           *end_battle     = NULL;
  sigscan_entry_t add_health_sig = SIG_ENTRY_DIRECT(add_health, "40 53 48 83 EC 50 0F 29 74 24 ? 48 8B 05 ? ? ? ? 48 33 C4 48 89 44 24 ? 80 B9 C1 01 00 00 00 0F 28 E1 F3 0F 10 99 98 01 00 00 48 8B D9 F3 0F 11 99 9C 01 00 00", 0x01933BB0, 0x01AA7320, 0x01A2B730);
  sigscan_entry_t end_battle_sig = SIG_ENTRY_DIRECT(end_battle, "48 8B C4 55 57 41 55 48 8D 68 ? 48 81 EC C0 00 00 00 80 B9 ? ? 00 00 00 44 0F B6 EA 48 8B F9 0F 84",                                                             0x01EAADF0, 0x0201E870, 0x01FA02C0);

  if (mod_sigscan(&add_health_sig) != SIG_ERR_OK || !cheats_hook(h, add_health_sig.result_addr, (void *)cheats_add_health_hook, (void **)&g_add_health_real)) {
    LOG_WARN("cheats: the health code was not found, the damage multipliers are off");
  }

  if (cheats->battle_result_offset > 0 &&
      (mod_sigscan(&end_battle_sig) != SIG_ERR_OK || !cheats_hook(h, end_battle_sig.result_addr, (void *)cheats_end_battle_hook, (void **)&g_end_battle_real))) {
    LOG_WARN("cheats: the end of a battle was not found, the last frame of a battle may still count");
  }

  void           *rhythm_meter     = NULL;
  sigscan_entry_t rhythm_meter_sig = SIG_ENTRY_DIRECT(rhythm_meter, "48 89 5C 24 08 57 48 83 EC 40 0F 29 74 24 30 0F 28 C2 0F 54 05 ? ? ? ? 0F 28 F2 0F 29 7C 24 20 0F B6 FA 0F 57 FF 48 8B D9 0F 2F C7 0F 86 ? ? ? ? 48 8B 81 ? ? ? ? 48 85 C0", 0x01EAF300, 0x02022D80, 0x01FA4880);

  if (mod_sigscan(&rhythm_meter_sig) != SIG_ERR_OK || !cheats_hook(h, rhythm_meter_sig.result_addr, (void *)cheats_rhythm_meter_hook, (void **)&g_rhythm_meter_real)) {
    LOG_WARN("cheats: the rhythm meter was not found, the rhythm rank multiplier is off");
  }

  for (int i = 0; i < COUNTOF(g_clocks); ++i) {
    void           *clock     = NULL;
    sigscan_entry_t clock_sig = SIG_ENTRY_DIRECT(clock, g_clocks[i].pattern, g_clocks[i].rva[0], g_clocks[i].rva[1], g_clocks[i].rva[2]);

    clock_sig.name   = g_clocks[i].name;
    g_clock_field[i] = g_clocks[i].field_offset;

    if (g_clocks[i].field_pattern) {
      void           *field     = NULL;
      sigscan_entry_t field_sig = SIG_ENTRY_DIRECT(field, g_clocks[i].field_pattern, g_clocks[i].field_rva[0], g_clocks[i].field_rva[1], g_clocks[i].field_rva[2]);

      field_sig.name = "the field of a clock";

      if (mod_sigscan(&field_sig) != SIG_ERR_OK || !field_sig.result_addr) {
        LOG_WARN("cheats: the field of %s was not found, it can not be locked", g_clocks[i].name);
        continue;
      }

      g_clock_field[i] = *(int32_t *)((uint8_t *)field_sig.result_addr + g_clocks[i].field_disp_at);
    }

    if (mod_sigscan(&clock_sig) != SIG_ERR_OK || !cheats_hook(h, clock_sig.result_addr, g_clock_hooks[i], (void **)&g_clock_real[i])) {
      LOG_WARN("cheats: %s was not found, it can not be locked", g_clocks[i].name);
    }
  }
}

static uobject_t *
cheats_battle_manager(cheats_t *cheats)
{
  if (cheats->battle_manager && unreal_uobject_is_valid(cheats->battle_manager)) {
    return cheats->battle_manager;
  }

  cheats->battle_manager = NULL;

  double now = (double)time_now_us() / 1e6;
  if (now - cheats->battle_manager_search_time < 1.0) {
    return NULL;
  }

  cheats->battle_manager_search_time = now;

  uobject_t *manager = cheats_find_live(STR_LIT("HbkBattleManager"));
  int32_t    end     = MAX_VAL(cheats->battle_result_offset + CHEATS_RESULT_SIZE, cheats->score_scale_offset + 4);

  if (manager && ((ustruct_t *)manager->cls)->props_size >= end) {
    cheats->battle_manager = manager;
  }

  return cheats->battle_manager;
}

static void
cheats_fix_battle_result(cheats_t *cheats, uobject_t *manager)
{
  if (cheats->battle_result_offset <= 0) {
    return;
  }

  uint8_t *result = (uint8_t *)manager + cheats->battle_result_offset;

  if (cheats->lock_battle_timer) {
    *(float *)(result + CHEATS_RESULT_BATTLE_TIME) = 0.0f;
  }

  int32_t *inputs = (int32_t *)(result + CHEATS_RESULT_ACTION_INPUTS);
  int32_t *just   = (int32_t *)(result + CHEATS_RESULT_JUST_TIMINGS);

  if (cheats->perfect_accuracy && *just < *inputs) {
    *just = *inputs;
  }
}

static void
cheats_battle_tick(cheats_t *cheats)
{
  mod_manager_t *manager = &globals.mod_manager;

  cheats->score_multiplier         = mod_manager_cfg_get_float(manager, cheats->cfg.score_multiplier_h);
  cheats->player_damage_multiplier = mod_manager_cfg_get_float(manager, cheats->cfg.player_damage_h);
  cheats->enemy_damage_multiplier  = mod_manager_cfg_get_float(manager, cheats->cfg.enemy_damage_h);
  cheats->lock_battle_timer        = mod_manager_cfg_get_bool (manager, cheats->cfg.lock_battle_timer_h);
  cheats->perfect_accuracy         = mod_manager_cfg_get_bool (manager, cheats->cfg.perfect_accuracy_h);
  cheats->enemy_health_multiplier  = mod_manager_cfg_get_float(manager, cheats->cfg.enemy_health_h);
  cheats->rhythm_rank_multiplier   = mod_manager_cfg_get_float(manager, cheats->cfg.rhythm_rank_h);

  bool damage_scaled = cheats->player_damage_multiplier != 1.0f || cheats->enemy_damage_multiplier != 1.0f || cheats->enemy_health_multiplier != 1.0f;

  cheats->player_health[0] = damage_scaled ? cheats_player_damage(cheats) : NULL;
  cheats->player_health[1] = damage_scaled ? cheats_object_prop(cheats_player_character(cheats), STR_LIT("HbkDamage")) : NULL;

  bool score_scaled = cheats->score_scale_offset > 0 && cheats->score_multiplier != 1.0f;
  if (!score_scaled && !cheats->score_scale_on && !cheats->lock_battle_timer && !cheats->perfect_accuracy) {
    return;
  }

  uobject_t *battle = cheats_battle_manager(cheats);
  if (!battle) {
    return;
  }

  if (score_scaled || cheats->score_scale_on) {
    *(float *)((uint8_t *)battle + cheats->score_scale_offset) = score_scaled ? cheats->score_multiplier : 1.0f;
    cheats->score_scale_on = score_scaled;
  }

  cheats_fix_battle_result(cheats, battle);
}

static float __fastcall
cheats_add_health_hook(uobject_t *damage, float value)
{
  cheats_t *cheats = &g_cheats;

  if (cheats->inited && value < 0.0f) {
    bool player = damage == cheats->player_health[0] || damage == cheats->player_health[1];

    if (player) {
      value *= cheats->enemy_damage_multiplier;
    } else if (cheats->enemy_health_multiplier > 0.0f) {
      value *= cheats->player_damage_multiplier / cheats->enemy_health_multiplier;
    }
  }

  return g_add_health_real(damage, value);
}

static void __fastcall
cheats_rhythm_meter_hook(uobject_t *manager, uint8_t type, float amount)
{
  cheats_t *cheats = &g_cheats;

  if (cheats->inited && amount > 0.0f) {
    amount *= cheats->rhythm_rank_multiplier;
  }

  g_rhythm_meter_real(manager, type, amount);
}

static void __fastcall
cheats_end_battle_hook(uobject_t *manager, bool skip_result)
{
  cheats_t *cheats = &g_cheats;

  if (cheats->inited && manager == cheats->battle_manager) {
    cheats_fix_battle_result(cheats, manager);
  }

  g_end_battle_real(manager, skip_result);
}

/* a parameter of an enum or a small integer type, by its own size */
static void
cheats_write_small_int(fprop_t *prop, void *value, int64_t input)
{
  switch (prop->elem_size) {
    case 1: {
      *(uint8_t *)value = (uint8_t)input;
      break;
    }

    case 2: {
      *(uint16_t *)value = (uint16_t)input;
      break;
    }

    default: {
      *(int32_t *)value = (int32_t)input;
      break;
    }
  }
}

static bool
cheats_call_with_context(cheats_call_t *call, str_t name)
{
  uobject_t *player = cheats_player_character(&g_cheats);

  if (!player || !cheats_call_begin(call, cheats_player_manager(&g_cheats), name)) {
    return false;
  }

  uobject_t **context = cheats_call_param(call, STR_LIT("WorldContextObject"));
  if (context) {
    *context = player;
  }

  return true;
}

static bool
cheats_has_ability(int ability)
{
  cheats_call_t call;
  if (!cheats_call_with_context(&call, STR_LIT("HasPlayerAbility"))) {
    return false;
  }

  fprop_t *prop  = unreal_ustruct_find_prop((ustruct_t *)call.func, STR_LIT("AbilityType"));
  void    *value = cheats_call_param(&call, STR_LIT("AbilityType"));
  bool    *has   = cheats_call_param(&call, STR_LIT("ReturnValue"));

  if (!prop || !value || !has) {
    return false;
  }

  cheats_write_small_int(prop, value, ability);
  cheats_call(&call);
  return *has;
}

static void
cheats_learn_ability(int ability)
{
  cheats_call_t call;
  if (!cheats_call_with_context(&call, STR_LIT("LearnPlayerAbility"))) {
    return;
  }

  fprop_t *prop  = unreal_ustruct_find_prop((ustruct_t *)call.func, STR_LIT("AbilityType"));
  void    *value = cheats_call_param(&call, STR_LIT("AbilityType"));

  if (prop && value) {
    cheats_write_small_int(prop, value, ability);
    cheats_call(&call);
    LOG_INFO("cheats: ability %d learned", ability);
  }
}

static void
cheats_join_partner(int flag)
{
  cheats_call_t call;
  if (!cheats_call_with_context(&call, STR_LIT("JoinedNewPartner"))) {
    return;
  }

  fprop_t *prop  = unreal_ustruct_find_prop((ustruct_t *)call.func, STR_LIT("NewPartner"));
  void    *value = cheats_call_param(&call, STR_LIT("NewPartner"));

  if (prop && value) {
    cheats_write_small_int(prop, value, flag);
    cheats_call(&call);
    LOG_INFO("cheats: partner %d joined", flag);
  }
}

/* GetCircuitNum / GetViewerTicketNum, -1 without a player */
static int
cheats_get_count(str_t func)
{
  if (!cheats_player_character(&g_cheats)) {
    return -1;
  }

  cheats_call_t call;
  if (!cheats_call_begin(&call, cheats_player_manager(&g_cheats), func)) {
    return -1;
  }

  cheats_call(&call);

  int32_t *count = cheats_call_param(&call, STR_LIT("ReturnValue"));
  return count ? *count : -1;
}

/* AddCircuitNum (the game's AddViewerTicketNum adds circuits too) */
static void
cheats_add_count(str_t func, int add)
{
  cheats_call_t call;
  if (!cheats_call_begin(&call, cheats_player_manager(&g_cheats), func)) {
    return;
  }

  int32_t *value = cheats_call_param(&call, STR_LIT("Add"));
  if (value) {
    *value = add;
    cheats_call(&call);
  }
}

static void
cheats_call_simple(str_t func)
{
  cheats_call_t call;
  if (cheats_player_character(&g_cheats) && cheats_call_begin(&call, cheats_player_manager(&g_cheats), func)) {
    cheats_call(&call);
    LOG_INFO("cheats: %.*s", STR_ARG(func));
  }
}

typedef struct cheats_spot_s cheats_spot_t;
struct cheats_spot_s {
  int         stage;
  const char *spawn; // empty for the stage's own start
  const char *label;
};

static const cheats_spot_t g_spots[] = {
  {1,  "ST01_CP0010",   "After the opening cutscene"},
  {1,  "ST01_CP0020",   "Chorus 0 battle"},
  {1,  "ST01_CP0030",   "Rhythm tutorial"},
  {1,  "ST01_CP0040",   "First battle after the tutorial"},
  {1,  "ST01_CP0050",   "After the first battle"},
  {1,  "ST01_CP0060",   "Corridor before the valve"},
  {1,  "ST01_CP0070",   "Before the second battle"},
  {1,  "ST01_CP0080",   "After the second battle"},
  {1,  "ST01_CP0090",   "Beat hit tutorial"},
  {1,  "ST01_CP0100",   "After the beat hit tutorial"},
  {1,  "ST01_CP0110",   "Elevator before the third battle"},
  {1,  "ST01_CP0120",   "After the third battle"},
  {1,  "ST01_CP0130",   "2D area"},
  {1,  "ST01_CP0140",   "After the 2D area"},
  {1,  "ST01_CP0150",   "After the reverb gauge minigame"},
  {1,  "ST01_CP0160",   "Before the fourth battle"},
  {1,  "ST01_CP0170",   "After the fourth battle"},
  {1,  "ST01_CP0180",   "Press machine area"},
  {1,  "ST01_CP0190",   "Press machine area exit"},
  {1,  "ST01_CP0200",   "Before the fifth battle"},
  {1,  "ST01_CP0210",   "After the fifth battle"},
  {1,  "ST01_CP0220",   "Before the last battle"},
  {1,  "ST01_CP0230",   "After the last battle"},
  {1,  "ST01_CP0240",   "QA-1MIL boss fight"},
  {1,  "ST01_CP0250",   "QA-1MIL phase 1 cleared"},
  {1,  "ST01_CP0260",   "QA-1MIL phase 2 cleared"},
  {1,  "ST01_CP0270",   "Track results"},
  {1,  "ST01_CP0280",   "Replay room"},
  {1,  "ST01_CP1000",   "Spectra door"},
  {2,  "",              "Start of the track"},
  {2,  "ST02_CP0010",   "Before battle area A"},
  {2,  "ST02_CP0020",   "After battle area A"},
  {2,  "ST02_CP0030",   "First wide area"},
  {2,  "ST02_CP0040",   "Entering battle area B"},
  {2,  "ST02_CP0050",   "Before battle area B"},
  {2,  "ST02_CP0060",   "After battle area B"},
  {2,  "ST02_CP0070",   "Magnet chain in battle area B"},
  {2,  "ST02_CP0090",   "Before battle area C"},
  {2,  "ST02_CP0100",   "After battle area C"},
  {2,  "ST02_CP0110",   "Level-up machine inside the factory"},
  {2,  "ST02_CP0120",   "After the rhythm jump, before battle area D"},
  {2,  "ST02_CP0130",   "Before battle area D"},
  {2,  "ST02_CP0140",   "Before battle area E"},
  {2,  "ST02_CP0150",   "After battle area E"},
  {2,  "ST02_CP0160",   "Rhythm jump in battle area F"},
  {2,  "ST02_CP0170",   "After battle area F"},
  {2,  "ST02_CP0180",   "Before the magnet rail"},
  {2,  "ST02_CP0190",   "After the magnet rail"},
  {2,  "ST02_CP0200",   "Factory, second half"},
  {2,  "ST02_CP0210",   "Before battle area G"},
  {2,  "ST02_CP0220",   "After battle area G"},
  {2,  "ST02_CP0230",   "Before battle area H"},
  {2,  "ST02_CP0240",   "After battle area H"},
  {2,  "ST02_CP0250",   "Before the steam pipes"},
  {2,  "ST02_CP0260",   "End of the steam pipes"},
  {2,  "ST02_CP0270",   "Before battle area J"},
  {2,  "ST02_CP0280",   "After battle area J"},
  {2,  "ST02_CP0290",   "Rekka boss fight"},
  {2,  "ST02_CP0300",   "Rekka phase 2"},
  {2,  "ST02_CP0310",   "Rekka phase 3"},
  {2,  "ST02_CP0320",   "Rekka phase 4"},
  {2,  "ST02_CP1000",   "Spectra door"},
  {2,  "ST02_CP1100",   "Side mission"},
  {2,  "ST02_CP2000",   "Level-up machine 1"},
  {2,  "ST02_CP2010",   "Level-up machine 2"},
  {3,  "",              "Start of the track"},
  {3,  "ST03_CP0000",   "First tunnel"},
  {3,  "ST03_CP0010",   "Before battle 1"},
  {3,  "ST03_CP0020",   "After battle 1"},
  {3,  "ST03_CP0030",   "Second tunnel"},
  {3,  "ST03_CP0040",   "First magnet rail, before battle 2"},
  {3,  "ST03_CP0050",   "After battle 2"},
  {3,  "ST03_CP0060",   "Before the volcano starts"},
  {3,  "ST03_CP0070",   "Second magnet rail, before battle 3"},
  {3,  "ST03_CP0080",   "After battle 3"},
  {3,  "ST03_CP0090",   "Before battle 4"},
  {3,  "ST03_CP0100",   "After battle 4"},
  {3,  "ST03_CP0110",   "Entrance"},
  {3,  "ST03_CP0120",   "Drill area, after the talk"},
  {3,  "ST03_CP0130",   "Lab"},
  {3,  "ST03_CP0140",   "Before lab test 1"},
  {3,  "ST03_CP0150",   "After lab test 1"},
  {3,  "ST03_CP0160",   "Before lab test 2"},
  {3,  "ST03_CP0170",   "After lab test 2"},
  {3,  "ST03_CP0180",   "Before lab test 3"},
  {3,  "ST03_CP0190",   "After lab test 3"},
  {3,  "ST03_CP0200",   "Back at the drill from the lab"},
  {3,  "ST03_CP0210",   "Heavy Gunner boss fight"},
  {3,  "ST03_CP1000",   "Spectra door"},
  {3,  "ST03_CP2000",   "Level-up machine before the lab"},
  {4,  "",              "Start of the track"},
  {4,  "ST04_CP0000",   "Lower drill area"},
  {4,  "ST04_CP0010",   "Top of the drill"},
  {4,  "ST04_CP0020",   "Heavy Gunner rematch"},
  {4,  "ST04_CP0030",   "After the Heavy Gunner rematch"},
  {4,  "ST04_CP0050",   "Before AR test 1"},
  {4,  "ST04_CP0060",   "After AR test 1"},
  {4,  "ST04_CP0070",   "Before AR test 2"},
  {4,  "ST04_CP0080",   "After AR test 2"},
  {4,  "ST04_CP0090",   "Backyard after AR test 2"},
  {4,  "ST04_CP0100",   "Before AR test 3"},
  {4,  "ST04_CP0110",   "AR volcano, before the first battle"},
  {4,  "ST04_CP0120",   "AR volcano, after the first battle"},
  {4,  "ST04_CP0130",   "Before the big AR volcano battle"},
  {4,  "ST04_CP0140",   "Zanzo's room"},
  {4,  "ST04EV_CP0010", "Escape: building slide"},
  {4,  "ST04EV_CP0020", "Escape: first battle"},
  {4,  "ST04EV_CP0030", "Escape: laser wall"},
  {4,  "ST04EV_CP0040", "Escape: laser battle"},
  {4,  "ST04EV_CP0050", "Escape: second rail"},
  {4,  "ST04EV_CP0060", "Escape: pitfall"},
  {4,  "ST04_CP1000",   "Spectra door"},
  {4,  "ST04_CP2000",   "Level-up machine before AR test 1"},
  {4,  "ST04_CP2010",   "Level-up machine before AR test 3"},
  {5,  "",              "Start of the track"},
  {5,  "ST05_CP0010",   "After the opening cutscene"},
  {5,  "ST05_CP0020",   "Before the laser parry"},
  {5,  "ST05_CP0030",   "After the talk with TEC-78"},
  {5,  "ST05_CP0040",   "Chai's route, before the battle"},
  {5,  "ST05_CP0050",   "Chai's route, after the battle"},
  {5,  "ST05_CP0060",   "Chai's route, after the data sphere"},
  {5,  "ST05_CP0070",   "Chai's route cleared"},
  {5,  "ST05_CP0080",   "Macaron's route, before battle 1"},
  {5,  "ST05_CP0090",   "Macaron's route, after battle 1"},
  {5,  "ST05_CP0100",   "Macaron's route, before battle 2"},
  {5,  "ST05_CP0110",   "Macaron's route, after battle 2"},
  {5,  "ST05_CP0111",   "Macaron's route, after the data sphere"},
  {5,  "ST05_CP0120",   "Macaron's 2D area"},
  {5,  "ST05_CP0130",   "After Macaron's 2D area"},
  {5,  "ST05_CP0140",   "Peppermint's route, before battle 1"},
  {5,  "ST05_CP0150",   "Peppermint's route, after battle 1"},
  {5,  "ST05_CP0160",   "Peppermint's route, room entrance"},
  {5,  "ST05_CP0170",   "Peppermint's route, after the data sphere"},
  {5,  "ST05_CP0180",   "Peppermint's route, before battle 2"},
  {5,  "ST05_CP0190",   "Peppermint's route, after battle 2"},
  {5,  "ST05_CP0200",   "All routes cleared"},
  {5,  "ST05_CP0210",   "Elevator battle"},
  {5,  "ST05_CP0220",   "After the elevator battle"},
  {5,  "ST05_CP0230",   "Lift, before the battle"},
  {5,  "ST05_CP0240",   "Lift, first obstacles"},
  {5,  "ST05_CP0250",   "Lift, gunner battle"},
  {5,  "ST05_CP0260",   "Lift, second obstacles"},
  {5,  "ST05_CP0270",   "Lift, brake battle"},
  {5,  "ST05_CP0280",   "Replay room"},
  {5,  "ST05_CP1000",   "Spectra door"},
  {5,  "ST05_CP1100",   "Side mission"},
  {5,  "ST05_CP2000",   "Level-up machine 1"},
  {5,  "ST05_CP2010",   "Level-up machine 2"},
  {6,  "",              "Start of the track"},
  {6,  "ST06_CP0000",   "Before the platform battle"},
  {6,  "ST06_CP0010",   "After the platform battle"},
  {6,  "ST06_CP0020",   "Pass A"},
  {6,  "ST06_CP0030",   "Pass A, before the battle"},
  {6,  "ST06_CP0040",   "Pass A, after the battle"},
  {6,  "ST06_CP0050",   "Cylinder A"},
  {6,  "ST06_DJ0030",   "Cylinder A, before battle 1"},
  {6,  "ST06_CP0070",   "Cylinder A, after battle 1"},
  {6,  "ST06_CP0090",   "Cylinder A, after the first 2D area"},
  {6,  "ST06_DJ0040",   "Cylinder A, before battle 2"},
  {6,  "ST06_CP0110",   "Cylinder A, after battle 2"},
  {6,  "ST06_CP0120",   "Data spheres"},
  {6,  "ST06_CP0130",   "Data spheres, middle route"},
  {6,  "ST06_CP0140",   "Data spheres, right route"},
  {6,  "ST06_CP0150",   "Data spheres, left route"},
  {6,  "ST06_CP0160",   "Cylinder A, before battle 3"},
  {6,  "ST06_CP0170",   "Cylinder A, after battle 3"},
  {6,  "ST06_CP0180",   "Cylinder A, second 2D area"},
  {6,  "ST06_CP0190",   "Cylinder A, after the second 2D area"},
  {6,  "ST06_CP0200",   "Cylinder A, before battle 4"},
  {6,  "ST06_CP0210",   "Cylinder A, after battle 4"},
  {6,  "ST06_CP0220",   "Pass B, after the magnet warp"},
  {6,  "ST06_CP0230",   "Before the beast fight"},
  {6,  "ST06_CP0250",   "After the beast fight"},
  {6,  "ST06_CP0260",   "Cylinder B, after the magnet warp"},
  {6,  "ST06_CP0270",   "Cylinder B"},
  {6,  "ST06_CP0290",   "Cylinder B, before battle 1"},
  {6,  "ST06_CP0300",   "Cylinder B, after battle 1"},
  {6,  "ST06_CP0310",   "Cylinder B, after rhythm jump 2"},
  {6,  "ST06_CP0320",   "Cylinder B, rest area"},
  {6,  "ST06_CP0330",   "Cylinder B, after rhythm jump 3"},
  {6,  "ST06_CP0340",   "Cylinder B, before battle 2"},
  {6,  "ST06_CP0350",   "Cylinder B, after battle 2"},
  {6,  "ST06_CP0360",   "Cylinder B, after rhythm jump 5"},
  {6,  "ST06_CP0370",   "Cylinder B, before battle 3"},
  {6,  "ST06_CP0380",   "Cylinder B, after battle 3"},
  {6,  "ST06_CP0400",   "Korsica boss fight"},
  {6,  "ST06_CP0410",   "Korsica phase 2"},
  {6,  "ST06_CP0420",   "Korsica phase 2, middle"},
  {6,  "ST06_CP0430",   "Korsica phase 3"},
  {6,  "ST06_CP0440",   "Korsica phase 3, middle"},
  {6,  "ST06_CP0450",   "Korsica phase 4"},
  {6,  "ST06_CP0460",   "Korsica phase 4, middle 1"},
  {6,  "ST06_CP0470",   "Korsica phase 4, middle 2"},
  {6,  "ST06_CP0480",   "Korsica phase 6"},
  {6,  "ST06_CP0490",   "Korsica phase 6, middle 1"},
  {6,  "ST06_CP0500",   "Korsica phase 6, middle 2"},
  {6,  "ST06_CP1000",   "Spectra door"},
  {6,  "ST06_CP2000",   "Level-up machine 1"},
  {6,  "ST06_CP2010",   "Level-up machine 2"},
  {6,  "ST06_CP2020",   "Level-up machine 3"},
  {7,  "ST07_Start",    "Start of the track"},
  {7,  "ST07_CP0000",   "Above the ticket booth"},
  {7,  "ST07_CP0010",   "After the magnet warp"},
  {7,  "ST07_CP0020",   "Before the Blaze fight"},
  {7,  "ST07_CP0030",   "After the Blaze fight"},
  {7,  "ST07_CP0040",   "Inside the museum"},
  {7,  "ST07_CP0050",   "Battle A"},
  {7,  "ST07_CP0060",   "After battle A"},
  {7,  "ST07_CP0070",   "After the first exhibition"},
  {7,  "ST07_CP0080",   "Battle B"},
  {7,  "ST07_CP0090",   "After battle B"},
  {7,  "ST07_CP0100",   "Battle C"},
  {7,  "ST07_CP0110",   "After battle C"},
  {7,  "ST07_CP0120",   "Back alley"},
  {7,  "ST07_CP0130",   "Battle D"},
  {7,  "ST07_CP0140",   "After battle D"},
  {7,  "ST07_CP0150",   "Pool area A entrance"},
  {7,  "ST07_CP0160",   "Pool area A, middle"},
  {7,  "ST07_CP0170",   "Battle E"},
  {7,  "ST07_CP0180",   "After battle E"},
  {7,  "ST07_CP0190",   "Main exhibition hall entrance"},
  {7,  "ST07_CP0200",   "Battle F"},
  {7,  "ST07_CP0210",   "After battle F"},
  {7,  "ST07_CP0220",   "Before battle G"},
  {7,  "ST07_CP0230",   "After battle G"},
  {7,  "ST07_CP0240",   "After the third exhibition"},
  {7,  "ST07_CP0250",   "Pool area B"},
  {7,  "ST07_CP0260",   "Before battle H"},
  {7,  "ST07_CP0270",   "After battle H"},
  {7,  "ST07_CP1000",   "Spectra door"},
  {7,  "ST07_CP1100",   "Side mission"},
  {7,  "ST07_CP2000",   "Level-up machine 1"},
  {7,  "ST07_CP2010",   "Level-up machine 2"},
  {8,  "Default",       "Start of the track"},
  {8,  "ST08_CP0000",   "2D scrolling area"},
  {8,  "ST08_CP0010",   "After the objects are destroyed"},
  {8,  "ST08_CP0100",   "Mimosa boss fight, phase 1"},
  {8,  "ST08_CP0110",   "Mimosa phase 2"},
  {8,  "ST08_CP0120",   "Mimosa phase 3"},
  {8,  "ST08_CP0130",   "Mimosa phase 4"},
  {8,  "ST08_CP5000",   "Kale's office"},
  {8,  "ST08_CP2000",   "Level-up machine"},
  {10, "ST10_CP0000",   "Start of the track"},
  {10, "ST10_CP0050",   "QA rooftop, battle 3"},
  {10, "ST10_CP0060",   "QA rooftop, after battle 3"},
  {10, "ST10_CP0070",   "Cafeteria, battle 1"},
  {10, "ST10_CP0080",   "Cafeteria, battle 2"},
  {10, "ST10_CP0090",   "Cafeteria, after battle 2"},
  {10, "ST10_CP0100",   "Korsica's generator area"},
  {10, "ST10_CP0110",   "After the Armadillo fight"},
  {10, "ST10_CP0120",   "Atrium"},
  {10, "ST10_CP0130",   "Atrium, battle A"},
  {10, "ST10_CP0140",   "Atrium, after battle A"},
  {10, "ST10_CP0150",   "Atrium, after battle B"},
  {10, "ST10_CP0160",   "Atrium, after the magnet rail"},
  {10, "ST10_CP0170",   "Atrium, before the second rail"},
  {10, "ST10_CP0180",   "After the Vulture fight"},
  {10, "ST10_CP0190",   "End of the atrium"},
  {10, "ST10_DJ0020",   "Kale statue's neck"},
  {10, "ST10_DJ0030",   "Finance entrance"},
  {10, "ST10_CP0200",   "Roquefort boss fight"},
  {10, "ST10_CP0210",   "Roquefort phase 2"},
  {10, "ST10_CP0220",   "Roquefort phase 2, robot fight"},
  {10, "ST10_CP0230",   "Roquefort phase 3"},
  {10, "ST10_CP1000",   "Spectra door"},
  {10, "ST10_CP2000",   "Level-up machine before the atrium"},
  {10, "ST10_CP2010",   "Level-up machine before the boss"},
  {11, "ST11_CP0010",   "Before the five minigames"},
  {11, "ST11_DJ0010",   "After the five minigames"},
  {11, "ST11_CP0020",   "Playable start"},
  {11, "ST11_CP0030",   "Before battle 1"},
  {11, "ST11_CP0031",   "After battle 1"},
  {11, "ST11_CP0040",   "Out of the container"},
  {11, "ST11_CP0050",   "Before the first robot beam"},
  {11, "ST11_CP0060",   "Before battle 2"},
  {11, "ST11_CP0061",   "After battle 2"},
  {11, "ST11_CP0070",   "Before the second robot beam"},
  {11, "ST11_CP0071",   "Second robot beam cleared"},
  {11, "ST11_CP0072",   "After the second robot beam"},
  {11, "ST11_CP0080",   "Before the 2D area"},
  {11, "ST11_CP0081",   "After the 2D area"},
  {11, "ST11_CP0090",   "Before the robot punch"},
  {11, "ST11_CP0091",   "After battle 3"},
  {11, "ST11_CP0100",   "Before the rhythm jump"},
  {11, "ST11_CP0110",   "Playing as CNMN"},
  {12, "ST12_CP0000",   "808 fight"},
  {12, "ST12_CP0010",   "Kale boss fight, phase 1"},
  {12, "ST12_CP0020",   "Kale phase 2"},
  {12, "ST12_CP0030",   "Kale phase 3"},
};

static const char *
cheats_stage_name(cheats_t *cheats, int64_t stage)
{
  uclass_t     *cls  = unreal_uclass_find(STR_LIT("KismetTextLibrary"), false, true);
  str_t         name = STR_NULL;
  cheats_call_t call;

  if (cls && cls->cdo && cheats_call_begin(&call, cls->cdo, STR_LIT("TextFromStringTable"))) {
    fname_t   *table = cheats_call_param(&call, STR_LIT("TableId"));
    fstring_t *key   = cheats_call_param(&call, STR_LIT("Key"));
    fprop_t   *ret   = unreal_ustruct_find_prop((ustruct_t *)call.func, STR_LIT("ReturnValue"));

    if (table && key && ret) {
      temp_t tmp = temp_begin();
      {
        *table = unreal_fname_from_str(STR_LIT("/Game/Hibiki/GameData/STR/StageName_STR.StageName_STR"), FNAME_FIND);
        *key   = unreal_fstring_from_str(str_fmt(tmp.alloc, "StageName_ST%02lld", stage), tmp.alloc);
        cheats_call(&call);

        name = cheats_text((ftext_t *)(call.params + ret->offset_internal), cheats->perm);
        unreal_fprop_destroy_value(ret, call.params + ret->offset_internal);
      }
      temp_end(tmp);
    }
  }

  return str_to_cstr(cheats->perm, str_is_empty(name) ? str_fmt(cheats->perm, "Stage %lld", stage) : name);
}

/* The debug jump table has the level of each checkpoint.
 * A teleport does not use the debug jump, which also puts a preset over the player's data:
 * the game saves as if the player went to the checkpoint's stage, and the save is loaded. */
static void
cheats_load_checkpoints(cheats_t *cheats)
{
  if (cheats->checkpoints) {
    return;
  }

  uobject_t *asset = cheats_find_live(STR_LIT("HbkDebugJumpDataAsset"));
  TARRAY(udata_table_t *) *tables = asset ? cheats_prop_ptr(asset, (ustruct_t *)asset->cls, STR_LIT("DataTables"), NULL) : NULL;

  if (!tables || tables->num <= 0) {
    return;
  }

  cheats->checkpoints      = ALLOCATOR_ALLOC_ARRAY_ZERO(cheats->perm, cheats_checkpoint_t, COUNTOF(g_spots) + 1);
  cheats->stages           = ALLOCATOR_ALLOC_ARRAY_ZERO(cheats->perm, cheats_stage_t, tables->num + 1);
  cheats->checkpoint_count = 0;
  cheats->stage_count      = 0;

  /* the hideout is not in the table: its level is the game mode's, and the game picks the spawn point */
  uclass_t *mode_cls = unreal_uclass_find(STR_LIT("HbkGameModeBase"), false, true);
  fname_t  *hideout  = mode_cls && mode_cls->cdo ? cheats_prop_ptr(mode_cls->cdo, (ustruct_t *)mode_cls, STR_LIT("LevelName_HideOut"), NULL) : NULL;

  if (hideout && hideout->cmp_idx != 0) {
    cheats->stages[cheats->stage_count++] = (cheats_stage_t){.label = "Hideout", .first = 0, .count = 1};
    cheats->checkpoints[cheats->checkpoint_count++] = (cheats_checkpoint_t){
      .level   = unreal_fname_to_str(*hideout, cheats->perm),
      .label   = "Hideout",
      .hideout = true,
    };
  }

  for (int32_t t = 0; t < tables->num; ++t) {
    udata_table_t         *table  = tables->data[t];
    tmap_fname_uint8ptr_t *rows   = table ? unreal_udata_table_get_row_map(table) : NULL;
    ustruct_t             *type   = table ? (ustruct_t *)table->row_struct : NULL;
    str_t                  name   = table ? unreal_fname_to_str(((uobject_t *)table)->name, cheats->perm) : STR_NULL;
    int64_t                number = 0;

    /* the stages only (Stage01_DT): not the rhythm tower waves or BPM rush */
    if (!rows || !type || !str_has_prefix(name, STR_LIT("Stage"), 0) || !str_parse_s64(str_slice(name, 5, 7), &number)) {
      continue;
    }

    fprop_t *level_prop = unreal_ustruct_find_prop(type, STR_LIT("LevelName"));
    fprop_t *start_prop = unreal_ustruct_find_prop(type, STR_LIT("PlayerStartName"));
    if (!level_prop || !start_prop) {
      continue;
    }

    cheats_stage_t stage = {.first = cheats->checkpoint_count};

    for (int s = 0; s < COUNTOF(g_spots); ++s) {
      const cheats_spot_t *spot = &g_spots[s];
      uint8_t             *row  = NULL;

      if (spot->stage != number) {
        continue;
      }

      TMAP_FOR_EACH_INDEX(rows, idx) {
        uint8_t *at    = TMAP_VALUE_AT(rows, idx);
        fname_t  spawn = at ? *(fname_t *)(at + start_prop->offset_internal) : (fname_t){0};

        if (at && (spot->spawn[0] ? unreal_fname_match_text(spawn, str_from_cstr(spot->spawn), true, true) : unreal_fname_is_none(spawn))) {
          row = at;
          break;
        }
      }

      if (!row) {
        continue;
      }

      str_t level = unreal_fname_to_str(*(fname_t *)(row + level_prop->offset_internal), cheats->perm);
      for (uint64_t i = level.len; i > 0; --i) {
        if (level.data[i - 1] == '/') {
          level = str_slice(level, i, level.len);
          break;
        }
      }

      cheats->checkpoints[cheats->checkpoint_count++] = (cheats_checkpoint_t){
        .level = level,
        .spawn = *(fname_t *)(row + start_prop->offset_internal),
        .label = spot->label,
      };

      stage.count += 1;
    }

    if (stage.count > 0) {
      stage.label                           = cheats_stage_name(cheats, number);
      cheats->stages[cheats->stage_count++] = stage;
    }
  }

  LOG_INFO("cheats: %d checkpoints in %d stages", cheats->checkpoint_count, cheats->stage_count);
}

/* the game mode of the world the player is in */
static uobject_t *
cheats_game_mode(cheats_t *cheats)
{
  uobject_t    *player = cheats_player_character(cheats);
  uclass_t     *cls    = unreal_uclass_find(STR_LIT("HbkGameModeBase"), false, true);
  cheats_call_t call;

  if (!player || !cls || !cls->cdo || !cheats_call_begin(&call, cls->cdo, STR_LIT("GetHbkGameMode"))) {
    return NULL;
  }

  uobject_t **context = cheats_call_param(&call, STR_LIT("WorldContextObject"));
  if (context) {
    *context = player;
  }

  cheats_call(&call);

  uobject_t **mode = cheats_call_param(&call, STR_LIT("ReturnValue"));
  return mode && *mode && unreal_uobject_is_valid(*mode) ? *mode : NULL;
}

/* The save is loaded by the main game mode only: the hideout runs another one, and leaving it for a stage
 * any other way (a plain level load) puts a stage preset over the player's data, which the game then saves. */
static bool
cheats_in_hideout(cheats_t *cheats)
{
  uobject_t    *player = cheats_player_character(cheats);
  uclass_t     *cls    = unreal_uclass_find(STR_LIT("HbkGameModeBase"), false, true);
  cheats_call_t call;

  if (!player || !cls || !cls->cdo || !cheats_call_begin(&call, cls->cdo, STR_LIT("IsHideOutLevel"))) {
    return false;
  }

  uobject_t **context = cheats_call_param(&call, STR_LIT("WorldContextObject"));
  if (context) {
    *context = player;
  }

  cheats_call(&call);

  bool *hideout = cheats_call_param(&call, STR_LIT("ReturnValue"));
  return hideout && *hideout;
}

static int64_t __fastcall
cheats_pause_menu_hook(uobject_t *menu, uint8_t *items, char unknown)
{
  cheats_t *cheats = &g_cheats;

  if (cheats->inited && items && mod_manager_cfg_get_bool(&globals.mod_manager, cheats->cfg.hideout_photo_mode_h) && cheats_in_hideout(cheats)) {
    items[CHEATS_PAUSE_ITEM_PHOTO_MODE] = 1;
  }

  return g_pause_menu_real(menu, items, unknown);
}

static bool
cheats_call_static(cheats_call_t *call, str_t class_name, str_t func)
{
  uobject_t *player = cheats_player_character(&g_cheats);
  uclass_t  *cls    = unreal_uclass_find(class_name, false, true);

  if (!player || !cls || !cls->cdo || !cheats_call_begin(call, cls->cdo, func)) {
    return false;
  }

  uobject_t **context = cheats_call_param(call, STR_LIT("WorldContextObject"));
  if (context) {
    *context = player;
  }

  return true;
}

static bool
cheats_call_set(uobject_t *self, str_t func, str_t param, int64_t value)
{
  cheats_call_t call;
  if (!cheats_call_begin(&call, self, func)) {
    return false;
  }

  if (!str_is_empty(param)) {
    fprop_t *prop = unreal_ustruct_find_prop((ustruct_t *)call.func, param);
    if (!prop) {
      return false;
    }

    if (unreal_fprop_get_kind(prop) == UNREAL_PROP_KIND_BOOL) {
      unreal_fprop_write_bool(prop, call.params + prop->offset_internal, value != 0);
    } else {
      cheats_write_small_int(prop, call.params + prop->offset_internal, value);
    }
  }

  cheats_call(&call);
  return true;
}

static void __fastcall
cheats_tutorial_skip_tick_hook(uobject_t *task, float delta)
{
  uint8_t *state = (uint8_t *)task + 0x98;

  if (*state == 0 && mod_manager_cfg_get_bool(&globals.mod_manager, g_cheats.cfg.skip_tutorials_h) &&
      cheats_call_set(task, STR_LIT("OnDecideConfirmMenu"), STR_LIT("ButtonNo"), 0)) {
    LOG_INFO("cheats: tutorial skipped");
    return;
  }

  g_tutorial_skip_tick_real(task, delta);
}

#define CHEATS_SAVE_SLOT_NAME_OFFSET  0x58
#define CHEATS_SAVE_LEVEL_NAME_OFFSET 0x68

static bool
cheats_skip_autosave(uobject_t *action)
{
  const fstring_t *slot  = (const fstring_t *)((uint8_t *)action + CHEATS_SAVE_SLOT_NAME_OFFSET);
  const fstring_t *level = (const fstring_t *)((uint8_t *)action + CHEATS_SAVE_LEVEL_NAME_OFFSET);

  if (!g_save_complete || slot->len > 1 || level->len > 1 || !mod_manager_cfg_get_bool(&globals.mod_manager, g_cheats.cfg.disable_autosaves_h)) {
    return false;
  }

  LOG_INFO("cheats: autosave skipped");
  g_save_complete(action, true);
  return true;
}

static void __fastcall
cheats_save_activate_hook(uobject_t *action)
{
  if (!cheats_skip_autosave(action)) {
    g_save_activate_real(action);
  }
}

/* EHbkPlayerControlMode */
#define CHEATS_CONTROL_NONE        (0)
#define CHEATS_CONTROL_MAGNET_RAIL (5)
#define CHEATS_CONTROL_2D          (6)
#define CHEATS_CONTROL_CHAI_COS    (25)
#define CHEATS_CONTROL_CNMN        (28)
#define CHEATS_CONTROL_HIDEOUT     (29)

/* the inhibit flag options: every flag, and the ones the hideout keeps (no attacks and the like) */
#define CHEATS_INHIBIT_HIDEOUT (4)
#define CHEATS_INHIBIT_ALL     (5)

static uobject_t *
cheats_player_controller(cheats_t *cheats)
{
  uobject_t    *player = cheats_player_character(cheats);
  cheats_call_t call;

  if (!player || !cheats_call_begin(&call, player, STR_LIT("GetController"))) {
    return NULL;
  }

  cheats_call(&call);

  uobject_t **result = cheats_call_param(&call, STR_LIT("ReturnValue"));
  return result && *result && unreal_uobject_is_valid(*result) ? *result : NULL;
}

static void
cheats_return_control(cheats_t *cheats)
{
  uobject_t    *player     = cheats_player_character(cheats);
  uobject_t    *controller = cheats_player_controller(cheats);
  cheats_call_t call;

  if (!player || !controller || !cheats_call_begin(&call, controller, STR_LIT("GetPlayerControlMode"))) {
    return;
  }

  cheats_call(&call);

  uint8_t *mode_value = cheats_call_param(&call, STR_LIT("ReturnValue"));
  int      mode       = mode_value ? *mode_value : CHEATS_CONTROL_NONE;
  bool     hideout    = cheats_in_hideout(cheats);
  bool     level_mode = mode == CHEATS_CONTROL_MAGNET_RAIL || mode == CHEATS_CONTROL_2D ||
                        (mode >= CHEATS_CONTROL_CHAI_COS && mode <= CHEATS_CONTROL_CNMN);

  if (hideout) {
    if (mode != CHEATS_CONTROL_HIDEOUT) {
      cheats_call_set(controller, STR_LIT("SetPlayerControlMode"), STR_LIT("NewControlMode"), CHEATS_CONTROL_HIDEOUT);
    }

    cheats_call_set(controller, STR_LIT("ClearInhibitFlag"), STR_LIT("FlagOption"), CHEATS_INHIBIT_ALL);
    cheats_call_set(controller, STR_LIT("SetInhibitFlag"), STR_LIT("FlagOption"), CHEATS_INHIBIT_HIDEOUT);
  } else if (!level_mode) {
    cheats_call_set(controller, STR_LIT("ResetPlayerControlMode"), STR_NULL, 0);
    cheats_call_set(controller, STR_LIT("ClearInhibitFlag"), STR_LIT("FlagOption"), CHEATS_INHIBIT_ALL);
    cheats_call_set(controller, STR_LIT("SetControlInteractOnly"), STR_LIT("Inhibit"), false);
    cheats_call_set(controller, STR_LIT("SetControlNormalAttackOnly"), STR_LIT("Inhibit"), false);
    cheats_call_set(controller, STR_LIT("SetControlSecondAttackOnly"), STR_LIT("Inhibit"), false);
  }

  cheats_call_set(controller, STR_LIT("SetInhibitControl"), STR_LIT("Inhibit"), false);
  cheats_call_set(player, STR_LIT("SetInhibitControl"), STR_LIT("Inhibit"), false);
  cheats_call_set(controller, STR_LIT("ResetIgnoreMoveInput"), STR_NULL, 0);
  cheats_call_set(controller, STR_LIT("ResetIgnoreLookInput"), STR_NULL, 0);

  /* EMovementMode::MOVE_None leaves the character frozen in place */
  uobject_t *movement = cheats_object_prop(player, STR_LIT("CharacterMovement"));
  uint8_t   *moving   = movement ? cheats_prop_ptr(movement, (ustruct_t *)movement->cls, STR_LIT("MovementMode"), NULL) : NULL;

  if (moving && *moving == 0) {
    cheats_call_set(movement, STR_LIT("SetMovementMode"), STR_LIT("NewMovementMode"), 1);
  }

  LOG_INFO("cheats: control given back (control mode %d)", mode);
}

#define CHEATS_FREE_CAMERA_TURN       (120.0f)  // degrees a second, a stick pushed all the way
#define CHEATS_FREE_CAMERA_MOUSE_TURN (0.15f)   // degrees a mouse count

static uobject_t *
cheats_camera_manager(cheats_t *cheats)
{
  return cheats_object_prop(cheats_player_controller(cheats), STR_LIT("PlayerCameraManager"));
}

static void
cheats_free_camera_last(uobject_t *manager, uobject_t *modifier)
{
  TARRAY(uobject_t *) *list = cheats_prop_ptr(manager, (ustruct_t *)manager->cls, STR_LIT("ModifierList"), NULL);
  if (!list) {
    return;
  }

  for (int32_t i = 0; i < list->num - 1; ++i) {
    if (list->data[i] == modifier) {
      memmove(&list->data[i], &list->data[i + 1], sizeof(list->data[0]) * (size_t)(list->num - i - 1));
      list->data[list->num - 1] = modifier;
      break;
    }
  }
}

static void
cheats_toggle_free_camera(cheats_t *cheats)
{
  uobject_t    *manager  = cheats_camera_manager(cheats);
  uobject_t    *modifier = unreal_fweak_object_resolve(cheats->free_camera_weak);
  cheats_call_t call;

  if (cheats->free_camera_on) {
    if (manager && modifier && cheats_call_begin(&call, manager, STR_LIT("RemoveCameraModifier"))) {
      uobject_t **param = cheats_call_param(&call, STR_LIT("ModifierToRemove"));
      if (param) {
        *param = modifier;
        cheats_call(&call);
      }
    }

    mem_zero(&cheats->free_camera_weak, sizeof(cheats->free_camera_weak));
    cheats->free_camera_on = false;
    LOG_INFO("cheats: free camera off");
    return;
  }

  uclass_t *cls = unreal_uclass_find(STR_LIT("CameraModifier"), false, true);
  if (!manager || !cls || !cheats_call_begin(&call, manager, STR_LIT("AddNewCameraModifier"))) {
    LOG_ERROR("cheats: the free camera needs a loaded save");
    return;
  }

  uclass_t **param = cheats_call_param(&call, STR_LIT("ModifierClass"));
  if (param) {
    *param = cls;
    cheats_call(&call);
  }

  uobject_t **added = cheats_call_param(&call, STR_LIT("ReturnValue"));
  if (!added || !*added) {
    LOG_ERROR("cheats: the free camera could not be added to the camera");
    return;
  }

  cheats_free_camera_last(manager, *added);
  unreal_fweak_object_from_object(*added, &cheats->free_camera_weak);

  cheats->free_camera_has_view    = false;
  cheats->free_camera_mouse_x     = 0.0f;
  cheats->free_camera_mouse_y     = 0.0f;
  cheats->free_camera_cursor_seen = false;
  cheats->free_camera_time_us     = time_now_us();
  cheats->free_camera_on          = true;
  LOG_INFO("cheats: free camera on");
}

static float
cheats_key_axis(input_key_kind_t positive, input_key_kind_t negative)
{
  return (input_key_is_down(positive) ? 1.0f : 0.0f) - (input_key_is_down(negative) ? 1.0f : 0.0f);
}

static float
cheats_stick(input_key_kind_t axis)
{
  float value = input_key_get_analog_value(axis);
  return fabsf(value) < 0.15f ? 0.0f : value;
}

static void
cheats_tick_free_camera(cheats_t *cheats)
{
  if (!cheats->free_camera_on) {
    return;
  }

  if (!unreal_fweak_object_resolve(cheats->free_camera_weak)) {
    cheats->free_camera_on = false;
    LOG_INFO("cheats: free camera off");
    return;
  }

  uint64_t now   = time_now_us();
  float    delta = MIN_VAL((float)(now - cheats->free_camera_time_us) / 1e6f, 0.1f);

  cheats->free_camera_time_us = now;

  if (!cheats->free_camera_has_view) {
    return;
  }

  float *rotation = cheats->free_camera_rotation; // pitch, yaw, roll
  float *location = cheats->free_camera_location;

  rotation[1] += cheats->free_camera_mouse_x * CHEATS_FREE_CAMERA_MOUSE_TURN + cheats_stick(INPUT_KEY_GAMEPAD_RIGHT_X) * CHEATS_FREE_CAMERA_TURN * delta;
  rotation[0] += -cheats->free_camera_mouse_y * CHEATS_FREE_CAMERA_MOUSE_TURN + cheats_stick(INPUT_KEY_GAMEPAD_RIGHT_Y) * CHEATS_FREE_CAMERA_TURN * delta;
  rotation[0]  = CLAMP(rotation[0], -89.0f, 89.0f);
  rotation[1]  = fmodf(rotation[1], 360.0f);
  rotation[2]  = 0.0f;

  cheats->free_camera_mouse_x = 0.0f;
  cheats->free_camera_mouse_y = 0.0f;

  float forward = cheats_key_axis(INPUT_KEY_W, INPUT_KEY_S) + cheats_stick(INPUT_KEY_GAMEPAD_LEFT_Y);
  float right   = cheats_key_axis(INPUT_KEY_D, INPUT_KEY_A) + cheats_stick(INPUT_KEY_GAMEPAD_LEFT_X);
  float up      = cheats_key_axis(INPUT_KEY_E, INPUT_KEY_Q) +
                  input_key_get_analog_value(INPUT_KEY_GAMEPAD_RT_AXIS) - input_key_get_analog_value(INPUT_KEY_GAMEPAD_LT_AXIS);

  float pitch = rotation[0] * 3.14159265f / 180.0f;
  float yaw   = rotation[1] * 3.14159265f / 180.0f;
  float step  = mod_manager_cfg_get_float(&globals.mod_manager, cheats->cfg.free_camera_speed_h) * delta;

  location[0] += (forward * cosf(pitch) * cosf(yaw) - right * sinf(yaw)) * step;
  location[1] += (forward * cosf(pitch) * sinf(yaw) + right * cosf(yaw)) * step;
  location[2] += (forward * sinf(pitch) + up) * step;
}

static void
cheats_free_camera_view(cheats_t *cheats, ufunc_t *func, void *params)
{
  ustruct_t *type          = (ustruct_t *)func;
  float     *view_location = cheats_prop_ptr(params, type, STR_LIT("ViewLocation"), NULL);
  float     *view_rotation = cheats_prop_ptr(params, type, STR_LIT("ViewRotation"), NULL);
  float     *new_location  = cheats_prop_ptr(params, type, STR_LIT("NewViewLocation"), NULL);
  float     *new_rotation  = cheats_prop_ptr(params, type, STR_LIT("NewViewRotation"), NULL);
  float     *new_fov       = cheats_prop_ptr(params, type, STR_LIT("NewFOV"), NULL);
  float      fov           = mod_manager_cfg_get_float(&globals.mod_manager, cheats->cfg.free_camera_fov_h);

  if (!view_location || !view_rotation || !new_location || !new_rotation) {
    return;
  }

  if (!cheats->free_camera_has_view) {
    memcpy(cheats->free_camera_location, view_location, sizeof(cheats->free_camera_location));
    memcpy(cheats->free_camera_rotation, view_rotation, sizeof(cheats->free_camera_rotation));
    cheats->free_camera_has_view = true;

    /* the game's angles may be anywhere in 0..360: looking down is then near 360, not below 0 */
    for (int i = 0; i < 3; ++i) {
      float *angle = &cheats->free_camera_rotation[i];
      *angle       = fmodf(*angle, 360.0f);
      *angle      += *angle > 180.0f ? -360.0f : *angle < -180.0f ? 360.0f : 0.0f;
    }
  }

  memcpy(new_location, cheats->free_camera_location, sizeof(cheats->free_camera_location));
  memcpy(new_rotation, cheats->free_camera_rotation, sizeof(cheats->free_camera_rotation));

  if (new_fov && fov > 0.0f) {
    *new_fov = fov;
  }
}

static bool
cheats_input(mod_handle_t h, input_event_t *ev)
{
  (void)h;

  cheats_t *cheats = &g_cheats;
  if (!cheats->inited || !cheats->free_camera_on) {
    return false;
  }

  switch (ev->kind) {
    case INPUT_EVENT_MOUSE_MOVE: {
      bool moved = ev->screen_x != cheats->free_camera_cursor_x || ev->screen_y != cheats->free_camera_cursor_y;
      if (cheats->free_camera_cursor_seen) {
        cheats->free_camera_mouse_x += moved ? (float)ev->screen_x - (float)cheats->free_camera_cursor_x : ev->delta_x;
        cheats->free_camera_mouse_y += moved ? (float)ev->screen_y - (float)cheats->free_camera_cursor_y : ev->delta_y;
      }

      cheats->free_camera_cursor_seen = true;
      cheats->free_camera_cursor_x    = ev->screen_x;
      cheats->free_camera_cursor_y    = ev->screen_y;
      return true;
    }

    case INPUT_EVENT_ANALOG: {
      return ev->key >= INPUT_KEY_GAMEPAD_LEFT_X && ev->key <= INPUT_KEY_GAMEPAD_RT_AXIS;
    }

    case INPUT_EVENT_KEY_DOWN:
    case INPUT_EVENT_KEY_UP: {
      switch (ev->key) {
        case INPUT_KEY_W:
        case INPUT_KEY_A:
        case INPUT_KEY_S:
        case INPUT_KEY_D:
        case INPUT_KEY_Q:
        case INPUT_KEY_E:
        case INPUT_KEY_GAMEPAD_LT:
        case INPUT_KEY_GAMEPAD_RT: {
          return true;
        }

        default: {
          return ev->key >= INPUT_KEY_GAMEPAD_LEFT_STICK_UP && ev->key <= INPUT_KEY_GAMEPAD_RIGHT_STICK_RIGHT;
        }
      }
    }

    default: {
      return false;
    }
  }
}

static bool
cheats_save_busy(void)
{
  cheats_call_t call;
  if (!cheats_call_begin(&call, cheats_find_live(STR_LIT("HbkSaveGameManager")), STR_LIT("IsWorkingJob"))) {
    return false;
  }

  cheats_call(&call);

  bool *busy = cheats_call_param(&call, STR_LIT("ReturnValue"));
  return busy && *busy;
}

static void
cheats_teleport(cheats_t *cheats, cheats_checkpoint_t *checkpoint)
{
  if (cheats_in_hideout(cheats)) {
    LOG_ERROR("cheats: teleport does not work in the hideout: leave it for a stage first");
    return;
  }

  /* only in game: loaded from a menu, the save fails to load */
  uobject_t    *player = cheats_player_character(cheats);
  uclass_t     *cls    = unreal_uclass_find(STR_LIT("HbkSaveGameBlueprintAsyncSaveGame"), false, true);
  cheats_call_t call;

  if (!player || !cheats_game_mode(cheats) || cheats->teleport_saving || cheats_save_busy()) {
    LOG_ERROR("cheats: teleport needs a loaded save, with no save in progress");
    return;
  }

  if (!cls || !cls->cdo || !cheats_call_begin(&call, cls->cdo, STR_LIT("RequestAutoSaveGameOnTransferStageDatas"))) {
    LOG_ERROR("cheats: the game's stage save was not found");
    return;
  }

  uobject_t **context = cheats_call_param(&call, STR_LIT("WorldContextObject"));
  fstring_t  *level   = cheats_call_param(&call, STR_LIT("LevelName"));
  fstring_t  *spawn   = cheats_call_param(&call, STR_LIT("SpawnSpotName"));
  uobject_t **action  = cheats_call_param(&call, STR_LIT("ReturnValue"));

  if (!context || !level || !spawn || !action) {
    LOG_ERROR("cheats: the game's stage save was not found");
    return;
  }

  temp_t tmp = temp_begin();
  {
    str_t spawn_name = checkpoint->spawn.cmp_idx ? unreal_fname_to_str(checkpoint->spawn, tmp.alloc) : STR_NULL;

    /* an empty spawn point is the stage's default start */
    *context = player;
    *level   = unreal_fstring_from_str(checkpoint->level, tmp.alloc);
    if (!str_is_empty(spawn_name)) {
      *spawn = unreal_fstring_from_str(spawn_name, tmp.alloc);
    }

    LOG_INFO("cheats: teleporting to %s (%.*s, %.*s)", checkpoint->label, STR_ARG(checkpoint->level), STR_ARG(spawn_name));

    cheats_call(&call);
  }
  temp_end(tmp);

  if (!*action || !cheats_call_begin(&call, *action, STR_LIT("Activate"))) {
    LOG_ERROR("cheats: the game did not start its stage save");
    return;
  }

  cheats_call(&call);

  cheats->teleport_saving   = true;
  cheats->teleport_saw_save = false;
  cheats->teleport_frames   = 0;
}

/* the save runs a few jobs one after another: the save is loaded once none has run for a while */
static void
cheats_teleport_load(cheats_t *cheats)
{
  cheats->teleport_frames += 1;

  if (cheats_save_busy()) {
    cheats->teleport_saw_save = true;
    cheats->teleport_frames   = 0;
    return;
  }

  if (!cheats->teleport_saw_save) {
    if (cheats->teleport_frames > 300) {
      LOG_ERROR("cheats: the game did not save, teleport canceled");
      cheats->teleport_saving = false;
    }
    return;
  }

  if (cheats->teleport_frames < 10) {
    return;
  }

  cheats->teleport_saving = false;

  uobject_t    *game_mode = cheats_game_mode(cheats);
  cheats_call_t call;

  if (!game_mode || !cheats_call_begin(&call, game_mode, STR_LIT("LoadGame"))) {
    LOG_ERROR("cheats: teleport needs a loaded save");
    return;
  }

  uobject_t **context = cheats_call_param(&call, STR_LIT("WorldContextObject"));
  if (context) {
    *context = game_mode;
  }

  cheats_call(&call);
}

static void
cheats_draw_teleport(cheats_t *cheats, struct nk_context *ctx)
{
  cheats_load_checkpoints(cheats);

  if (!cheats->stage_count) {
    nk_layout_row_dynamic(ctx, 22.0f, 1);
    nk_label(ctx, "The game has not loaded its checkpoint list yet", NK_TEXT_LEFT);
    return;
  }

  if (!cheats_player_character(cheats)) {
    nk_layout_row_dynamic(ctx, 22.0f, 1);
    nk_label(ctx, "Load a save to teleport", NK_TEXT_LEFT);
    return;
  }

  if (cheats_in_hideout(cheats)) {
    nk_layout_row_dynamic(ctx, 22.0f, 1);
    nk_label(ctx, "Teleport does not work in the hideout: leave it for a stage first", NK_TEXT_LEFT);
    return;
  }

  cheats->stage_index = CLAMP(cheats->stage_index, 0, cheats->stage_count - 1);
  cheats_stage_t *stage = &cheats->stages[cheats->stage_index];

  const char *stage_labels[64];
  int         stage_count = MIN_VAL(cheats->stage_count, (int)COUNTOF(stage_labels));
  for (int i = 0; i < stage_count; ++i) {
    stage_labels[i] = cheats->stages[i].label;
  }

  nk_layout_row_dynamic(ctx, 26.0f, 3);

  /* popups as tall as their entries: a tall one opens upwards from the bottom of the window, far away */
  float stage_h = MIN_VAL(300.0f, (float)stage_count * 28.0f + 16.0f);
  int   picked  = nk_combo(ctx, stage_labels, stage_count, cheats->stage_index, 24, nk_vec2(300.0f, stage_h));
  if (picked != cheats->stage_index) {
    cheats->stage_index      = picked;
    cheats->checkpoint_index = 0;
    stage                    = &cheats->stages[picked];
  }

  cheats->checkpoint_index = CLAMP(cheats->checkpoint_index, 0, MAX_VAL(stage->count - 1, 0));

  if (nk_combo_begin_label(ctx, stage->count ? cheats->checkpoints[stage->first + cheats->checkpoint_index].label : "",
                           nk_vec2(320.0f, MIN_VAL(360.0f, (float)stage->count * 28.0f + 16.0f)))) {
    nk_layout_row_dynamic(ctx, 24.0f, 1);

    for (int i = 0; i < stage->count; ++i) {
      if (nk_combo_item_label(ctx, cheats->checkpoints[stage->first + i].label, NK_TEXT_LEFT)) {
        cheats->checkpoint_index = i;
      }
    }

    nk_combo_end(ctx);
  }

  if (nk_button_label(ctx, "Teleport") && stage->count) {
    cheats->teleport_request = stage->first + cheats->checkpoint_index + 1;
  }

  nk_layout_row_dynamic(ctx, 20.0f, 1);
  nk_label_colored(ctx, "Loads the save at the checkpoint: progress since the last save is lost", NK_TEXT_LEFT, UI_C_TEXT_DIM);
}

static const char *g_ability_labels[] = {
  "", "Beat hit", "Special attack", "Dodge", "Air dodge", "Rhythm dodge", "Magnet", "Magnet backstab", "Parry", "Air parry",
  "Directional parry", "Partner call",
};

static const struct {
  int         flag;
  const char *label;
} g_partners[] = {
  {1,  "808"       },
  {2,  "Peppermint"},
  {4,  "Macaron"   },
  {8,  "Korsica"   },
  {16, "CNMN"      },
};

static void *
cheats_state_prop(str_t name)
{
  uobject_t *manager = cheats_player_manager(&g_cheats);
  fprop_t   *info    = NULL;
  void      *value   = manager ? cheats_prop_ptr(manager, (ustruct_t *)manager->cls, STR_LIT("PlayerStateInfo"), &info) : NULL;

  if (!value || unreal_fprop_get_kind(info) != UNREAL_PROP_KIND_STRUCT) {
    return NULL;
  }

  return cheats_prop_ptr(value, (ustruct_t *)((fprop_struct_t *)info)->script_struct, name, NULL);
}

/* the player state's inventory: a map from the inventory category to a list of items and their counts */
static fprop_map_t *
cheats_inventory_map(void **out_map)
{
  fprop_t    *inventory_prop = NULL;
  uobject_t  *manager        = cheats_player_character(&g_cheats) ? cheats_player_manager(&g_cheats) : NULL;
  fprop_t    *state_prop     = NULL;
  void       *state          = manager ? cheats_prop_ptr(manager, (ustruct_t *)manager->cls, STR_LIT("PlayerStateInfo"), &state_prop) : NULL;

  if (!state || unreal_fprop_get_kind(state_prop) != UNREAL_PROP_KIND_STRUCT) {
    return NULL;
  }

  void *inventory = cheats_prop_ptr(state, (ustruct_t *)((fprop_struct_t *)state_prop)->script_struct, STR_LIT("PlayerInventory"), &inventory_prop);
  if (!inventory || unreal_fprop_get_kind(inventory_prop) != UNREAL_PROP_KIND_STRUCT) {
    return NULL;
  }

  uobject_t **data = cheats_prop_ptr(inventory, (ustruct_t *)((fprop_struct_t *)inventory_prop)->script_struct, STR_LIT("InventoryCategoryData"), NULL);
  if (!data || !*data || !unreal_uobject_is_valid(*data)) {
    return NULL;
  }

  fprop_t *map_prop = NULL;
  void    *map      = cheats_prop_ptr(*data, (ustruct_t *)(*data)->cls, STR_LIT("Map"), &map_prop);

  if (!map || unreal_fprop_get_kind(map_prop) != UNREAL_PROP_KIND_MAP) {
    return NULL;
  }

  *out_map = map;
  return (fprop_map_t *)map_prop;
}

/* Counts what the player has of each item. An item can be in its category's list and in the one of what was
 * taken since the last save: the counts add up, and the first list it is in is the one changed. */
static bool
cheats_scan_inventory(cheats_t *cheats)
{
  cheats_load_items(cheats);

  if (!cheats->items) {
    return false;
  }

  mem_zero(cheats->owned, sizeof(cheats->owned[0]) * (size_t)cheats->item_count);
  mem_zero(cheats->owned_at, sizeof(cheats->owned_at[0]) * (size_t)cheats->item_count);

  void        *map  = NULL;
  fprop_map_t *prop = cheats_inventory_map(&map);

  if (!prop || !prop->val_prop || unreal_fprop_get_kind(prop->val_prop) != UNREAL_PROP_KIND_STRUCT) {
    return false;
  }

  fprop_t *list_prop = unreal_ustruct_find_prop((ustruct_t *)((fprop_struct_t *)prop->val_prop)->script_struct, STR_LIT("List"));
  fprop_t *item_prop = list_prop && unreal_fprop_get_kind(list_prop) == UNREAL_PROP_KIND_ARRAY ? ((fprop_array_t *)list_prop)->inner : NULL;

  if (!item_prop || unreal_fprop_get_kind(item_prop) != UNREAL_PROP_KIND_STRUCT) {
    return false;
  }

  ustruct_t *item_type = (ustruct_t *)((fprop_struct_t *)item_prop)->script_struct;
  fprop_t   *id_prop   = unreal_ustruct_find_prop(item_type, STR_LIT("InventoryId"));
  fprop_t   *count     = unreal_ustruct_find_prop(item_type, STR_LIT("Count"));

  if (!id_prop || !count) {
    return false;
  }

  cheats->inventory = (cheats_inventory_t){
    .item_prop    = item_prop,
    .id_offset    = id_prop->offset_internal,
    .count_offset = count->offset_internal,
  };

  for (int32_t i = 0, max = unreal_map_max_index(map, prop); i < max; ++i) {
    uint8_t *value = unreal_map_is_valid_index(map, prop, i) ? unreal_map_get_value(map, prop, i) : NULL;
    if (!value) {
      continue;
    }

    tarray_uint8_t *list = (tarray_uint8_t *)(value + list_prop->offset_internal);

    for (int32_t j = 0; j < list->num; ++j) {
      uint8_t *entry = list->data + (size_t)j * (size_t)item_prop->elem_size;
      int      item  = cheats_item_find(cheats, ((fgameplay_tag_t *)(entry + cheats->inventory.id_offset))->tag_name);

      if (item < 0) {
        continue;
      }

      cheats->owned[item] += *(int32_t *)(entry + cheats->inventory.count_offset);

      if (!cheats->owned_at[item].list) {
        cheats->owned_at[item] = (cheats_owned_t){.list = list, .index = j};
      }
    }
  }

  return true;
}

/* More are taken through the game; fewer are written to the list, and none takes the item away */
static void
cheats_set_item_count(cheats_t *cheats, int item, int count)
{
  cheats_owned_t *at   = &cheats->owned_at[item];
  int             have = cheats->owned[item];

  if (count > have) {
    cheats_give_item(cheats, &cheats->items[item], count - have);
    cheats_scan_inventory(cheats);

    cheats->not_kept[item] = cheats->owned[item] <= have;
    return;
  } else if (count < have && at->list && at->index < at->list->num) {
    int32_t  size  = cheats->inventory.item_prop->elem_size;
    uint8_t *entry = at->list->data + (size_t)at->index * (size_t)size;
    int32_t *first = (int32_t *)(entry + cheats->inventory.count_offset);
    int32_t  left  = count - (have - *first);

    if (left > 0) {
      *first = left;
    } else {
      unreal_fprop_destroy_value(cheats->inventory.item_prop, entry);
      memmove(entry, entry + size, (size_t)(at->list->num - at->index - 1) * (size_t)size);
      at->list->num -= 1;
    }

    LOG_INFO("cheats: %.*s set to %d", STR_ARG(cheats->items[item].tag), count);
  }

  cheats_scan_inventory(cheats);
}

static bool
cheats_count_row(struct nk_context *ctx, const char *label, int *value, int max)
{
  nk_layout_row_template_begin(ctx, 26.0f);
  nk_layout_row_template_push_dynamic(ctx);
  nk_layout_row_template_push_static(ctx, 180.0f);
  nk_layout_row_template_end(ctx);

  nk_label(ctx, label, NK_TEXT_LEFT);

  int before = *value;
  nk_property_int(ctx, "#", 0, value, max, 1, 1.0f);
  return *value != before;
}

static void
cheats_free_camera_slider(struct nk_context *ctx, const char *label, mod_cfg_handle_t h, float min, float max, float step)
{
  float value = mod_manager_cfg_get_float(&globals.mod_manager, h);
  char  text[64];

  if (value <= 0.0f) {
    snprintf(text, sizeof(text), "%s: the game's", label);
  } else {
    snprintf(text, sizeof(text), "%s: %.0f", label, value);
  }

  nk_layout_row_template_begin(ctx, 24.0f);
  nk_layout_row_template_push_static(ctx, 240.0f);
  nk_layout_row_template_push_dynamic(ctx);
  nk_layout_row_template_end(ctx);

  nk_label(ctx, text, NK_TEXT_LEFT);

  if (nk_slider_float(ctx, min, &value, max, step)) {
    mod_manager_cfg_set_float(&globals.mod_manager, h, value);
  }
}

static void
cheats_draw_general(cheats_t *cheats, struct nk_context *ctx)
{
  if (cheats_player_character(cheats)) {
    nk_layout_row_dynamic(ctx, 26.0f, 1);

    if (nk_widget_is_hovered(ctx)) {
      nk_tooltip(ctx, "For when the player is stuck and does not move after an event");
    }

    if (nk_button_label(ctx, "Return control to the player")) {
      cheats_return_control(cheats);
    }

    if (nk_widget_is_hovered(ctx)) {
      nk_tooltip(ctx, "WASD or the left stick move, the mouse or the right stick look, Q/E or LT/RT go down and up; press again to go back to the player");
    }

    if (nk_button_label(ctx, cheats->free_camera_on ? "Turn the free camera off" : "Free camera")) {
      cheats_toggle_free_camera(cheats);
    }

    cheats_free_camera_slider(ctx, "Free camera speed", cheats->cfg.free_camera_speed_h, 50.0f, 20000.0f, 50.0f);
    cheats_free_camera_slider(ctx, "Free camera FOV", cheats->cfg.free_camera_fov_h, 0.0f, 170.0f, 1.0f);
  }

  int money = cheats_get_money(cheats);

  if (money < 0 || !cheats_scan_inventory(cheats)) {
    nk_layout_row_dynamic(ctx, 22.0f, 1);
    nk_label(ctx, "Load a save to change these", NK_TEXT_LEFT);
    return;
  }

  if (cheats_count_row(ctx, "Gears", &money, 99999999)) {
    cheats_set_money(cheats, money);
  }

  int circuits = cheats_get_count(STR_LIT("GetCircuitNum"));
  int before   = circuits;

  if (circuits >= 0 && cheats_count_row(ctx, "Circuits", &circuits, 9999)) {
    cheats_add_count(STR_LIT("AddCircuitNum"), circuits - before);
  }

  int ticket = cheats_item_find_tag(cheats, STR_LIT("Inventory.Variable.Ticket"));
  if (ticket >= 0) {
    int tickets = cheats->owned[ticket];

    if (cheats_count_row(ctx, "Tickets", &tickets, 9999)) {
      cheats_set_item_count(cheats, ticket, tickets);
    }
  }
}

static int
cheats_worn_costumes(fname_t *worn, int max)
{
  uobject_t  *manager    = cheats_player_manager(&g_cheats);
  ustruct_t  *state_type = NULL;
  ustruct_t  *info_type  = NULL;
  void       *state      = manager ? cheats_struct_prop(manager, (ustruct_t *)manager->cls, STR_LIT("PlayerStateInfo"), &state_type) : NULL;
  void       *info       = state ? cheats_struct_prop(state, state_type, STR_LIT("PlayerCostumeInfo"), &info_type) : NULL;
  const char *maps[]     = {"CurrentCostumeTagMap", "PartnerCostumeMap"};
  int         count      = 0;

  for (int m = 0; m < COUNTOF(maps) && info; ++m) {
    fprop_t *prop = NULL;
    void    *map  = cheats_prop_ptr(info, info_type, str_from_cstr(maps[m]), &prop);

    if (!map || unreal_fprop_get_kind(prop) != UNREAL_PROP_KIND_MAP) {
      continue;
    }

    for (int32_t i = 0, end = unreal_map_max_index(map, (fprop_map_t *)prop); i < end && count < max; ++i) {
      fgameplay_tag_t *tag = unreal_map_is_valid_index(map, (fprop_map_t *)prop, i) ? unreal_map_get_value(map, (fprop_map_t *)prop, i) : NULL;

      if (tag) {
        worn[count++] = tag->tag_name;
      }
    }
  }

  return count;
}

static void
cheats_wear_costume(cheats_t *cheats, cheats_item_t *item)
{
  uobject_t    *manager = cheats_find_live(STR_LIT("HbkInventoryManager"));
  cheats_call_t call;

  if (!cheats->equip || !cheats_call_begin(&call, manager, STR_LIT("Blueprint_GetInventoryObject"))) {
    return;
  }

  fgameplay_tag_t *key = cheats_call_param(&call, STR_LIT("Key"));
  if (!key) {
    return;
  }

  *key = item->id;
  cheats_call(&call);

  uobject_t **costume = cheats_call_param(&call, STR_LIT("ReturnValue"));
  uint8_t    *wearer  = costume && *costume ? cheats_prop_ptr(*costume, (ustruct_t *)(*costume)->cls, STR_LIT("WearCharacterType"), NULL) : NULL;

  if (!wearer) {
    return;
  }

  bool shop_open = cheats_object_prop(manager, STR_LIT("PlayerEquipController")) != NULL;
  if (!shop_open) {
    cheats->equip_create(manager);
  }

  uobject_t *controller = cheats_object_prop(manager, STR_LIT("PlayerEquipController"));
  bool       worn       = controller && cheats->equip(controller, *wearer, *costume);

  if (!shop_open) {
    cheats->equip_release(manager);
  }

  if (worn) {
    LOG_INFO("cheats: wearing %.*s", STR_ARG(item->tag));
  } else {
    LOG_ERROR("cheats: could not wear %.*s", STR_ARG(item->tag));
  }
}

static void
cheats_equip_special_attack(cheats_t *cheats, cheats_item_t *item, int32_t slot)
{
  uobject_t *manager = cheats_find_live(STR_LIT("HbkInventoryManager"));
  if (!manager || !cheats->equip_attack) {
    return;
  }

  bool shop_open = cheats_object_prop(manager, STR_LIT("PlayerEquipController")) != NULL;
  if (!shop_open) {
    cheats->equip_create(manager);
  }

  uobject_t      *controller = cheats_object_prop(manager, STR_LIT("PlayerEquipController"));
  fgameplay_tag_t tag        = item->id;
  uint8_t         result     = controller ? cheats->equip_attack(controller, &tag, slot) : 0;

  if (!shop_open) {
    cheats->equip_release(manager);
  }

  if (result == 1) {
    LOG_INFO("cheats: %.*s equipped in slot %d", STR_ARG(item->tag), slot + 1);
  } else {
    LOG_ERROR("cheats: could not equip %.*s in slot %d", STR_ARG(item->tag), slot + 1);
  }
}

static bool
cheats_is_special_attack(int category)
{
  return strcmp(g_item_categories[category].prefix, "Inventory.SpecialAttack.") == 0;
}

#define CHEATS_ROW_HEIGHT 24.0f

static void
cheats_rows_in_view(struct nk_context *ctx, int count, int *first, int *last)
{
  const struct nk_panel *layout = ctx->current->layout;
  float                  step   = CHEATS_ROW_HEIGHT + ctx->style.window.spacing.y;
  float                  top    = layout->at_y + layout->row.height - (float)*layout->offset_y;
  int                    margin = 3;

  *first = NK_CLAMP(0, (int)floorf((layout->clip.y - top) / step) - margin, count);
  *last  = NK_CLAMP(*first, (int)ceilf((layout->clip.y + layout->clip.h - top) / step) + margin, count);
}

static void
cheats_skip_rows(struct nk_context *ctx, int rows)
{
  if (rows <= 0) {
    return;
  }

  float spacing = ctx->style.window.spacing.y;

  nk_layout_row_dynamic(ctx, (float)rows * (CHEATS_ROW_HEIGHT + spacing) - spacing, 1);
  nk_spacer(ctx);
}

static void
cheats_draw_item_table(cheats_t *cheats, struct nk_context *ctx, int category)
{
  bool    costume = g_item_categories[category].costume;
  bool    attack  = cheats_is_special_attack(category) && cheats->equip_attack;
  fname_t worn[32];
  int     worn_count = costume ? cheats_worn_costumes(worn, COUNTOF(worn)) : 0;

  nk_layout_row_dynamic(ctx, 26.0f, 1);

  if (nk_button_label(ctx, "Give every item")) {
    for (int i = 0; i < cheats->item_count; ++i) {
      if (cheats->items[i].category != category) {
        continue;
      }

      if (cheats->items[i].store == CHEATS_STORE_USED_UP) {
        cheats_give_item(cheats, &cheats->items[i], 1);
      } else {
        cheats_set_item_count(cheats, i, cheats->owned[i] + 1);
      }
    }
  }

  int rows = 0;
  for (int i = 0; i < cheats->item_count; ++i) {
    rows += cheats->items[i].category == category;
  }

  int first = 0;
  int last  = 0;
  cheats_rows_in_view(ctx, rows, &first, &last);
  cheats_skip_rows(ctx, first);

  for (int i = 0, row = -1; i < cheats->item_count; ++i) {
    cheats_item_t *item = &cheats->items[i];
    if (item->category != category) {
      continue;
    }

    row += 1;
    if (row < first || row >= last) {
      continue;
    }

    bool is_worn = false;
    for (int w = 0; w < worn_count && !is_worn; ++w) {
      is_worn = unreal_fname_equal(worn[w], item->id.tag_name, false);
    }

    nk_layout_row_template_begin(ctx, CHEATS_ROW_HEIGHT);
    nk_layout_row_template_push_dynamic(ctx);
    nk_layout_row_template_push_dynamic(ctx);
    nk_layout_row_template_push_static(ctx, costume || attack ? 100.0f : 140.0f);
    if (costume) {
      nk_layout_row_template_push_static(ctx, 60.0f);
    } else if (attack) {
      nk_layout_row_template_push_static(ctx, 60.0f);
      nk_layout_row_template_push_static(ctx, 60.0f);
    }
    nk_layout_row_template_end(ctx);

    /* the columns are narrow: the whole name and tag are in a tooltip */
    if (nk_widget_is_hovered(ctx)) {
      nk_tooltip_text(ctx, (const char *)item->name.data, (int)item->name.len);
    }

    if (is_worn) {
      nk_text_colored(ctx, (const char *)item->name.data, (int)item->name.len, NK_TEXT_LEFT, UI_C_GOLD);
    } else {
      nk_text(ctx, (const char *)item->name.data, (int)item->name.len, NK_TEXT_LEFT);
    }

    if (nk_widget_is_hovered(ctx)) {
      nk_tooltip_text(ctx, (const char *)item->tag.data, (int)item->tag.len);
    }

    nk_text_colored(ctx, (const char *)item->tag.data + 10, (int)item->tag.len - 10, NK_TEXT_LEFT, UI_C_TEXT_DIM);

    if (cheats->not_kept[i] && cheats->owned[i] <= 0) {
      if (nk_widget_is_hovered(ctx)) {
        nk_tooltip(ctx, "The game takes this one but does not keep it in the inventory");
      }

      nk_label_colored(ctx, "Not kept", NK_TEXT_CENTERED, UI_C_TEXT_DIM);
      continue;
    }

    /* the gamepad focus is on the count: its tooltip names the item too */
    if (nk_widget_is_hovered(ctx)) {
      char text[256];
      snprintf(text, sizeof(text), "%.*s (%.*s)", STR_ARG(item->name), STR_ARG(item->tag));
      nk_tooltip(ctx, text);
    }

    /* used up when taken: there is no count to show */
    if (item->store == CHEATS_STORE_USED_UP) {
      if (nk_button_label(ctx, "Give")) {
        cheats_give_item(cheats, item, 1);
      }

      continue;
    }

    int count = cheats->owned[i];
    nk_property_int(ctx, "#", 0, &count, 9999, 1, 1.0f);

    if (count != cheats->owned[i]) {
      cheats_set_item_count(cheats, i, count);
    }

    if ((!costume && !attack) || cheats->owned[i] <= 0) {
      continue;
    }

    nk_hash count_region = nk_nav_set_region(ctx, costume ? NK_GET_ID_STRING(ctx, "cheats.wear") : NK_GET_ID_STRING(ctx, "cheats.slot1"));

    if (costume && nk_button_label(ctx, "Set")) {
      cheats_wear_costume(cheats, item);
    }

    if (attack) {
      if (nk_button_label(ctx, "Slot 1")) {
        cheats_equip_special_attack(cheats, item, 0);
      }

      nk_nav_set_region(ctx, NK_GET_ID_STRING(ctx, "cheats.slot2"));

      if (nk_button_label(ctx, "Slot 2")) {
        cheats_equip_special_attack(cheats, item, 1);
      }
    }

    nk_nav_set_region(ctx, count_region);
  }

  cheats_skip_rows(ctx, rows - last);
}

static void
cheats_draw_items(cheats_t *cheats, struct nk_context *ctx)
{
  if (!cheats_scan_inventory(cheats)) {
    nk_layout_row_dynamic(ctx, 22.0f, 1);
    nk_label(ctx, cheats->items ? "Load a save to change the items" : "The game has not loaded its item list yet", NK_TEXT_LEFT);
    return;
  }

  for (int c = 0; c < COUNTOF(g_item_categories); ++c) {
    if (!g_item_categories[c].costume) {
      if (nk_tree_state_push(ctx, NK_TREE_NODE, g_item_categories[c].label, &cheats->item_open[c])) {
        cheats_draw_item_table(cheats, ctx, c);
        nk_tree_pop(ctx);
      }

      continue;
    }

    /* the costume nodes are drawn with the first of them */
    if (c > 0 && g_item_categories[c - 1].costume) {
      continue;
    }

    if (nk_tree_state_push(ctx, NK_TREE_NODE, "Costume", &cheats->costume_open)) {
      for (int k = c; k < COUNTOF(g_item_categories) && g_item_categories[k].costume; ++k) {
        if (nk_tree_state_push(ctx, NK_TREE_NODE, g_item_categories[k].label, &cheats->item_open[k])) {
          cheats_draw_item_table(cheats, ctx, k);
          nk_tree_pop(ctx);
        }
      }

      nk_tree_pop(ctx);
    }
  }
}

/* the tags of an ability, from the player manager's map of them by EHbkPlayerAppendAbilityType */
static fgameplay_tag_t *
cheats_ability_tag(int ability, fgameplay_tag_t **out_item)
{
  uobject_t *manager = cheats_player_manager(&g_cheats);
  fprop_t   *prop    = NULL;
  void      *map     = manager ? cheats_prop_ptr(manager, (ustruct_t *)manager->cls, STR_LIT("PlayerAbilityInfoMap"), &prop) : NULL;

  if (!map || unreal_fprop_get_kind(prop) != UNREAL_PROP_KIND_MAP) {
    return NULL;
  }

  fprop_map_t *map_prop = (fprop_map_t *)prop;
  uint8_t      key      = (uint8_t)ability;
  void        *info     = unreal_map_find_value_ptr(map, map_prop, &key);

  if (!info || unreal_fprop_get_kind(map_prop->val_prop) != UNREAL_PROP_KIND_STRUCT) {
    return NULL;
  }

  ustruct_t *type = (ustruct_t *)((fprop_struct_t *)map_prop->val_prop)->script_struct;

  *out_item = cheats_prop_ptr(info, type, STR_LIT("InventoryTag"), NULL);
  return cheats_prop_ptr(info, type, STR_LIT("AbilityTag"), NULL);
}

/* the ability's tag leaves the player's tags, and the item that teaches it the inventory */
static void
cheats_forget_ability(cheats_t *cheats, int ability)
{
  fgameplay_tag_t           *item_tag = NULL;
  fgameplay_tag_t           *tag      = cheats_ability_tag(ability, &item_tag);
  fgameplay_tag_container_t *tags     = cheats_state_prop(STR_LIT("AbilityTags"));

  if (!tag || !tags) {
    return;
  }

  for (int32_t i = 0; i < tags->gameplay_tags.num; ++i) {
    if (unreal_fname_equal(tags->gameplay_tags.data[i].tag_name, tag->tag_name, false)) {
      memmove(&tags->gameplay_tags.data[i], &tags->gameplay_tags.data[i + 1], sizeof(tags->gameplay_tags.data[0]) * (size_t)(tags->gameplay_tags.num - i - 1));
      tags->gameplay_tags.num -= 1;
      break;
    }
  }

  int item = item_tag && !unreal_fname_is_none(item_tag->tag_name) ? cheats_item_find(cheats, item_tag->tag_name) : -1;
  if (item >= 0 && cheats_scan_inventory(cheats) && cheats->owned[item] > 0) {
    cheats_set_item_count(cheats, item, 0);
  }

  LOG_INFO("cheats: ability %d forgotten", ability);
}

static void
cheats_unlock_all_skills(void)
{
  cheats_call_simple(STR_LIT("DebugOpenAllSkills"));

  cheats_call_t call;
  if (cheats_call_begin(&call, cheats_find_live(STR_LIT("HbkInventoryManager")), STR_LIT("GetSkillAll"))) {
    cheats_call(&call);
  }
}

/* the health bar and the reverb gauge grow with the items the game gives for them */
static void
cheats_max_growth(cheats_t *cheats, bool health)
{
  uobject_t *growth = cheats_find_live(STR_LIT("HbkPlayerGrowthComponent"));
  int32_t   *max    = growth ? cheats_prop_ptr(growth, (ustruct_t *)growth->cls, health ? STR_LIT("HealthGrowthMaxNum") : STR_LIT("GaugeGrowthMaxNum"), NULL) : NULL;
  int32_t   *step   = growth ? cheats_prop_ptr(growth, (ustruct_t *)growth->cls, STR_LIT("GaugeGrowthAmount"), NULL) : NULL;
  int        item   = cheats_item_find_tag(cheats, health ? STR_LIT("Inventory.Variable.LifeUp") : STR_LIT("Inventory.Variable.GaugeUp"));

  if (!max || item < 0) {
    return;
  }

  int now     = cheats_call_int(growth, health ? STR_LIT("GetCurrentHealthGrowthNum") : STR_LIT("GetCurrentGaugeGrowthAmount"));
  int missing = health ? *max - now : *max - now / MAX_VAL(step ? *step : 1, 1);

  if (missing > 0) {
    cheats_give_item(cheats, &cheats->items[item], missing);
  }
}

static void
cheats_draw_progress(cheats_t *cheats, struct nk_context *ctx)
{
  if (!cheats_player_character(cheats)) {
    nk_layout_row_dynamic(ctx, 22.0f, 1);
    nk_label(ctx, "Load a save to change the progress", NK_TEXT_LEFT);
    return;
  }

  nk_layout_row_dynamic(ctx, 26.0f, 3);

  if (nk_widget_is_hovered(ctx)) {
    nk_tooltip(ctx, "Unlocks all abilities, partners, combos, partner combos, special attacks, chips, additional chip slots and the special attack slot");
  }

  if (nk_button_label(ctx, "Unlock all skills")) {
    cheats_unlock_all_skills();
  }

  if (nk_widget_is_hovered(ctx)) {
    nk_tooltip(ctx, "Unlocks the maximum possible health bar");
  }

  if (nk_button_label(ctx, "Unlock max healthbar")) {
    cheats_max_growth(cheats, true);
  }

  if (nk_widget_is_hovered(ctx)) {
    nk_tooltip(ctx, "Unlocks the maximum possible reverb gauge");
  }

  if (nk_button_label(ctx, "Unlock max reverb gauge")) {
    cheats_max_growth(cheats, false);
  }

  if (nk_tree_state_push(ctx, NK_TREE_NODE, "Abilities", &cheats->abilities_open)) {
    for (int i = 1; i < COUNTOF(g_ability_labels); ++i) {
      nk_layout_row_template_begin(ctx, 24.0f);
      nk_layout_row_template_push_dynamic(ctx);
      nk_layout_row_template_push_static(ctx, 120.0f);
      nk_layout_row_template_end(ctx);

      nk_label(ctx, g_ability_labels[i], NK_TEXT_LEFT);

      int has = cheats_has_ability(i) ? 1 : 0;
      int now = has;

      nk_checkbox_label(ctx, "Unlocked", &now);

      if (now != has) {
        if (now) {
          cheats_learn_ability(i);
        } else {
          cheats_forget_ability(cheats, i);
        }
      }
    }

    nk_tree_pop(ctx);
  }

  if (nk_tree_state_push(ctx, NK_TREE_NODE, "Partners", &cheats->partners_open)) {
    uint8_t *joined = cheats_state_prop(STR_LIT("JoinedPartnerFlags"));

    for (int i = 0; i < COUNTOF(g_partners) && joined; ++i) {
      nk_layout_row_template_begin(ctx, 24.0f);
      nk_layout_row_template_push_dynamic(ctx);
      nk_layout_row_template_push_static(ctx, 120.0f);
      nk_layout_row_template_end(ctx);

      nk_label(ctx, g_partners[i].label, NK_TEXT_LEFT);

      int has = (*joined & g_partners[i].flag) ? 1 : 0;
      int now = has;

      nk_checkbox_label(ctx, "Joined", &now);

      if (now && !has) {
        cheats_join_partner(g_partners[i].flag);
      } else if (!now && has) {
        *joined &= (uint8_t)~g_partners[i].flag;
        LOG_INFO("cheats: partner %d left", g_partners[i].flag);
      }
    }

    nk_tree_pop(ctx);
  }
}

static void
cheats_set_hideout_flag(cheats_t *cheats, str_t flag, int value)
{
  uobject_t    *player = cheats_player_character(cheats);
  uclass_t     *cls    = unreal_uclass_find(STR_LIT("HbkGameFlagFunction"), false, true);
  cheats_call_t call;

  if (!player || !cls || !cls->cdo || !cheats_call_begin(&call, cls->cdo, STR_LIT("SetHideOutFlag"))) {
    return;
  }

  uobject_t **context = cheats_call_param(&call, STR_LIT("WorldContextObject"));
  fname_t    *name    = cheats_call_param(&call, STR_LIT("FlagName"));
  int32_t    *set     = cheats_call_param(&call, STR_LIT("SetFlag"));

  if (!context || !name || !set) {
    return;
  }

  *context = player;
  *name    = unreal_fname_from_str(flag, FNAME_FIND_OR_ADD);
  *set     = value;
  cheats_call(&call);

  LOG_INFO("cheats: hideout flag %.*s set to %d", STR_ARG(flag), value);
}

typedef struct cheats_challenges_s cheats_challenges_t;
struct cheats_challenges_s {
  void        *table;
  fprop_map_t *map;
  fprop_t     *key;
  fprop_t     *status;
  fprop_t     *now;
  fprop_t     *target;
  fprop_t     *fresh;
  fprop_t     *accepted;
};

static bool
cheats_find_challenges(str_t owner_class, cheats_challenges_t *out)
{
  uobject_t *owner         = cheats_find_live(owner_class);
  ustruct_t *progress_type = NULL;
  void      *progress      = owner ? cheats_struct_prop(owner, (ustruct_t *)owner->cls, STR_LIT("Progress"), &progress_type) : NULL;
  fprop_t   *table_prop    = NULL;
  void      *table         = progress ? cheats_prop_ptr(progress, progress_type, STR_LIT("ChallengeProgressTbl"), &table_prop) : NULL;

  if (!table || unreal_fprop_get_kind(table_prop) != UNREAL_PROP_KIND_MAP ||
      unreal_fprop_get_kind(((fprop_map_t *)table_prop)->val_prop) != UNREAL_PROP_KIND_STRUCT) {
    return false;
  }

  fprop_map_t *map  = (fprop_map_t *)table_prop;
  ustruct_t   *type = (ustruct_t *)((fprop_struct_t *)map->val_prop)->script_struct;

  *out = (cheats_challenges_t){
    .table    = table,
    .map      = map,
    .key      = unreal_ustruct_find_prop(type, STR_LIT("Key")),
    .status   = unreal_ustruct_find_prop(type, STR_LIT("Status")),
    .now      = unreal_ustruct_find_prop(type, STR_LIT("NowValue")),
    .target   = unreal_ustruct_find_prop(type, STR_LIT("TargetValue")),
    .fresh    = unreal_ustruct_find_prop(type, STR_LIT("bNewUnlocked")),
    .accepted = unreal_ustruct_find_prop(type, STR_LIT("bRewardAccept")),
  };

  return out->status && out->now && out->target;
}

#define CHEATS_CHALLENGE_UNLOCKED (2) /* EHbkHideOutChallengeStatus::Unlocked */

static int
cheats_reach_challenges(cheats_challenges_t *challenges)
{
  int reached = 0;

  for (int32_t i = 0, max = unreal_map_max_index(challenges->table, challenges->map); i < max; ++i) {
    uint8_t *param = unreal_map_is_valid_index(challenges->table, challenges->map, i) ? unreal_map_get_value(challenges->table, challenges->map, i) : NULL;

    if (!param || param[challenges->status->offset_internal] == CHEATS_CHALLENGE_UNLOCKED) {
      continue;
    }

    param[challenges->status->offset_internal]              = CHEATS_CHALLENGE_UNLOCKED;
    *(int32_t *)(param + challenges->now->offset_internal) = *(int32_t *)(param + challenges->target->offset_internal);

    if (challenges->fresh) {
      unreal_fprop_write_bool(challenges->fresh, param + challenges->fresh->offset_internal, true);
    }

    reached += 1;
  }

  return reached;
}

static void
cheats_unlock_wall_of_fame(void)
{
  cheats_challenges_t challenges;

  if (cheats_find_challenges(STR_LIT("HbkHideOutChallenge"), &challenges)) {
    LOG_INFO("cheats: %d challenges unlocked", cheats_reach_challenges(&challenges));
  }
}

static void
cheats_complete_arcade_challenges(void)
{
  cheats_challenges_t challenges;

  if (!cheats_find_challenges(STR_LIT("HbkHideOutExtraChallenge"), &challenges) || !challenges.key || !challenges.accepted) {
    LOG_ERROR("cheats: the arcade challenges were not found (load a save first)");
    return;
  }

  int reached  = cheats_reach_challenges(&challenges);
  int rewarded = 0;

  for (int32_t i = 0, max = unreal_map_max_index(challenges.table, challenges.map); i < max; ++i) {
    uint8_t      *param = unreal_map_is_valid_index(challenges.table, challenges.map, i) ? unreal_map_get_value(challenges.table, challenges.map, i) : NULL;
    bool          taken = true;
    cheats_call_t call;

    if (!param || !unreal_fprop_read_bool(challenges.accepted, param + challenges.accepted->offset_internal, &taken) || taken ||
        !cheats_call_static(&call, STR_LIT("HbkHideOutExtraChallengeFunction"), STR_LIT("AcceptHideOutExtraChallengeReward"))) {
      continue;
    }

    fname_t *key = cheats_call_param(&call, STR_LIT("ChallengeKey"));
    if (key) {
      *key = *(fname_t *)(param + challenges.key->offset_internal);
      cheats_call(&call);
      rewarded += 1;
    }
  }

  LOG_INFO("cheats: %d arcade challenges reached, %d rewards taken", reached, rewarded);
}

#define CHEATS_BPM_RUSH_RANK_S (4)

static void
cheats_unlock_bpm_rush_ex(void)
{
  uobject_t *manager   = cheats_find_live(STR_LIT("HbkProgressManager"));
  ustruct_t *data_type = NULL;
  ustruct_t *easy_type = NULL;
  void      *data      = manager ? cheats_struct_prop(manager, (ustruct_t *)manager->cls, STR_LIT("BPMRushProgressData"), &data_type) : NULL;
  void      *easy      = data ? cheats_struct_prop(data, data_type, STR_LIT("EasyResultData"), &easy_type) : NULL;
  fprop_t   *clear     = NULL;
  void      *cleared   = easy ? cheats_prop_ptr(easy, easy_type, STR_LIT("bGameClear"), &clear) : NULL;
  int32_t   *rank      = easy ? cheats_prop_ptr(easy, easy_type, STR_LIT("Rank"), NULL) : NULL;

  if (!cleared || !rank) {
    LOG_ERROR("cheats: the BPM RUSH progress was not found (load a save first)");
    return;
  }

  unreal_fprop_write_bool(clear, cleared, true);
  *rank = MAX_VAL(*rank, CHEATS_BPM_RUSH_RANK_S);

  LOG_INFO("cheats: BPM RUSH EX unlocked");
}

static bool
cheats_set_flag(cheats_t *cheats, uint8_t container, str_t category, fname_t name, int32_t value)
{
  uobject_t *manager = cheats->set_flag ? cheats_find_live(STR_LIT("HbkGameFlagManager")) : NULL;
  if (!manager) {
    return false;
  }

  cheats->set_flag(manager, container, unreal_fname_from_str(category, FNAME_FIND_OR_ADD), name, value, false);
  return true;
}

typedef struct cheats_products_s cheats_products_t;
struct cheats_products_s {
  str_t   prefix;
  fname_t names[512];
  int     count;
};

/* a product's tag is the category, the group and the product under Product.Gallery: the shorter ones are groups */
static bool
cheats_gather_product(fname_t name, fname_entry_t *entry, void *user)
{
  cheats_products_t *products = user;

  if (!unreal_fname_entry_match_text(entry, products->prefix, false, false)) {
    return true;
  }

  temp_t tmp = temp_begin();
  {
    str_t text  = unreal_fname_to_str(name, tmp.alloc);
    int   parts = 1;

    for (uint64_t i = 0; i < text.len; ++i) {
      parts += text.data[i] == '.';
    }

    if (parts == 5 && str_has_prefix(text, products->prefix, 0) && products->count < COUNTOF(products->names)) {
      products->names[products->count++] = name;
    }
  }
  temp_end(tmp);

  return true;
}

/* Songs in the jukebox and models in the model viewer are bought with gears: they are set as bought. The
 * names are gathered first, the setter may add names to the pool. */
static void
cheats_purchase_gallery(cheats_t *cheats, str_t prefix)
{
  static cheats_products_t products;
  products = (cheats_products_t){.prefix = prefix};

  if (!cheats->set_flag) {
    LOG_ERROR("cheats: the game flag setter was not found");
    return;
  }

  unreal_fname_pool_iterate(cheats_gather_product, &products);

  int bought = 0;
  for (int i = 0; i < products.count; ++i) {
    bought += cheats_set_flag(cheats, CHEATS_FLAGS_GAME, STR_LIT("Product"), products.names[i], CHEATS_PRODUCT_PURCHASED);
  }

  LOG_INFO("cheats: %d of %.*s bought", bought, STR_ARG(prefix));
}

/* A graffiti is found when its row's flag is in the stage progress' GraffitiCollectFound. The last one is
 * the one given at the end, when all the others are found. */
static void
cheats_find_graffiti(cheats_t *cheats, bool last)
{
  uobject_t              *settings = cheats_find_live(STR_LIT("HbkGraffitiCollectSettingsDataAsset"));
  udata_table_t         **table    = settings ? cheats_prop_ptr(settings, (ustruct_t *)settings->cls, STR_LIT("DataTable"), NULL) : NULL;
  tmap_fname_uint8ptr_t  *rows     = table && *table ? unreal_udata_table_get_row_map(*table) : NULL;
  fprop_t                *flag     = rows ? unreal_ustruct_find_prop((ustruct_t *)(*table)->row_struct, STR_LIT("FoundGameFlagItemName")) : NULL;

  if (!flag || !cheats->set_flag) {
    LOG_ERROR("cheats: the graffiti list or the game flag setter was not found");
    return;
  }

  int found = 0;
  TMAP_FOR_EACH_INDEX(rows, idx) {
    uint8_t *row = TMAP_VALUE_AT(rows, idx);
    if (!row) {
      continue;
    }

    fname_t name    = *(fname_t *)(row + flag->offset_internal);
    bool    is_last = unreal_fname_match_text(name, STR_LIT("Graffiti.LastGraffiti"), false, true);

    if (is_last != last || unreal_fname_match_text(name, STR_LIT("Default"), false, true)) {
      continue;
    }

    if (cheats_set_flag(cheats, CHEATS_FLAGS_PROGRESS, STR_LIT("GraffitiCollectFound"), name, 1)) {
      found += 1;
    }
  }

  if (last) {
    cheats_set_hideout_flag(cheats, STR_LIT("LastGraffiti"), 1);
  }

  LOG_INFO("cheats: %d graffiti found", found);
}

static void
cheats_unlock_costumes(void)
{
  cheats_call_t call;
  if (cheats_call_begin(&call, cheats_find_live(STR_LIT("HbkInventoryManager")), STR_LIT("OpenCostumeAll"))) {
    cheats_call(&call);
    LOG_INFO("cheats: every costume unlocked");
  }
}

/* got from the game studio, a stat of the save; the hideout flag puts it in the hideout */
static void
cheats_give_gift_basket(cheats_t *cheats)
{
  uobject_t    *player = cheats_player_character(cheats);
  uclass_t     *cls    = unreal_uclass_find(STR_LIT("HbkPlayerMetricsFunction"), false, true);
  cheats_call_t call;

  if (!player || !cls || !cls->cdo || !cheats_call_begin(&call, cls->cdo, STR_LIT("ModifyStat"))) {
    return;
  }

  uobject_t **context  = cheats_call_param(&call, STR_LIT("WorldContextObject"));
  fname_t    *name     = cheats_call_param(&call, STR_LIT("StatName"));
  int32_t    *value    = cheats_call_param(&call, STR_LIT("Value"));
  uint8_t    *modifier = cheats_call_param(&call, STR_LIT("Modifier"));

  if (!context || !name || !value || !modifier) {
    return;
  }

  *context  = player;
  *name     = unreal_fname_from_str(STR_LIT("GotGameStudioGiftBasket"), FNAME_FIND_OR_ADD);
  *value    = 1;
  *modifier = 3; // EHbkPlayerMetricsStatModifier::Max
  cheats_call(&call);
  cheats_set_hideout_flag(cheats, STR_LIT("Giftbox"), 1);

  LOG_INFO("cheats: gift basket got");
}

static void
cheats_unlock_arcade(cheats_t *cheats)
{
  cheats_set_hideout_flag(cheats, STR_LIT("OpenArcadeMode"), 1);
  cheats_set_hideout_flag(cheats, STR_LIT("OpenTowerTalk"), 1);
  cheats_complete_arcade_challenges();
  cheats_unlock_bpm_rush_ex();
}

static void
cheats_unlock_everything(cheats_t *cheats)
{
  cheats_unlock_all_skills();
  cheats_max_growth(cheats, true);
  cheats_max_growth(cheats, false);

  for (int i = 1; i < COUNTOF(g_ability_labels); ++i) {
    if (!cheats_has_ability(i)) {
      cheats_learn_ability(i);
    }
  }

  uint8_t *joined = cheats_state_prop(STR_LIT("JoinedPartnerFlags"));
  for (int i = 0; i < COUNTOF(g_partners) && joined; ++i) {
    if (!(*joined & g_partners[i].flag)) {
      cheats_join_partner(g_partners[i].flag);
    }
  }

  cheats_purchase_gallery(cheats, STR_LIT("Product.Gallery.SoundGallery."));
  cheats_purchase_gallery(cheats, STR_LIT("Product.Gallery.ModelViewer."));
  cheats_unlock_costumes();
  cheats_unlock_wall_of_fame();
  cheats_unlock_arcade(cheats);
  cheats_find_graffiti(cheats, false);
  cheats_find_graffiti(cheats, true);
  cheats_give_gift_basket(cheats);
}

static void
cheats_draw_misc(cheats_t *cheats, struct nk_context *ctx)
{
  if (!cheats_player_character(cheats)) {
    nk_layout_row_dynamic(ctx, 22.0f, 1);
    nk_label(ctx, "Load a save to unlock these", NK_TEXT_LEFT);
    return;
  }

  nk_layout_row_dynamic(ctx, 26.0f, 1);

  if (nk_widget_is_hovered(ctx)) {
    nk_tooltip(ctx, "Everything below, and every skill, ability, partner, the max health bar and reverb gauge from Progress");
  }

  if (nk_button_label(ctx, "Unlock everything")) {
    cheats_unlock_everything(cheats);
  }

  if (nk_button_label(ctx, "Unlock every song in jukebox")) {
    cheats_purchase_gallery(cheats, STR_LIT("Product.Gallery.SoundGallery."));
  }

  if (nk_button_label(ctx, "Unlock every model in model viewer")) {
    cheats_purchase_gallery(cheats, STR_LIT("Product.Gallery.ModelViewer."));
  }

  if (nk_button_label(ctx, "Unlock every costume")) {
    cheats_unlock_costumes();
  }

  if (nk_widget_is_hovered(ctx)) {
    nk_tooltip(ctx, "Unlocks every achievement in Wall of Fame");
  }

  if (nk_button_label(ctx, "Unlock everything in Wall of Fame")) {
    cheats_unlock_wall_of_fame();
  }

  if (nk_widget_is_hovered(ctx)) {
    nk_tooltip(ctx, "The arcade machine in the hideout, every challenge in it with its reward, and the EX difficulty of BPM RUSH");
  }

  if (nk_button_label(ctx, "Unlock everything in BPM RUSH and Power Up! Tower Up!")) {
    cheats_unlock_arcade(cheats);
  }

  if (nk_widget_is_hovered(ctx)) {
    nk_tooltip(ctx, "They do not show up right away: go through a checkpoint in a stage and come back to the hideout");
  }

  if (nk_button_label(ctx, "Unlock every graffiti")) {
    cheats_find_graffiti(cheats, false);
  }

  if (nk_widget_is_hovered(ctx)) {
    nk_tooltip(ctx, "The gift basket in the hideout. It does not show up right away: go to a stage and come back to the hideout");
  }

  if (nk_button_label(ctx, "Unlock Gift Basket")) {
    cheats_give_gift_basket(cheats);
  }

  if (nk_widget_is_hovered(ctx)) {
    nk_tooltip(ctx, "The Chai banana head graffiti in the hideout. It does not show up right away: go through a checkpoint in a stage and come back to the hideout");
  }

  if (nk_button_label(ctx, "Unlock the graffiti")) {
    cheats_find_graffiti(cheats, true);
  }
}

static void MOD_CALL
cheats_cmd_teleport(mod_handle_t h, str_t name, str_t args, void *user)
{
  (void)h;
  (void)name;
  (void)user;

  cheats_t *cheats = &g_cheats;
  cheats_load_checkpoints(cheats);

  str_t wanted = str_trim_space(args);

  for (int pass = 0; pass < 2 && !str_is_empty(wanted); ++pass) {
    for (int i = 0; i < cheats->checkpoint_count; ++i) {
      cheats_checkpoint_t *checkpoint = &cheats->checkpoints[i];
      bool                 found      = pass == 0 ? checkpoint->spawn.cmp_idx && unreal_fname_match_text(checkpoint->spawn, wanted, true, true)
                                                  : str_equal(str_from_cstr(checkpoint->label), wanted, STR_CMP_IGNORE_CASE);

      if (found) {
        cheats->teleport_request = i + 1;
        return;
      }
    }
  }

  LOG_ERROR("Usage: cheats.teleport <checkpoint, e.g. ST02_CP0010>");
}

static void MOD_CALL
cheats_cmd_unstuck(mod_handle_t h, str_t name, str_t args, void *user)
{
  (void)h;
  (void)name;
  (void)args;
  (void)user;

  cheats_return_control(&g_cheats);
}

static void MOD_CALL
cheats_cmd_wear(mod_handle_t h, str_t name, str_t args, void *user)
{
  (void)h;
  (void)name;
  (void)user;

  cheats_t *cheats = &g_cheats;
  int       index  = cheats_item_find_tag(cheats, str_trim_space(args));

  if (index < 0 || !g_item_categories[cheats->items[index].category].costume) {
    LOG_ERROR("cheats: no costume %.*s", STR_ARG(args));
    return;
  }

  cheats_wear_costume(cheats, &cheats->items[index]);
}

static void MOD_CALL
cheats_cmd_freecam(mod_handle_t h, str_t name, str_t args, void *user)
{
  (void)h;
  (void)name;
  (void)args;
  (void)user;

  cheats_toggle_free_camera(&g_cheats);
}

static void MOD_CALL
cheats_cmd_unlock(mod_handle_t h, str_t name, str_t args, void *user)
{
  (void)h;
  (void)name;
  (void)user;

  cheats_t *cheats = &g_cheats;
  str_t     what   = str_trim_space(args);

  if (!cheats_player_character(cheats)) {
    LOG_ERROR("cheats: load a save first");
  } else if (str_equal(what, STR_LIT("everything"), STR_CMP_IGNORE_CASE)) {
    cheats_unlock_everything(cheats);
  } else if (str_equal(what, STR_LIT("arcade"), STR_CMP_IGNORE_CASE)) {
    cheats_unlock_arcade(cheats);
  } else {
    LOG_ERROR("Usage: cheats.unlock <everything | arcade>");
  }
}

static void MOD_CALL
cheats_cmd_gears(mod_handle_t h, str_t name, str_t args, void *user)
{
  (void)h;
  (void)name;
  (void)user;

  cheats_t *cheats = &g_cheats;
  int       money  = cheats_get_money(cheats);

  if (money < 0) {
    LOG_ERROR("cheats: load a save first");
    return;
  }

  args = str_trim_space(args);

  if (str_is_empty(args)) {
    LOG_INFO("cheats: gears: %d", money);
    return;
  }

  int64_t value = 0;
  bool    add   = args.data[0] == '+';

  if (!str_parse_s64(add ? str_make(args.data + 1, args.len - 1) : args, &value)) {
    LOG_ERROR("Usage: cheats.gears [<amount> | +<amount>]");
    return;
  }

  cheats_set_money(cheats, add ? (int64_t)money + value : value);
}

static void MOD_CALL
cheats_cmd_give(mod_handle_t h, str_t name, str_t args, void *user)
{
  (void)h;
  (void)name;
  (void)user;

  cheats_t *cheats = &g_cheats;
  cheats_load_items(cheats);

  str_t    tag   = str_trim_space(args);
  int64_t  count = 1;
  uint64_t space = 0;

  if (str_find(tag, STR_LIT(" "), 0, &space)) {
    str_parse_s64(str_trim_space(str_make(tag.data + space, tag.len - space)), &count);
    tag = str_make(tag.data, space);
  }

  for (int i = 0; i < cheats->item_count; ++i) {
    if (str_equal(cheats->items[i].tag, tag, STR_CMP_IGNORE_CASE) ||
        str_equal(str_make(cheats->items[i].tag.data + 10, cheats->items[i].tag.len - 10), tag, STR_CMP_IGNORE_CASE)) {
      if (!cheats_give_item(cheats, &cheats->items[i], (int)CLAMP(count, 1, 99))) {
        LOG_ERROR("cheats: could not give %.*s (load a save first)", STR_ARG(tag));
      }

      return;
    }
  }

  LOG_ERROR("Usage: cheats.give <item tag, e.g. Variable.LifeTank> [count]");
}

static void MOD_CALL
cheats_draw_panel(mod_handle_t h, struct nk_context *ctx)
{
  (void)h;

  static enum nk_collapse_states general_open  = NK_MAXIMIZED;
  static enum nk_collapse_states items_open    = NK_MINIMIZED;
  static enum nk_collapse_states progress_open = NK_MINIMIZED;
  static enum nk_collapse_states teleport_open = NK_MINIMIZED;
  static enum nk_collapse_states misc_open     = NK_MINIMIZED;

  cheats_t *cheats = &g_cheats;
  if (!cheats->inited) {
    return;
  }

  if (nk_tree_state_push(ctx, NK_TREE_TAB, "General", &general_open)) {
    cheats_draw_general(cheats, ctx);
    nk_tree_pop(ctx);
  }

  if (nk_tree_state_push(ctx, NK_TREE_TAB, "Items", &items_open)) {
    cheats_draw_items(cheats, ctx);
    nk_tree_pop(ctx);
  }

  if (nk_tree_state_push(ctx, NK_TREE_TAB, "Progress", &progress_open)) {
    cheats_draw_progress(cheats, ctx);
    nk_tree_pop(ctx);
  }

  if (nk_tree_state_push(ctx, NK_TREE_TAB, "Teleport", &teleport_open)) {
    cheats_draw_teleport(cheats, ctx);
    nk_tree_pop(ctx);
  }

  if (nk_tree_state_push(ctx, NK_TREE_TAB, "Misc", &misc_open)) {
    cheats_draw_misc(cheats, ctx);
    nk_tree_pop(ctx);
  }
}

#define CHEATS_CHIP_STORE_TUTORIAL       0x3F8
#define CHEATS_CHIP_STORE_WAITS_PURCHASE 0x53B
#define CHEATS_CHIP_STORE_PURCHASED_FN   162
#define CHEATS_CHIP_STORE_WAIT_US        (5000000ull)

static void
cheats_pass_chip_store_purchase(cheats_t *cheats)
{
  if (cheats->chip_store_talk_end_us == 0) {
    return;
  }

  if (time_now_us() - cheats->chip_store_talk_end_us > CHEATS_CHIP_STORE_WAIT_US) {
    cheats->chip_store_talk_end_us = 0;
    return;
  }

  uint8_t *store = (uint8_t *)unreal_fweak_object_resolve(cheats->chip_store_weak);
  if (!store || !store[CHEATS_CHIP_STORE_TUTORIAL] || !store[CHEATS_CHIP_STORE_WAITS_PURCHASE]) {
    return;
  }

  cheats->chip_store_talk_end_us = 0;

  int chip = cheats_item_find_tag(cheats, STR_LIT("Inventory.Chip.CoolTimeP"));
  if (chip < 0) {
    return;
  }

  if (!cheats_scan_inventory(cheats) || cheats->owned[chip] <= 0) {
    return;
  }

  void (**vtable)(void *) = *(void (***)(void *))store;
  vtable[CHEATS_CHIP_STORE_PURCHASED_FN](store);
  LOG_DEBUG("cheats: chip store tutorial passed, the chip is already owned");
}

static void
cheats_tick(mod_handle_t h, float delta)
{
  (void)h;
  (void)delta;

  cheats_t *cheats = &g_cheats;
  if (!cheats->inited) {
    return;
  }

  if (cheats->tutorial_close_ticks > 0 && --cheats->tutorial_close_ticks == 0 && should_disable_tutorials(cheats)) {
    cheats_close_shown_tutorials();
  }

  cheats_pass_chip_store_purchase(cheats);
  cheats_tick_free_camera(cheats);

  if (should_restore_jbox_music(cheats)) {
    if (cheats->jbox.controller && unreal_uobject_is_valid((uobject_t *)cheats->jbox.controller)) {
      if (cheats->jbox.should_restore_state) {
        cheats->jbox.should_restore_state = false;
        if (cheats->jbox.saved_state.playback_state == JBOX_PLAYBACK_PLAYING) {
          bool ok                           = jbox_play_music(cheats->jbox.controller, cheats->jbox.saved_state);
          cheats->jbox.should_restore_state = !ok;
        }
      }

      jbox_state_t state = {
        .product_id      = cheats->jbox.controller->playing_music_data.product_id.tag_name,
        .repeat_mode     = cheats->jbox.controller->repeat_mode,
        .shuffle_enabled = cheats->jbox.controller->shuffle_enabled,
        .playback_state  = cheats->jbox.controller->playback_state,
      };

      /* save valid state changes made outside arcade mode */
      if (memcmp(&cheats->jbox.saved_state, &state, sizeof(state)) != 0 && state.product_id.cmp_idx != 0 && !cheats->jbox.in_arcade_mode) {
#if 0
        temp_t tmp = temp_begin();
        {
          LOG_DEBUG("%llu: %s: jukebox state changed: repeat mode: %d -> %d, shuffle: %d -> %d, playback state: %d (%s) -> %d (%s), product id: %.*s -> %.*s",
                    globals.frame_counter,
                    MOD_ID,
                    cheats->jbox.saved_state.repeat_mode,
                    state.repeat_mode,
                    cheats->jbox.saved_state.shuffle_enabled,
                    state.shuffle_enabled,
                    cheats->jbox.saved_state.playback_state,
                    jbox_playback_state_to_str(cheats->jbox.saved_state.playback_state),
                    state.playback_state,
                    jbox_playback_state_to_str(state.playback_state),
                    STR_ARG(unreal_fname_to_str(cheats->jbox.saved_state.product_id, tmp.alloc)),
                    STR_ARG(unreal_fname_to_str(state.product_id, tmp.alloc)));
        }
        temp_end(tmp);
#endif

        cheats->jbox.saved_state = state;
        cheats_save_jbox_state(&cheats->jbox.saved_state, cheats->jbox.state_path);
      }
    }
  }

  if (keybind_is_pressed(mod_manager_cfg_get_keybind(&globals.mod_manager, cheats->cfg.free_camera_keybind_h))) {
    cheats_toggle_free_camera(cheats);
  }

  if (mod_manager_cfg_get_bool(&globals.mod_manager, cheats->cfg.infinite_dash_h)) {
    cheats_infinite_dash(cheats);
  }

  bool god_mode = mod_manager_cfg_get_bool(&globals.mod_manager, cheats->cfg.god_mode_h);
  if (god_mode || cheats->god_mode_on) {
    cheats_god_mode(cheats, god_mode);
  }

  bool infinite_health = mod_manager_cfg_get_bool(&globals.mod_manager, cheats->cfg.infinite_health_h);
  if (infinite_health || cheats->infinite_health_on) {
    cheats_infinite_health(cheats, infinite_health);
  }

  if (mod_manager_cfg_get_bool(&globals.mod_manager, cheats->cfg.infinite_reverb_h)) {
    cheats_infinite_reverb(cheats);
  }

  uobject_t *player_health = cheats_player_damage(cheats);
  if (player_health && player_health != cheats->undead_checked) {
    cheats->undead_checked = player_health;
    cheats_update_undead(cheats);
  }

  cheats_battle_tick(cheats);

  if (cheats->teleport_request > 0) {
    int checkpoint           = cheats->teleport_request - 1;
    cheats->teleport_request = 0;

    if (checkpoint < cheats->checkpoint_count) {
      cheats_teleport(cheats, &cheats->checkpoints[checkpoint]);
    }
  }

  if (cheats->teleport_saving) {
    cheats_teleport_load(cheats);
  }
}

/* the mod used to be called Tweaks: its settings move with it */
static void
cheats_move_old_settings(mod_manager_t *manager)
{
  temp_t tmp = temp_begin();
  {
    str_t root = mod_cfg_string_as_str(&manager->cfg.root_mod_dir);
    if (!path_is_abs(root)) {
      root = path_join(tmp.alloc, manager->game_dir, root);
    }

    str_t old_dir = path_join(tmp.alloc, root, STR_LIT("builtin.tweaks"));
    str_t new_dir = path_join(tmp.alloc, root, STR_LIT("builtin.cheats"));

    if (dir_exists(old_dir) && !dir_exists(new_dir)) {
      if (MoveFileW(str16_from_str(tmp.alloc, old_dir).data, str16_from_str(tmp.alloc, new_dir).data)) {
        LOG_INFO("cheats: settings moved from builtin.tweaks");
      } else {
        LOG_WARN("cheats: could not move builtin.tweaks to builtin.cheats (%lu)", GetLastError());
      }
    }
  }
  temp_end(tmp);
}

void
register_builtin_cheats(mod_manager_t *manager)
{
  mod_option_info_t options[] = {
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_DISABLE_TUTORIALS),
      .label       = STR_CLIT("Disable tutorial pop-ups"),
      .description = STR_CLIT("Prevents tutorial pop-ups from appearing"),
      .val = {
        .boolean = {
          .default_val = true,
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_RESTORE_JUKEBOX),
      .label       = STR_CLIT("Remember jukebox playback"),
      .description = STR_CLIT("Restores the jukebox track, playback state, repeat mode, and shuffle setting after stage transitions and game restarts"),
      .val = {
        .boolean = {
          .default_val = true,
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_SKIP_TUTORIALS),
      .label       = STR_CLIT("Skip tutorial sections"),
      .description = STR_CLIT("Skips the tutorial sections the game itself offers to skip once it is beaten"),
      .val = {
        .boolean = {
          .default_val = false,
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_DISABLE_AUTOSAVES),
      .label       = STR_CLIT("Disable autosaves"),
      .description = STR_CLIT("The game no longer saves at checkpoints, on death or in the hideout; moving to another stage still saves"),
      .val = {
        .boolean = {
          .default_val = false,
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_HIDEOUT_PHOTO_MODE),
      .label       = STR_CLIT("Photo mode in the hideout"),
      .description = STR_CLIT("Shows Photo Mode in the pause menu in the hideout too"),
      .val = {
        .boolean = {
          .default_val = true,
        },
      },
    },
    {
      .type        = MOD_OPTION_KEYBIND,
      .id          = STR_CLIT(CFG_FREE_CAMERA_KEYBIND),
      .label       = STR_CLIT("Free camera"),
      .description = STR_CLIT("Turns the free camera on and off"),
      .val = {
        .keybind = {
          .default_val = keybind_parse(STR_LIT("F6 | Select+RS"), KEYBIND_NULL),
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_ENABLE_INFINITE_JUMPS),
      .label       = STR_CLIT("Enable infinite jumps"),
      .description = STR_CLIT("Jump as high as you can, lol"),
      .val = {
        .boolean = {
          .default_val = false,
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_INFINITE_DASH),
      .label       = STR_CLIT("Infinite dash"),
      .description = STR_CLIT("Dash as often as you like, on the ground and in the air"),
      .val = {
        .boolean = {
          .default_val = false,
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_GOD_MODE),
      .label       = STR_CLIT("God mode"),
      .description = STR_CLIT("Hits do no damage and the player can not die; hits still land, so parries work"),
      .val = {
        .boolean = {
          .default_val = false,
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_INFINITE_HEALTH),
      .label       = STR_CLIT("Infinite health"),
      .description = STR_CLIT("Hits hurt as usual, but the health is filled up again at once and the player can not die"),
      .val = {
        .boolean = {
          .default_val = false,
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_INFINITE_REVERB),
      .label       = STR_CLIT("Infinite reverb gauge"),
      .description = STR_CLIT("The reverb gauge is always full"),
      .val = {
        .boolean = {
          .default_val = false,
        },
      },
    },
    {
      .type        = MOD_OPTION_FLOAT,
      .id          = STR_CLIT(CFG_FREE_CAMERA_SPEED),
      .label       = STR_CLIT("Free camera speed"),
      .description = STR_CLIT("How fast the free camera moves, in units a second"),
      .val = {
        .floating = {
          .default_val = 1200.0f,
          .min_val     = 50.0f,
          .max_val     = 20000.0f,
          .step        = 50.0f,
        },
      },
    },
    {
      .type        = MOD_OPTION_FLOAT,
      .id          = STR_CLIT(CFG_FREE_CAMERA_FOV),
      .label       = STR_CLIT("Free camera FOV"),
      .description = STR_CLIT("The free camera's field of view in degrees; 0 keeps the game's"),
      .val = {
        .floating = {
          .default_val = 0.0f,
          .min_val     = 0.0f,
          .max_val     = 170.0f,
          .step        = 1.0f,
        },
      },
    },
    {
      .type        = MOD_OPTION_FLOAT,
      .id          = STR_CLIT(CFG_SCORE_MULTIPLIER),
      .label       = STR_CLIT("Battle score multiplier"),
      .description = STR_CLIT("Multiplies every point a battle gives, in the story and in every challenge mode"),
      .val = {
        .floating = {
          .default_val = 1.0f,
          .min_val     = 0.0f,
          .max_val     = 100000.0f,
          .step        = 0.1f,
        },
      },
    },
    {
      .type        = MOD_OPTION_FLOAT,
      .id          = STR_CLIT(CFG_PLAYER_DAMAGE),
      .label       = STR_CLIT("Player damage multiplier"),
      .description = STR_CLIT("Multiplies the damage the player and the partners deal"),
      .val = {
        .floating = {
          .default_val = 1.0f,
          .min_val     = 0.0f,
          .max_val     = 100000.0f,
          .step        = 0.1f,
        },
      },
    },
    {
      .type        = MOD_OPTION_FLOAT,
      .id          = STR_CLIT(CFG_ENEMY_DAMAGE),
      .label       = STR_CLIT("Enemy damage multiplier"),
      .description = STR_CLIT("Multiplies the damage the player takes"),
      .val = {
        .floating = {
          .default_val = 1.0f,
          .min_val     = 0.0f,
          .max_val     = 100000.0f,
          .step        = 0.1f,
        },
      },
    },
    {
      .type        = MOD_OPTION_FLOAT,
      .id          = STR_CLIT(CFG_ENEMY_HEALTH),
      .label       = STR_CLIT("Enemy health multiplier"),
      .description = STR_CLIT("Multiplies the health of the enemies"),
      .val = {
        .floating = {
          .default_val = 1.0f,
          .min_val     = 0.1f,
          .max_val     = 100000.0f,
          .step        = 0.1f,
        },
      },
    },
    {
      .type        = MOD_OPTION_FLOAT,
      .id          = STR_CLIT(CFG_RHYTHM_RANK),
      .label       = STR_CLIT("Rhythm rank multiplier"),
      .description = STR_CLIT("Multiplies how fast the rhythm rank (D, C, B, A, S) goes up"),
      .val = {
        .floating = {
          .default_val = 1.0f,
          .min_val     = 0.0f,
          .max_val     = 100000.0f,
          .step        = 0.1f,
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_LOCK_BATTLE_TIMER),
      .label       = STR_CLIT("Lock the battle timer"),
      .description = STR_CLIT("Battles take no time: the battle time stays at 0, and the BPM Rush, Rhythm Tower, Spectra Room and Power Up! Tower Up! timers stop"),
      .val = {
        .boolean = {
          .default_val = false,
        },
      },
    },
    {
      .type        = MOD_OPTION_BOOL,
      .id          = STR_CLIT(CFG_PERFECT_ACCURACY),
      .label       = STR_CLIT("100% accuracy"),
      .description = STR_CLIT("Every action counts as on the beat, so the just timing is always 100%"),
      .val = {
        .boolean = {
          .default_val = false,
        },
      },
    },
  };

  mod_manifest_t manifest = {
    .info = {
      .id          = STR_CLIT(MOD_ID),
      .name        = STR_CLIT("Cheats"),
      .author      = STR_CLIT("akmubi"),
      .description = STR_CLIT("Cheats and quality-of-life changes"),
      .kind        = MOD_KIND_MOD,
      .version     = MAKE_MOD_VERSION(0, 1, 0),
    },
    .options      = options,
    .option_count = COUNTOF(options),
  };

  mod_dll_runtime_funcs_t funcs = {
    .init             = cheats_init,
    .deinit           = cheats_deinit,
    .tick             = cheats_tick,
    .pe_pre           = cheats_process_event_pre,
    .pe_post          = cheats_process_event_post,
    .func_invoke_pre  = cheats_ufunction_invoke_pre,
    .func_invoke_post = cheats_ufunction_invoke_post,
    .input            = cheats_input,
    .draw_panel       = cheats_draw_panel,
  };

  cheats_move_old_settings(manager);

  mod_handle_t h = mod_register_builtin(manager, &manifest, funcs);
  if (h == MOD_HANDLE_INVALID) {
    CONSOLE_ERROR("Failed to register the built-in Cheats mod");
  }
}
