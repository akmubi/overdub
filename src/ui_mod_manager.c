#include "ui_mod_manager.h"

#include "overdub/arena.h"
#include "overdub/str.h"
#include "overdub/types.h"

#include "config.h"
#include "globals.h"
#include "lua_mod_runtime.h"
#include "mod_manager.h"
#include "ui_keybind_capture.h"
#include "ui_nuklear.h"
#include "vendor_stb.h"

#include <math.h>

typedef enum {
  UI_ITEM_NONE = 0,
  UI_ITEM_ACTIVE,
  UI_ITEM_ERROR,
  UI_ITEM_ISSUES,
} ui_item_state_t;

static inline ui_item_state_t
ui_mod_state(mod_manager_t *manager, mod_handle_t h, mod_t *m)
{
  if (mod_has_any_errors(m)) {
    return UI_ITEM_ERROR;
  }

  if (m->enabled && mod_has_keybind_issues(manager, &globals.actions, h)) {
    return UI_ITEM_ISSUES;
  }

  if (mod_is_active(m)) {
    return UI_ITEM_ACTIVE;
  }

  return UI_ITEM_NONE;
}

static void
key_value_begin(struct nk_context *ctx, struct nk_grid *grid, struct nk_grid_state *state, str_t key,
                str_t key_desc, struct nk_color key_color, float gap_x)
{
  static const struct nk_grid_column columns[] = {
    {.sizing = NK_GRID_COLUMN_CONTENT},
    {.sizing = NK_GRID_COLUMN_FLEX, .width = 1.0f},
  };

  struct nk_grid_options grid_options = {
    .row_height = 20.0f,
    .column_gap = gap_x,
  };

  struct nk_text_options key_options = {
    .alignment = NK_TEXT_LEFT,
    .flags     = NK_TEXT_OPTION_SELECTABLE,
    .color     = key_color,
  };

  nk_grid_begin(ctx, grid, state, columns, 2, &grid_options);
  if (nk_grid_row_begin(grid)) {
    struct nk_rect key_bounds = nk_grid_cell_bounds(grid, 0, nk_vec2(0.0f, 0.0f));
    if (!str_is_empty(key_desc) && ui_nk_current_panel_accepts_input(ctx) && nk_input_is_mouse_hovering_rect(&ctx->input, key_bounds)) {
      nk_tooltip_text(ctx, (const char *)key_desc.data, (int)key_desc.len);
    }
  }
  ui_grid_str(grid, 0, key, &key_options);
  nk_grid_push(grid, 1, nk_vec2(0.0f, 0.0f));
}

static void
key_value_end(struct nk_grid *grid)
{
  nk_grid_row_end(grid);
  nk_grid_end(grid);
}

static void
draw_key_value(struct nk_context *ctx, struct nk_grid_state *state, str_t key, str_t value,
               struct nk_color value_color, bool show_tooltip)
{
  struct nk_grid         grid;
  struct nk_text_options value_options = {
    .alignment = NK_TEXT_LEFT,
    .flags     = NK_TEXT_OPTION_SELECTABLE,
    .color     = value_color,
  };

  key_value_begin(ctx, &grid, state, key, STR_NULL, ctx->style.text.color, ctx->style.window.spacing.x);
  if (show_tooltip && nk_widget_is_hovered(ctx)) {
    nk_tooltip_text(ctx, (const char *)value.data, (int)value.len);
  }

  ui_str_ex(ctx, value, &value_options);
  key_value_end(&grid);
}

static void
draw_error(struct nk_context *ctx, str_t message)
{
  if (str_is_empty(message)) {
    return;
  }

  struct nk_text_options options = {
    .alignment = NK_TEXT_LEFT,
    .flags     = NK_TEXT_OPTION_WRAP | NK_TEXT_OPTION_SELECTABLE | NK_TEXT_OPTION_AUTO_HEIGHT,
    .color     = UI_C_RED,
  };

  ui_str_ex(ctx, message, &options);
}

static void
form_key_value_begin(struct nk_context *ctx, struct nk_grid *grid, struct nk_grid_state *state,
                     str_t key, str_t key_desc, struct nk_color key_color)
{
  float gap_x = ctx->style.window.spacing.x;
  key_value_begin(ctx, grid, state, key, key_desc, key_color, gap_x * 2.0f);
}

static void
form_key_value_end(struct nk_grid *grid)
{
  key_value_end(grid);
}

static bool
form_bool(struct nk_context *ctx, struct nk_grid_state *state, str_t label, str_t desc, bool *old, bool *v)
{
  struct nk_grid grid;
  ASSERT(ctx != NULL);
  ASSERT(v != NULL);

  bool before = *v;
  bool dirty  = (old) ? (*old != *v) : false;

  form_key_value_begin(ctx, &grid, state, label, desc, (dirty) ? UI_C_GOLD : UI_C_TEXT);
  {
    int tmp = *v ? 1 : 0;
    if (nk_checkbox_label(ctx, "", &tmp)) {
      *v = (tmp != 0);
    }
  }
  form_key_value_end(&grid);

  return (*v != before);
}

static bool
form_int(struct nk_context *ctx, struct nk_grid_state *state, str_t label, str_t desc,
         int *old, int *v, int min_v, int max_v, int step)
{
  struct nk_grid grid;
  ASSERT(ctx != NULL);
  ASSERT(v != NULL);

  int  before = *v;
  bool dirty  = (old) ? (*old != *v) : false;

  form_key_value_begin(ctx, &grid, state, label, desc, (dirty) ? UI_C_GOLD : UI_C_TEXT);
  {
    nk_property_int(ctx, "#", min_v, v, max_v, step, 1);
  }
  form_key_value_end(&grid);

  return (*v != before);
}

static bool
form_float(struct nk_context *ctx, struct nk_grid_state *state, str_t label, str_t desc,
           float *old, float *v, float min_v, float max_v, float step)
{
  struct nk_grid grid;
  ASSERT(ctx != NULL);
  ASSERT(v != NULL);

  float before = *v;
  bool  dirty  = (old) ? !float_equal(*old, *v, min_v, step) : false;

  form_key_value_begin(ctx, &grid, state, label, desc, (dirty) ? UI_C_GOLD : UI_C_TEXT);
  {
    *v = nk_propertyf(ctx, "#", min_v, *v, max_v, step, step);

    if (step > 0.0f) {
      float q = floorf(((*v - min_v) / step) + 0.5f);
      *v      = min_v + q * step;
      *v      = NK_CLAMP(*v, min_v, max_v);
    }
  }
  form_key_value_end(&grid);

  return !float_equal(before, *v, min_v, step);
}

static bool
form_enum(struct nk_context *ctx, struct nk_grid_state *state, str_t label, str_t desc,
          int *old_idx, int *idx, str_array_t enum_vals)
{
  struct nk_grid grid;
  ASSERT(ctx != NULL);
  ASSERT(idx != NULL);

  int  before = *idx;
  bool dirty  = (old_idx) ? (*old_idx != *idx) : false;

  form_key_value_begin(ctx, &grid, state, label, desc, (dirty) ? UI_C_GOLD : UI_C_TEXT);
  {
    temp_t tmp = temp_begin();
    {
      int          count  = (int)enum_vals.count;
      const char **values = ALLOCATOR_ALLOC_ARRAY_ZERO(tmp.alloc, const char *, count);
      ASSERT(values);
      for (int i = 0; i < count; ++i) {
        values[i] = str_to_cstr(tmp.alloc, enum_vals.items[i]);
        ASSERT(values[i]);
      }

      *idx = nk_combo(ctx, values, count, *idx, 18, nk_vec2(nk_widget_width(ctx), 160.0f));
    }
    temp_end(tmp);
  }
  form_key_value_end(&grid);

  return (*idx != before);
}

static bool
form_string(struct nk_context *ctx, struct nk_grid_state *state, str_t label, str_t desc, mod_cfg_string_t *old, mod_cfg_string_t *v)
{
  struct nk_grid grid;
  ASSERT(ctx != NULL);
  ASSERT(v != NULL);

  mod_cfg_string_t before = *v;
  bool             dirty  = (old) ? (!str_equal(mod_cfg_string_as_str(old), mod_cfg_string_as_str(v), 0)) : false;

  form_key_value_begin(ctx, &grid, state, label, desc, (dirty) ? UI_C_GOLD : UI_C_TEXT);
  {
    int len = (int)v->len;
    nk_edit_string(ctx, NK_EDIT_FIELD, v->data, &len, sizeof(v->data), nk_filter_default);
    v->len = len;
  }
  form_key_value_end(&grid);

  bool changed = !str_equal(mod_cfg_string_as_str(&before), mod_cfg_string_as_str(v), 0);
  return changed;
}

static float
u8_to_f32(uint8_t v)
{
  return (float)v / 255.0f;
}

static uint8_t
f32_to_u8(float v)
{
  v = NK_CLAMP(v, 0.0f, 1.0f);
  return (uint8_t)(v * 255.0f + 0.5f);
}

static struct nk_colorf
mod_color_to_nk_colorf(mod_color_t c)
{
  return (struct nk_colorf){
    .r = u8_to_f32(c.r),
    .g = u8_to_f32(c.g),
    .b = u8_to_f32(c.b),
    .a = u8_to_f32(c.a),
  };
}

static struct nk_color
mod_color_to_nk_color(mod_color_t c)
{
  return (struct nk_color){
    .r = (nk_byte)(c.r),
    .g = (nk_byte)(c.g),
    .b = (nk_byte)(c.b),
    .a = (nk_byte)(c.a),
  };
}

static mod_color_t
nk_colorf_to_mod_color(struct nk_colorf c)
{
  return (mod_color_t){
    .r = f32_to_u8(c.r),
    .g = f32_to_u8(c.g),
    .b = f32_to_u8(c.b),
    .a = f32_to_u8(c.a),
  };
}

static bool
mod_color_equal(mod_color_t a, mod_color_t b)
{
  return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

static bool
form_color(struct nk_context *ctx, struct nk_grid_state *state, str_t label, str_t desc, mod_color_t *old, mod_color_t *v)
{
  struct nk_grid grid;
  ASSERT(ctx != NULL);
  ASSERT(v != NULL);

  mod_color_t before = *v;
  bool        dirty  = (old) ? (!mod_color_equal(*old, *v)) : false;

  form_key_value_begin(ctx, &grid, state, label, desc, (dirty) ? UI_C_GOLD : UI_C_TEXT);
  {
    if (nk_combo_begin_color(ctx, mod_color_to_nk_color(*v), nk_vec2(nk_widget_width(ctx), 320.0f))) {
      mod_color_t color = *v;

      nk_layout_row_dynamic(ctx, 120.0f, 1);
      {
        struct nk_colorf picked = mod_color_to_nk_colorf(color);
        picked                  = nk_color_picker(ctx, picked, NK_RGBA);
        color                   = nk_colorf_to_mod_color(picked);
      }

      nk_layout_row_dynamic(ctx, 24.0f, 1);
      {
        int r = color.r;
        int g = color.g;
        int b = color.b;
        int a = color.a;

        nk_property_int(ctx, "#R", 0, &r, 255, 1, 1);
        nk_property_int(ctx, "#G", 0, &g, 255, 1, 1);
        nk_property_int(ctx, "#B", 0, &b, 255, 1, 1);
        nk_property_int(ctx, "#A", 0, &a, 255, 1, 1);

        color.r = (uint8_t)r;
        color.g = (uint8_t)g;
        color.b = (uint8_t)b;
        color.a = (uint8_t)a;
      }

      *v = color;
      nk_combo_end(ctx);
    }
  }
  form_key_value_end(&grid);

  return !mod_color_equal(before, *v);
}

static bool
form_keybind(struct nk_context *ctx, struct nk_grid_state *state, ui_keybind_capture_t *capture, str_t label, str_t desc, str_t name, keybind_t *old, keybind_t *v)
{
  struct nk_grid grid;
  ASSERT(ctx != NULL);
  ASSERT(v != NULL);

  keybind_t before = *v;
  keybind_t after  = before;
  bool      dirty  = (old) ? (!keybind_equal(*old, *v)) : false;

  form_key_value_begin(ctx, &grid, state, label, desc, (dirty) ? UI_C_GOLD : UI_C_TEXT);
  {
    if (ui_keybind_capture(capture, ctx, name, v)) {
      after = *v;
    }
  }
  form_key_value_end(&grid);

  return !keybind_equal(before, after);
}

static bool
form_blueprint_cfg(struct nk_context *ctx, ui_keybind_capture_t *capture, str_t name, mod_blueprint_cfg_t *cfg, mod_blueprint_cfg_t *saved_cfg)
{
  static struct nk_grid_state grid_state = {0};

  form_bool   (ctx, &grid_state,          STR_LIT("Auto spawn:"),    STR_LIT("Automatically spawn this blueprint actor"),       &saved_cfg->auto_spawn,    &cfg->auto_spawn);
  form_keybind(ctx, &grid_state, capture, STR_LIT("Spawn keybind:"), STR_LIT("Keybind used for manual spawn"),            name, &saved_cfg->spawn_keybind, &cfg->spawn_keybind);

  return mod_blueprint_cfg_is_dirty(cfg, saved_cfg);
}

static bool
form_option_cfg(struct nk_context *ctx, struct nk_grid_state *state, ui_keybind_capture_t *capture,
                str_t label, mod_option_info_t *info, mod_option_cfg_t *cfg, mod_option_cfg_t *saved_cfg)
{
  switch (info->type) {
  case MOD_OPTION_BOOL: {
    form_bool(ctx, state, label, info->description, &saved_cfg->boolean, &cfg->boolean);
    break;
  }

  case MOD_OPTION_INT: {
    form_int(ctx, state, label, info->description, &saved_cfg->integer, &cfg->integer,
             info->val.integer.min_val, info->val.integer.max_val, info->val.integer.step);
    break;
  }

  case MOD_OPTION_FLOAT: {
    form_float(ctx, state, label, info->description, &saved_cfg->floating, &cfg->floating,
               info->val.floating.min_val, info->val.floating.max_val, info->val.floating.step);
    break;
  }

  case MOD_OPTION_ENUM: {
    form_enum(ctx, state, label, info->description, &saved_cfg->enum_item_id, &cfg->enum_item_id,
              info->val.enumeration.values);
    break;
  }

  case MOD_OPTION_STRING: {
    form_string(ctx, state, label, info->description, &saved_cfg->string, &cfg->string);
    break;
  }

  case MOD_OPTION_COLOR: {
    form_color(ctx, state, label, info->description, &saved_cfg->color, &cfg->color);
    break;
  }

  case MOD_OPTION_KEYBIND: {
    form_keybind(ctx, state, capture, label, info->description, info->id, &saved_cfg->keybind, &cfg->keybind);
    break;
  }
  }
  return mod_option_cfg_is_dirty(info, cfg, saved_cfg);
}

static bool
form_manager_cfg(struct nk_context *ctx, ui_keybind_capture_t *capture, mod_manager_t *manager)
{
  static struct nk_grid_state grid_state = {0};

  mod_manager_cfg_t *cfg       = &manager->cfg;
  mod_manager_cfg_t *saved_cfg = &manager->saved_cfg;

  form_string (ctx, &grid_state,          STR_LIT("Mod directory: "),        STR_LIT("Directory containing installed mods"),                                                  &saved_cfg->root_mod_dir,   &cfg->root_mod_dir);
  form_keybind(ctx, &grid_state, capture, STR_LIT("Mod manager shortcut: "), STR_LIT("Shortcut that opens or closes the mod manager"), STR_LIT("mod_manager.toggle_keybind"), &saved_cfg->overlay_toggle, &cfg->overlay_toggle);
  form_int    (ctx, &grid_state,          STR_LIT("Gamepad hold time (ms): "), STR_LIT("Single-button gamepad shortcuts work when held this long; a shorter press goes to the game"),
               &saved_cfg->gamepad_hold_ms, &cfg->gamepad_hold_ms, CONFIG_ACTIONS_MIN_HOLD_MS, CONFIG_ACTIONS_MAX_HOLD_MS, 50);
  form_int    (ctx, &grid_state,          STR_LIT("Gamepad cancel time (ms): "), STR_LIT("Holding B this long cancels the shortcut dialog"),
               &saved_cfg->gamepad_cancel_ms, &cfg->gamepad_cancel_ms, CONFIG_ACTIONS_MIN_CANCEL_MS, CONFIG_ACTIONS_MAX_CANCEL_MS, 100);

  return mod_manager_cfg_is_dirty(cfg, saved_cfg);
}

static bool
form_console_cfg(struct nk_context *ctx, ui_keybind_capture_t *capture, ui_console_t *console)
{
  static struct nk_grid_state grid_state = {0};

  ui_console_cfg_t *cfg       = &console->cfg;
  ui_console_cfg_t *saved_cfg = &console->saved_cfg;

  form_keybind(ctx, &grid_state, capture, STR_LIT("Console shortcut: "),  STR_LIT("Shortcut that opens or closes the console"), STR_LIT("console.toggle_keybind"),   &saved_cfg->toggle_bind,    &cfg->toggle_bind);
  form_bool   (ctx, &grid_state,          STR_LIT("Auto-scroll: "),       STR_LIT("Scroll to the newest message when console output changes"),                       &saved_cfg->auto_scroll,    &cfg->auto_scroll);
  form_bool   (ctx, &grid_state,          STR_LIT("Wrap lines: "),        STR_LIT("Wrap long console output to the visible width"),                                  &saved_cfg->wrap_lines,     &cfg->wrap_lines);
  form_bool   (ctx, &grid_state,          STR_LIT("Show timestamp: "),    STR_LIT("Show local date/time and the frame within the second (#000 is the first frame)"), &saved_cfg->show_timestamp, &cfg->show_timestamp);
  form_bool   (ctx, &grid_state,          STR_LIT("Show log level: "),    STR_LIT("Prefix messages with [DBG], [INF], [WRN], or [ERR]"),                             &saved_cfg->show_log_level, &cfg->show_log_level);
  form_enum   (ctx, &grid_state,          STR_LIT("Position: "),          STR_LIT("Place the console at the top or bottom of the screen"),                           &saved_cfg->position,       &cfg->position,  ui_console_position_str_array());
  form_enum   (ctx, &grid_state,          STR_LIT("Minimum log level: "), STR_LIT("Hide messages below the selected severity"),                                      &saved_cfg->min_level,      &cfg->min_level, ui_console_log_level_str_array());

  return ui_console_cfg_is_dirty(console);
}

static void
draw_section_title(struct nk_context *ctx, const char *fmt, ...)
{
  nk_layout_row_dynamic(ctx, 28.0f, 1);
  va_list va;
  va_start(va, fmt);
  nk_labelfv(ctx, NK_TEXT_LEFT, fmt, va);
  va_end(va);
}

static void
draw_spacer(struct nk_context *ctx, float h)
{
  nk_layout_row_dynamic(ctx, h, 1);
  nk_spacing(ctx, 1);
}

static str_t
err_msg_as_str(err_msg_t err)
{
  if (err.len <= 0 || err.msg[0] == '\0') {
    return STR_NULL;
  }

  return str_from_cstr_with_cap(err.msg, (uint64_t)err.len);
}

static str_t
spawn_context_to_str(mod_spawn_context_kind_t kind)
{
  switch (kind) {
  case MOD_SPAWN_CONTEXT_NONE:
    return STR_LIT("None");
  case MOD_SPAWN_CONTEXT_PLAYER_CONTROLLER:
    return STR_LIT("Engine.PlayerController");
  case MOD_SPAWN_CONTEXT_LOCAL_PLAYER:
    return STR_LIT("Engine.LocalPlayer");
  case MOD_SPAWN_CONTEXT_PAWN:
    return STR_LIT("Engine.Pawn");
  case MOD_SPAWN_CONTEXT_HUD:
    return STR_LIT("Engine.HUD");
  case MOD_SPAWN_CONTEXT_WORLD:
    return STR_LIT("Engine.World");
  case MOD_SPAWN_CONTEXT_GAME_INSTANCE:
    return STR_LIT("Engine.GameInstance");
  case MOD_SPAWN_CONTEXT_CUSTOM:
    return STR_LIT("Custom");
  }
  return STR_LIT("Unknown");
}

static str_t
mod_status_text(mod_t *m, allocator_t alloc)
{
  if (!m) {
    return STR_LIT("Unknown");
  }

  if (!mod_has_any_errors(m)) {
    return mod_is_active(m) ? STR_LIT("Active") : STR_LIT("Inactive");
  }

  temp_t tmp = temp_begin_conflict(alloc);
  str_t  out = STR_NULL;
  {
    str_list_t parts = {0};

    if (m->has_code && m->dll.err_stage != MOD_DLL_ERROR_NONE) {
      str_list_push_str(tmp.alloc, &parts, STR_LIT("Code"));
    }

    if (m->has_lua && m->lua.err_msg.len > 0) {
      str_list_push_str(tmp.alloc, &parts, STR_LIT("Lua"));
    }

    if (m->has_blueprints) {
      for (int i = 0; i < m->blueprint_count; ++i) {
        if (m->blueprints[i].err_stage != MOD_BP_ERROR_NONE) {
          str_list_push_str(tmp.alloc, &parts, STR_LIT("Blueprints"));
          break;
        }
      }
    }

    if (m->has_assets && m->asset.state == MOD_ASSET_STATE_ERROR) {
      str_list_push_str(tmp.alloc, &parts, STR_LIT("Asset"));
    }

    if (parts.count <= 0) {
      out = STR_LIT("Error");
    } else {
      out = str_list_join(alloc, parts, STR_LIT("Error ("), STR_LIT(", "), STR_LIT(")"));
    }
  }
  temp_end(tmp);

  return out;
}

typedef struct ui_badge_s ui_badge_t;
struct ui_badge_s {
  str_t           text;
  struct nk_color bg;
  struct nk_color fg;
};

static inline float
ui_badge_width(struct nk_context *ctx, str_t text)
{
  return ui_text_width(ctx, text) + 24.0f;
}

static void
ui_draw_badge(struct nk_context *ctx, ui_badge_t badge)
{
  struct nk_rect               rect = {0};
  enum nk_widget_layout_states ws   = nk_widget(&rect, ctx);
  if (ws == NK_WIDGET_INVALID) {
    return;
  }

  struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);

  float badge_rounding = 5.0f;
  float pad_x          = 10.0f;

  struct nk_rect text_rect  = rect;
  text_rect.x              += pad_x;
  text_rect.w              -= pad_x * 2.0f;

  nk_fill_rect(canvas, rect, badge_rounding, badge.bg);

  ui_text_opts_t text_opts = {
    .text_alignment = NK_TEXT_CENTERED,
    .bg             = badge.bg,
    .fg             = badge.fg,
  };
  ui_text_draw(ctx, canvas, text_rect, badge.text, text_opts);
}

static void
ui_draw_badges_flow(struct nk_context *ctx, ui_badge_t *badges, int count, float row_h)
{
  if (!ctx || !badges || count <= 0) {
    return;
  }

  float avail_w = nk_window_get_content_region(ctx).w;
  float gap_x   = ctx->style.window.spacing.x;
  int   start   = 0;

  while (start < count) {
    int   end  = start;
    float used = 0.0f;

    while (end < count) {
      float w    = ui_badge_width(ctx, badges[end].text);
      float next = w + ((end > start) ? gap_x : 0.0f);
      if (end > start && used + next > avail_w) {
        break;
      }
      used += next;
      end  += 1;
    }

    if (end <= start) {
      end = start + 1;
    }

    nk_layout_row_begin(ctx, NK_STATIC, row_h, end - start);
    {
      for (int i = start; i < end; ++i) {
        float w = ui_badge_width(ctx, badges[i].text);
        nk_layout_row_push(ctx, NK_MIN(w, avail_w));
        ui_draw_badge(ctx, badges[i]);
      }
    }
    nk_layout_row_end(ctx);
    start = end;
  }
}

static void
draw_mod_header(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager, mod_t *m)
{
  static struct nk_grid_state grid_state = {0};

  temp_t tmp = temp_begin();
  {
    struct nk_color badge_bg     = nk_rgba(0, 0, 0, 96);
    struct nk_color badge_fg     = nk_rgba(228, 232, 238, 255);
    struct nk_color id_badge_bg  = nk_rgba(0, 0, 0, 120);
    struct nk_color status_fg    = ctx->style.text.color;
    str_t           kind_text    = STR_NULL;
    str_t           author_text  = STR_NULL;
    str_t           version_text = STR_NULL;
    str_t           status_text  = STR_NULL;

    str_list_t issues = {0};

    if (m->enabled) {
      issues = mod_keybind_issues(manager, &globals.actions, ui->selected, tmp.alloc);
    }

    if (mod_has_any_errors(m)) {
      status_fg = nk_rgb(220, 80, 80);
    } else if (issues.count > 0) {
      status_fg = UI_C_GOLD;
    } else if (mod_is_active(m)) {
      status_fg = nk_rgb(80, 200, 120);
    }

    if (m->dll.is_builtin) {
      kind_text = str_fmt(tmp.alloc, "%.*s (builtin)", STR_ARG(mod_kind_to_str(m->kind)));
    } else {
      kind_text = mod_kind_to_str(m->kind);
    }

    author_text  = str_fmt(tmp.alloc, "%.*s", STR_ARG(m->manifest.info.author));
    version_text = str_fmt(tmp.alloc, MOD_VERSION_FMT, MOD_VERSION_ARG(m->manifest.info.version));
    status_text  = mod_status_text(m, tmp.alloc);

    if (!mod_has_any_errors(m) && issues.count > 0) {
      status_text = str_fmt(tmp.alloc, "%.*s (keybind issues)", STR_ARG(status_text));
    }

    struct nk_text_options wrapped_text = {
      .alignment = NK_TEXT_LEFT,
      .flags     = NK_TEXT_OPTION_WRAP | NK_TEXT_OPTION_SELECTABLE | NK_TEXT_OPTION_AUTO_HEIGHT,
      .color     = ctx->style.text.color,
    };

    nk_style_push_font_size(ctx, CONFIG_NK_FONT_HEADING_SIZE);
    ui_str_ex(ctx, m->manifest.info.name, &wrapped_text);
    nk_style_pop_font_size(ctx);

    draw_spacer(ctx, 2.0f);

    ui_badge_t badges[] = {
      {kind_text, badge_bg, badge_fg},
      {author_text, badge_bg, badge_fg},
      {version_text, badge_bg, badge_fg},
      {m->manifest.info.id, id_badge_bg, badge_fg},
    };
    ui_draw_badges_flow(ctx, badges, COUNTOF(badges), 18.0f);

    draw_spacer(ctx, 2.0f);
    draw_key_value(ctx, &grid_state, STR_LIT("State:"), status_text, status_fg, false);

    for (str_node_t *node = issues.first; node; node = node->next) {
      draw_key_value(ctx, &grid_state, STR_LIT("Keybind:"), node->str, UI_C_GOLD, false);
    }

    draw_spacer(ctx, 2.0f);

    str_list_t lines = str_split_lines(tmp.alloc, m->manifest.info.description);
    for (str_node_t *node = lines.first; node; node = node->next) {
      ui_str_ex(ctx, node->str, &wrapped_text);
    }
    draw_spacer(ctx, 2.0f);

    nk_layout_row_dynamic(ctx, 20.0f, 1);
    {
      if ((m->has_assets || m->manifest.costume_count > 0) && nk_widget_is_hovered(ctx)) {
        nk_tooltip(ctx, "Restart required for changes to asset archives and costume entries");
      }

      struct nk_color button_normal      = (m->enabled) ? UI_C_CONTROL : UI_C_ACCENT;
      struct nk_color button_hover       = (m->enabled) ? UI_C_CONTROL_HOVER : UI_C_ACCENT_HOVER;
      struct nk_color button_active      = (m->enabled) ? UI_C_CONTROL_ACTIVE : UI_C_ACCENT_ACTIVE;
      struct nk_color button_border      = (m->enabled) ? UI_C_BORDER_SOFT : UI_C_BORDER_FOCUS;
      struct nk_color button_text_normal = (m->enabled) ? UI_C_RED : UI_C_TEXT;
      struct nk_color button_text_hover  = (m->enabled) ? UI_C_RED : UI_C_TEXT;
      struct nk_color button_text_active = (m->enabled) ? UI_C_RED : UI_C_TEXT;

      nk_style_push_style_item(ctx, &ctx->style.button.normal, UI_ITEM(button_normal));
      nk_style_push_style_item(ctx, &ctx->style.button.hover, UI_ITEM(button_hover));
      nk_style_push_style_item(ctx, &ctx->style.button.active, UI_ITEM(button_active));
      nk_style_push_color(ctx, &ctx->style.button.border_color, button_border);
      nk_style_push_color(ctx, &ctx->style.button.text_normal, button_text_normal);
      nk_style_push_color(ctx, &ctx->style.button.text_hover, button_text_hover);
      nk_style_push_color(ctx, &ctx->style.button.text_active, button_text_active);

      if (ui_button_str(ctx, (m->enabled) ? STR_LIT("Disable") : STR_LIT("Enable"))) {
        mod_manager_mod_set_enabled(manager, mod_handle_make(m), !m->enabled);
        mod_manager_save_cfg(manager);
      }

      nk_style_pop_color(ctx);
      nk_style_pop_color(ctx);
      nk_style_pop_color(ctx);
      nk_style_pop_color(ctx);
      nk_style_pop_style_item(ctx);
      nk_style_pop_style_item(ctx);
      nk_style_pop_style_item(ctx);
    }

    draw_spacer(ctx, 2.0f);
  }
  temp_end(tmp);
}

static bool
draw_custom_config(struct nk_context *ctx, mod_t *m)
{
  bool drawn = false;
  if (m->has_code && m->dll.funcs.draw_config) {
    m->dll.funcs.draw_config(mod_handle_make(m), ctx);
    drawn = true;
  }

  if (m->has_lua && m->lua.active && lua_mod_runtime_draw_config(m, ctx)) {
    drawn = true;
  }

  return drawn;
}

static bool
has_custom_config(mod_t *m)
{
  if (m->has_code && m->dll.funcs.draw_config) {
    return true;
  }

  return m->has_lua && m->lua.active && lua_mod_runtime_has_draw_config(m);
}

static void
draw_config_section(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager, mod_t *m)
{
  static struct nk_grid_state option_grid_state = {0};
  temp_t tmp = temp_begin();
  if (nk_tree_state_push(ctx, NK_TREE_TAB, "Config", &ui->inspector.options_open)) {
    if (!draw_custom_config(ctx, m)) {
      bool dirty = false;

      if (m->has_options) {
        for (int i = 0; i < m->option_count; ++i) {
          mod_option_info_t    *info = &m->manifest.options[i];
          mod_option_runtime_t *rt   = &m->options[i];

          dirty |= form_option_cfg(ctx, &option_grid_state, ui->keybind_capture, info->label, info, &rt->cfg, &rt->saved_cfg);
        }
      }

      if (m->has_blueprints) {
        if (nk_tree_state_push(ctx, NK_TREE_NODE, "Blueprints", &ui->inspector.options_blueprints_open)) {
          for (int i = 0; i < m->blueprint_count; ++i) {
            mod_blueprint_info_t    *info = &m->manifest.blueprints[i];
            mod_blueprint_runtime_t *rt   = &m->blueprints[i];

            draw_section_title(ctx, "%d. %.*s", i + 1, STR_ARG(info->id));
            dirty |= form_blueprint_cfg(ctx, ui->keybind_capture, info->id, &rt->cfg, &rt->saved_cfg);

            draw_spacer(ctx, 4.0f);
          }
          nk_tree_pop(ctx);
        }
      }

      nk_layout_row_dynamic(ctx, 28.0f, 2);
      {
        if (!dirty) {
          nk_widget_disable_begin(ctx);
        }

        if (nk_widget_is_hovered(ctx)) {
          nk_tooltip(ctx, "Save changes");
        }

        if (ui_button_str(ctx, STR_LIT("Save"))) {
          mod_cfg_save(manager, mod_handle_make(m));
        }

        if (nk_widget_is_hovered(ctx)) {
          nk_tooltip(ctx, "Discard unsaved changes");
        }

        if (ui_button_str(ctx, STR_LIT("Discard"))) {
          mod_cfg_revert(manager, mod_handle_make(m));
        }

        if (!dirty) {
          nk_widget_disable_end(ctx);
        }
      }

      nk_layout_row_dynamic(ctx, 28.0f, 1);
      {
        if (nk_widget_is_hovered(ctx)) {
          nk_tooltip(ctx, "Restore the mod's default settings");
        }

        if (ui_button_str(ctx, STR_LIT("Restore defaults"))) {
          mod_cfg_reset(manager, mod_handle_make(m));
        }
      }

      draw_spacer(ctx, 4.0f);
    }
    nk_tree_pop(ctx);
  }
  temp_end(tmp);
}

static void
draw_code_section(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager, mod_t *m)
{
  static struct nk_grid_state info_grid    = {0};
  static struct nk_grid_state runtime_grid = {0};

  if (nk_tree_state_push(ctx, NK_TREE_TAB, "Code", &ui->inspector.code_open)) {
    if (!m->dll.is_builtin) {
      if (nk_tree_state_push(ctx, NK_TREE_NODE, "DLL info", &ui->inspector.code_dll_info_open)) {
        draw_key_value(ctx, &info_grid, STR_LIT("Path:"), m->manifest.dll.path, UI_C_TEXT, false);
        nk_tree_pop(ctx);
      }
    }

    if (nk_tree_state_push(ctx, NK_TREE_NODE, "Runtime", &ui->inspector.code_runtime_open)) {
      draw_key_value(ctx, &runtime_grid, STR_LIT("State:"),   mod_dll_state_to_str(m->dll.state), UI_C_TEXT,                               false);
      draw_key_value(ctx, &runtime_grid, STR_LIT("Running:"), STR_BOOL(m->dll.active),            (m->dll.active) ? UI_C_GREEN : UI_C_RED, false);

      if (m->dll.err_stage != MOD_DLL_ERROR_NONE) {
        draw_error(ctx, err_msg_as_str(m->dll.err_msg));
      }

      nk_layout_row_dynamic(ctx, 28.0f, 3);
      if (m->dll.active) {
        if (nk_widget_is_hovered(ctx)) {
          nk_tooltip(ctx, "Stop (deinit)");
        }

        if (ui_button_str(ctx, STR_LIT("Stop"))) {
          mod_dll_stop(manager, mod_handle_make(m));
        }
      } else {
        if (nk_widget_is_hovered(ctx)) {
          nk_tooltip(ctx, "Start (init)");
        }

        if (ui_button_str(ctx, STR_LIT("Start"))) {
          mod_dll_start(manager, mod_handle_make(m));
        }
      }

      if (nk_widget_is_hovered(ctx)) {
        nk_tooltip(ctx, "Stop - Start");
      }

      if (ui_button_str(ctx, STR_LIT("Restart"))) {
        mod_dll_restart(manager, mod_handle_make(m));
      }

      if (nk_widget_is_hovered(ctx)) {
        nk_tooltip(ctx, "Stop - Unload - Load - Start");
      }

      if (m->dll.state == MOD_DLL_STATE_LOADED) {
        if (ui_button_str(ctx, STR_LIT("Unload"))) {
          mod_dll_unload(manager, mod_handle_make(m));
        }
      } else if (m->dll.state == MOD_DLL_STATE_UNLOADED) {
        if (ui_button_str(ctx, STR_LIT("Load"))) {
          mod_dll_unload(manager, mod_handle_make(m));
        }
      }

      nk_tree_pop(ctx);
    }

    nk_tree_pop(ctx);
    draw_spacer(ctx, 6.0f);
  }
}

static void
draw_assets_section(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager, mod_t *m)
{
  (void)manager;
  static struct nk_grid_state info_grid    = {0};
  static struct nk_grid_state runtime_grid = {0};

  if (nk_tree_state_push(ctx, NK_TREE_TAB, "Assets", &ui->inspector.assets_open)) {
    if (nk_tree_state_push(ctx, NK_TREE_NODE, "Asset files", &ui->inspector.assets_info_open)) {
      for (int i = 0; i < m->manifest.asset.set_count; ++i) {
        mod_asset_set_t *set = &m->manifest.asset.sets[i];
        if (!str_is_empty(set->pak_path)) {
          draw_key_value(ctx, &info_grid, set->skin ? STR_LIT("PAK (skin):") : STR_LIT("PAK:"), set->pak_path, UI_C_TEXT, true);
        }

        if (!str_is_empty(set->utoc_path)) {
          draw_key_value(ctx, &info_grid, set->skin ? STR_LIT("UTOC (skin):") : STR_LIT("UTOC:"), set->utoc_path, UI_C_TEXT, true);
        }

        if (!str_is_empty(set->ucas_path)) {
          draw_key_value(ctx, &info_grid, set->skin ? STR_LIT("UCAS (skin):") : STR_LIT("UCAS:"), set->ucas_path, UI_C_TEXT, true);
        }
      }
      nk_tree_pop(ctx);
    }

    if (nk_tree_state_push(ctx, NK_TREE_NODE, "Runtime", &ui->inspector.assets_runtime_open)) {
      temp_t tmp = temp_begin();
      {
        draw_key_value(ctx, &runtime_grid, STR_LIT("Mount state:"), mod_asset_state_to_str(m->asset.state), UI_C_TEXT, false);
        draw_key_value(ctx, &runtime_grid, STR_LIT("Priority:"), str_fmt(tmp.alloc, "%d", m->asset.priority), UI_C_TEXT, false);
        if (m->asset.state == MOD_ASSET_STATE_ERROR) {
          draw_error(ctx, err_msg_as_str(m->asset.last_error));
        }
      }
      temp_end(tmp);
      nk_tree_pop(ctx);
    }

    nk_tree_pop(ctx);
    draw_spacer(ctx, 6.0f);
  }
}

static void
draw_lua_section(ui_mod_manager_t *ui, struct nk_context *ctx, mod_t *m)
{
  static struct nk_grid_state info_grid    = {0};
  static struct nk_grid_state runtime_grid = {0};

  if (nk_tree_state_push(ctx, NK_TREE_TAB, "Lua", &ui->inspector.lua_open)) {
    if (nk_tree_state_push(ctx, NK_TREE_NODE, "Script info", &ui->inspector.lua_info_open)) {
      draw_key_value(ctx, &info_grid, STR_LIT("Entry:"), m->manifest.lua.path, UI_C_TEXT, false);
      draw_key_value(ctx, &info_grid, STR_LIT("Lua runtime:"), mod_lua_runtime_kind_to_str(m->manifest.lua.runtime_kind), UI_C_TEXT, false);
      nk_tree_pop(ctx);
    }

    if (nk_tree_state_push(ctx, NK_TREE_NODE, "Runtime", &ui->inspector.lua_runtime_open)) {
      draw_key_value(ctx, &runtime_grid, STR_LIT("Running:"), STR_BOOL(m->lua.active), m->lua.active ? UI_C_GREEN : UI_C_RED, false);
      if (m->lua.err_msg.len > 0) {
        draw_error(ctx, err_msg_as_str(m->lua.err_msg));
      }
      nk_tree_pop(ctx);
    }

    nk_tree_pop(ctx);
    draw_spacer(ctx, 6.0f);
  }
}

static void
draw_blueprints_section(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager, mod_t *m)
{
  static struct nk_grid_state info_grid    = {0};
  static struct nk_grid_state runtime_grid = {0};

  if (nk_tree_state_push(ctx, NK_TREE_TAB, "Blueprints", &ui->inspector.blueprints_open)) {
    if (nk_tree_state_push(ctx, NK_TREE_NODE, "Blueprint definition", &ui->inspector.blueprints_info_open)) {
      temp_t tmp = temp_begin();
      for (int i = 0; i < m->blueprint_count; ++i) {
        mod_blueprint_info_t *info = &m->manifest.blueprints[i];

        draw_section_title(ctx, "%d. %.*s", i + 1, STR_ARG(info->id));
        {
          draw_key_value(ctx, &info_grid, STR_LIT("Class path:"), info->mod_actor_class_path, UI_C_TEXT, true);
          draw_key_value(ctx, &info_grid, STR_LIT("Spawn context:"), spawn_context_to_str(info->attach_to), UI_C_TEXT, false);

          if (info->attach_to == MOD_SPAWN_CONTEXT_CUSTOM) {
            draw_key_value(ctx, &info_grid, STR_LIT("Custom class:"), info->custom_attach_class_path, UI_C_TEXT, true);
          }

          if (keybind_is_valid(info->default_spawn_keybind)) {
            str_t keybind_str = keybind_to_str(info->default_spawn_keybind, tmp.alloc);
            draw_key_value(ctx, &info_grid, STR_LIT("Default keybind:"), keybind_str, UI_C_TEXT, true);
          }
        }
        draw_spacer(ctx, 4.0f);
      }

      temp_end(tmp);
      nk_tree_pop(ctx);
    }

    if (nk_tree_state_push(ctx, NK_TREE_NODE, "Runtime", &ui->inspector.blueprints_runtime_open)) {
      for (int i = 0; i < m->blueprint_count; ++i) {
        mod_blueprint_info_t    *info = &m->manifest.blueprints[i];
        mod_blueprint_runtime_t *rt   = &m->blueprints[i];

        draw_section_title(ctx, "%d. %.*s", i + 1, STR_ARG(info->id));
        {
          temp_t tmp = temp_begin();
          {
            draw_key_value(ctx, &runtime_grid, STR_LIT("Active:"),   STR_BOOL(rt->active), (rt->active) ? UI_C_GREEN : UI_C_RED, false);
            draw_key_value(ctx, &runtime_grid, STR_LIT("Instance:"), str_fmt(tmp.alloc, "%p", rt->actor), UI_C_TEXT, false);
          }
          temp_end(tmp);
        }

        if (rt->err_stage != MOD_BP_ERROR_NONE) {
          draw_error(ctx, err_msg_as_str(rt->err_msg));
        }

        nk_layout_row_dynamic(ctx, 28.0f, 1);
        if (rt->active) {
          if (nk_widget_is_hovered(ctx)) {
            nk_tooltip(ctx, "Despawn active blueprint instance");
          }

          if (ui_button_str(ctx, STR_LIT("Despawn"))) {
            mod_blueprint_despawn(manager, mod_handle_make(m), i);
          }
        } else {
          if (nk_widget_is_hovered(ctx)) {
            nk_tooltip(ctx, "Spawn a blueprint instance");
          }

          if (ui_button_str(ctx, STR_LIT("Spawn"))) {
            mod_blueprint_spawn(manager, mod_handle_make(m), i);
          }
        }

        draw_spacer(ctx, 4.0f);
      }

      nk_tree_pop(ctx);
    }

    nk_tree_pop(ctx);
    draw_spacer(ctx, 6.0f);
  }
}

static void
reorder_sync_from_want(ui_mod_manager_t *ui, mod_manager_t *manager)
{
  ui->reorder.order_count  = manager->mod_order.count;
  ui->reorder.dirty        = false;
  ui->reorder.selected_idx = 0;

  for (int i = 0; i < manager->mod_order.count; ++i) {
    ui->reorder.order[i] = manager->mod_order.want[i];
    if (ui->selected == ui->reorder.order[i]) {
      ui->reorder.selected_idx = i;
    }
  }
}

static void
reorder_apply_to_want(ui_mod_manager_t *ui, mod_manager_t *manager)
{
  manager->mod_order.count = ui->reorder.order_count;
  for (int i = 0; i < ui->reorder.order_count; ++i) {
    manager->mod_order.want[i] = ui->reorder.order[i];
  }
}

static void
reorder_swap(ui_mod_manager_t *ui, int a, int b)
{
  if (a < 0 || b < 0 || a >= ui->reorder.order_count || b >= ui->reorder.order_count || a == b) {
    return;
  }

  mod_handle_t tmp     = ui->reorder.order[a];
  ui->reorder.order[a] = ui->reorder.order[b];
  ui->reorder.order[b] = tmp;

  ui->reorder.selected_idx = b;
  ui->reorder.dirty        = true;
}

static void
dialog_window_init_centered(ui_mod_manager_t *ui, ui_dialog_window_t *win, float w, float h)
{
  if (!win || win->inited) {
    return;
  }

  win->bounds.x = ((float)ui->vw - w) * 0.5f;
  win->bounds.y = ((float)ui->vh - h) * 0.5f;
  win->bounds.w = w;
  win->bounds.h = h;
  win->inited   = true;
}

// static bool
// dialog_is_open(ui_mod_manager_t *ui)
// {
//   return ui->dialog.kind != UI_DIALOG_NONE;
// }

static void
dialog_open(ui_mod_manager_t *ui, struct nk_context *ctx, ui_dialog_kind_t kind, mod_manager_t *manager)
{
  if (kind == UI_DIALOG_NONE) {
    return;
  }

  /* save the originating focus before opening a separate window */
  if (ui->dialog.kind == UI_DIALOG_NONE) {
    ui->dialog.return_focus = nk_nav_save_focus(ctx);
  }

  if (ui->dialog.kind != kind) {
    ui->config_scroll  = (struct nk_scroll){0};
    ui->reorder_scroll = (struct nk_scroll){0};
  }

  ui->dialog.kind = kind;

  switch (kind) {
    case UI_DIALOG_CONFIG: {
      dialog_window_init_centered(ui, &ui->dialog.config_win, 520.0f, 420.0f);
      break;
    }

    case UI_DIALOG_REORDER: {
      dialog_window_init_centered(ui, &ui->dialog.reorder_win, 480.0f, 520.0f);
      reorder_sync_from_want(ui, manager);
      break;
    }
  }
}

static void
dialog_close(ui_mod_manager_t *ui, struct nk_context *ctx)
{
  struct nk_nav_bookmark bookmark;

  if (ui->dialog.kind == UI_DIALOG_NONE) {
    return;
  }

  bookmark = ui->dialog.return_focus;

  ui->dialog.kind         = UI_DIALOG_NONE;
  ui->dialog.return_focus = (struct nk_nav_bookmark){0};

  nk_window_set_focus(ctx, "mod_manager");

  if (nk_nav_active(ctx)) {
    nk_nav_restore_focus(ctx, bookmark);
  }
}

static void
dialog_keep_above_manager(struct nk_context *ctx, const char *dialog_name)
{
  if (nk_window_is_active(ctx, "mod_manager")) {
    nk_window_set_focus(ctx, dialog_name);
  }
}

static void
draw_config_dialog(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager)
{
  if (ui->dialog.kind != UI_DIALOG_CONFIG) {
    return;
  }

  const char *name  = "Config";
  nk_flags    flags = NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE | NK_WINDOW_CLOSABLE | NK_WINDOW_TITLE | NK_WINDOW_NO_SCROLLBAR;

  const float min_w = 460.0f;
  const float min_h = 240.0f;

  dialog_keep_above_manager(ctx, name);

  if (nk_begin(ctx, name, ui->dialog.config_win.bounds, flags)) {
    struct nk_rect content  = nk_window_get_content_region(ctx);
    float          gap_y    = ctx->style.window.spacing.y;
    float          footer_h = 28.0f;
    float          body_h   = NK_MAX(80.0f, content.h - footer_h - gap_y * 3.0f);

    ui_win_clamp_bounds(ctx, name, nk_vec2(min_w, min_h), nk_vec2((float)ui->vw, (float)ui->vh));

    bool dirty = false;

    nk_layout_row_dynamic(ctx, body_h, 1);
    {
      if (nk_group_scrolled_begin(ctx, &ui->config_scroll, "config.body", 0)) {
        if (nk_tree_state_push(ctx, NK_TREE_TAB, "Manager", &ui->inspector.config_manager)) {
          dirty |= form_manager_cfg(ctx, ui->keybind_capture, manager);
          nk_tree_state_pop(ctx);
        }

        if (nk_tree_state_push(ctx, NK_TREE_TAB, "Console", &ui->inspector.config_console)) {
          dirty |= form_console_cfg(ctx, ui->keybind_capture, &globals.ui_manager.console);
          nk_tree_state_pop(ctx);
        }

        nk_group_scrolled_end(ctx);
      }
    }

    nk_layout_row_dynamic(ctx, footer_h, 2);
    {
      if (!dirty) {
        nk_widget_disable_begin(ctx);
      }

      if (nk_widget_is_hovered(ctx)) {
        nk_tooltip(ctx, "Apply pending changes");
      }

      if (ui_button_str(ctx, STR_LIT("Apply"))) {
        mod_manager_save_cfg(manager);
        dialog_close(ui, ctx);
      }

      if (!dirty) {
        nk_widget_disable_end(ctx);
      }

      if (nk_widget_is_hovered(ctx)) {
        nk_tooltip(ctx, "Cancel pending changes and close window");
      }

      if (ui_button_str(ctx, STR_LIT("Close"))) {
        dialog_close(ui, ctx);
      }
    }
  }
  nk_end(ctx);

  if (nk_window_is_closed(ctx, name)) {
    dialog_close(ui, ctx);
  }
}

static void
draw_reorder_content(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager)
{
  struct nk_rect content  = nk_window_get_content_region(ctx);
  float          gap_x    = ctx->style.window.spacing.x;
  float          action_w = NK_CLAMP(content.w * 0.28f, 120.0f, 180.0f);
  float          list_w   = NK_MAX(120.0f, content.w - action_w - gap_x);
  float          row_h    = NK_MAX(120.0f, content.h);

  nk_layout_row_begin(ctx, NK_STATIC, row_h, 2);
  {
    nk_layout_row_push(ctx, list_w);
    if (nk_group_scrolled_begin(ctx, &ui->reorder_scroll, "reorder.list", 0)) {
      temp_t tmp = temp_begin();

      nk_layout_row_dynamic(ctx, 24.0f, 1);
      for (int i = 0; i < ui->reorder.order_count; ++i) {
        mod_t *m = mod_handle_resolve(manager, ui->reorder.order[i]);
        if (!m) {
          continue;
        }

        nk_bool selected = (i == ui->reorder.selected_idx);
        str_t   kind     = str_fmt(tmp.alloc, "[%.*s]", STR_ARG(mod_kind_to_str(m->kind)));
        str_t   name     = m->manifest.info.name;
        str_t   line     = str_fmt(tmp.alloc, "%02d. %-6.*s %.*s", i + 1, STR_ARG(kind), STR_ARG(name));

        nk_selectable_text(ctx, (char *)line.data, (int)line.len, NK_TEXT_LEFT, &selected);
        if (selected) {
          ui->reorder.selected_idx = i;
        }
      }

      temp_end(tmp);
      nk_group_scrolled_end(ctx);
    }

    nk_layout_row_push(ctx, action_w);
    if (nk_group_begin(ctx, "reorder.actions", NK_WINDOW_NO_SCROLLBAR)) {
      nk_layout_row_dynamic(ctx, 28.0f, 1);
      if (ui_button_str(ctx, STR_LIT("Move Up"))) {
        reorder_swap(ui, ui->reorder.selected_idx, ui->reorder.selected_idx - 1);
      }

      nk_layout_row_dynamic(ctx, 28.0f, 1);
      if (ui_button_str(ctx, STR_LIT("Move Down"))) {
        reorder_swap(ui, ui->reorder.selected_idx, ui->reorder.selected_idx + 1);
      }

      nk_layout_row_dynamic(ctx, 8.0f, 1);
      nk_spacing(ctx, 1);

      nk_layout_row_dynamic(ctx, 28.0f, 1);

      if (nk_widget_is_hovered(ctx)) {
        nk_tooltip(ctx, "Apply the new mod order");
      }

      if (ui_button_str(ctx, STR_LIT("Apply"))) {
        reorder_apply_to_want(ui, manager);
        mod_manager_save_cfg(manager);
        dialog_close(ui, ctx);
      }

      if (nk_widget_is_hovered(ctx)) {
        nk_tooltip(ctx, "Discard changes and close");
      }

      if (ui_button_str(ctx, STR_LIT("Cancel"))) {
        dialog_close(ui, ctx);
      }

      nk_group_end(ctx);
    }
  }
  nk_layout_row_end(ctx);
}

static void
draw_reorder_dialog(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager)
{
  if (ui->dialog.kind != UI_DIALOG_REORDER) {
    return;
  }

  const char *name  = "Reorder Mods";
  nk_flags    flags = NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE | NK_WINDOW_CLOSABLE | NK_WINDOW_TITLE | NK_WINDOW_NO_SCROLLBAR;

  const float min_w = 420.0f;
  const float min_h = 320.0f;

  dialog_keep_above_manager(ctx, name);

  if (nk_begin(ctx, name, ui->dialog.reorder_win.bounds, flags)) {
    ui_win_clamp_bounds(ctx, name, nk_vec2(min_w, min_h), nk_vec2((float)ui->vw, (float)ui->vh));
    draw_reorder_content(ui, ctx, manager);
  }
  nk_end(ctx);

  if (nk_window_is_closed(ctx, name)) {
    dialog_close(ui, ctx);
  }
}

static bool
draw_mod_list_row(struct nk_context *ctx, mod_handle_t mod_handle, str_t name, ui_item_state_t st, bool is_selected)
{
  struct nk_color dot_color = nk_rgb(120, 130, 145);

  if (st == UI_ITEM_ACTIVE) {
    dot_color = nk_rgb(80, 200, 120);
  } else if (st == UI_ITEM_ERROR) {
    dot_color = nk_rgb(220, 80, 80);
  } else if (st == UI_ITEM_ISSUES) {
    dot_color = UI_C_GOLD;
  }

  ui_nk_select_row_opts_t opts = {
    .text      = name,
    .selected  = is_selected,
    .show_dot  = true,
    .dot_color = dot_color,
    .pad_x     = 10.0f,
    .dot_d     = 8.0f,
    .key       = (nk_hash)mod_handle,
  };

  return ui_select_row(ctx, &opts);
}

static nk_hash
nav_focus_region(const struct nk_context *ctx)
{
  const struct nk_nav *nav = &ctx->nav;
  if (!nav->active || !nav->focus) {
    return 0;
  }

  for (int i = 0; i < nav->count[nav->current]; ++i) {
    if (nav->stops[nav->current][i].id == nav->focus) {
      return nav->stops[nav->current][i].nav_region;
    }
  }

  return 0;
}

static void
draw_right_panel(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager)
{
  mod_t *m = mod_handle_resolve(manager, ui->selected);
  if (!m) {
    nk_layout_row_dynamic(ctx, 24.0f, 1);
    nk_label(ctx, "Select a mod to view its details", NK_TEXT_LEFT);
    return;
  }

  draw_mod_header(ui, ctx, manager, m);

  if (m->has_options || m->has_blueprints || has_custom_config(m)) {
    draw_config_section(ui, ctx, manager, m);
  }

  if (m->has_code) {
    draw_code_section(ui, ctx, manager, m);
  }

  if (m->has_lua) {
    draw_lua_section(ui, ctx, m);
  }

  if (m->has_assets) {
    draw_assets_section(ui, ctx, manager, m);
  }

  if (m->has_blueprints) {
    draw_blueprints_section(ui, ctx, manager, m);
  }

  if (m->manifest.costume_count > 0) {
    nk_layout_row_dynamic(ctx, 20.0f, 1);
    nk_labelf(ctx, NK_TEXT_LEFT, "Costume entries: %d (changes take effect after restart)", m->manifest.costume_count);
  }

  if (m->has_code && m->dll.funcs.draw_panel) {
    m->dll.funcs.draw_panel(mod_handle_make(m), ctx);
  }

  if (m->has_lua && m->lua.active) {
    lua_mod_runtime_draw_panel(m, ctx);
  }

  if (!m->has_options && !m->has_code && !m->has_lua && !m->has_assets && !m->has_blueprints && m->manifest.costume_count == 0) {
    nk_layout_row_dynamic(ctx, 20.0f, 1);
    nk_label(ctx, "This mod does not expose any settings or runtime controls", NK_TEXT_LEFT);
  }

  draw_spacer(ctx, 2.0f);
}

static void
draw_body(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager, bool gamepad_input)
{
  struct nk_rect content = nk_window_get_content_region(ctx);

  const float pad_x = 8.0f;
  const float pad_y = 8.0f;

  const float gap_x = ctx->style.window.spacing.x;
  const float gap_y = ctx->style.window.spacing.y;

  const float help_h     = 28.0f;
  const float help_gap   = 6.0f;
  const float splitter_w = 8.0f;
  const float button_h   = 28.0f;

  const float available_w = NK_MAX(0.0f, content.w - pad_x * 2.0f);
  const float available_h = NK_MAX(0.0f, content.h - pad_y * 2.0f);

  const float body_h   = NK_MAX(0.0f, available_h - help_h - help_gap);
  const float footer_h = button_h * 2.0f + gap_y;
  const float list_h   = NK_MAX(0.0f, body_h - footer_h);

  const float split_w   = NK_MAX(0.0f, available_w - splitter_w - gap_x * 2.0f);
  const float min_left  = NK_MIN(120.0f, split_w);
  const float min_right = NK_MIN(240.0f, split_w - min_left);

  float left_w  = NK_CLAMP(min_left, available_w * ui->split.ratio, split_w - min_right);
  float right_w = split_w - left_w;

  struct nk_rect list_r     = nk_rect(pad_x, pad_y, left_w, NK_MAX(0.0f, list_h - gap_y));
  struct nk_rect button1_r  = nk_rect(pad_x, pad_y + list_h, left_w, button_h);
  struct nk_rect button2_r  = nk_rect(pad_x, pad_y + list_h + button_h + gap_y, left_w, button_h);
  struct nk_rect splitter_r = nk_rect(pad_x + left_w + gap_x, pad_y, splitter_w, body_h);
  struct nk_rect right_r    = nk_rect(splitter_r.x + splitter_w + gap_x, pad_y, right_w, body_h);
  struct nk_rect help_r     = nk_rect(pad_x, pad_y + body_h + help_gap, available_w, help_h);

  nk_layout_space_begin(ctx, NK_STATIC, content.h, 6);
  {
    struct nk_rect track_screen = nk_layout_space_rect_to_screen(ctx, nk_rect(pad_x, pad_y, available_w, body_h));

    const nk_hash region_left     = NK_GET_ID_STRING(ctx, "navigation.left");
    const nk_hash region_splitter = NK_GET_ID_STRING(ctx, "navigation.splitter");
    const nk_hash region_right    = NK_GET_ID_STRING(ctx, "navigation.right");

    nk_hash previous_region = nk_nav_set_region(ctx, region_left);

    nk_layout_space_push(ctx, list_r);
    if (nk_group_scrolled_begin(ctx, &ui->list_scroll, "left.list", NK_WINDOW_NO_SCROLLBAR_H)) {
      nk_layout_row_dynamic(ctx, 24.0f, 1);
      for (int i = 0; i < manager->mod_order.count; ++i) {
        mod_handle_t h = manager->mod_order.want[i];
        mod_t       *m = mod_handle_resolve(manager, h);
        if (!m) {
          continue;
        }

        bool            is_selected = (h == ui->selected);
        ui_item_state_t st          = ui_mod_state(manager, h, m);

        if (draw_mod_list_row(ctx, h, m->manifest.info.name, st, is_selected)) {
          ui->selected = h;
        }
      }
      nk_group_scrolled_end(ctx);
    }

    nk_layout_space_push(ctx, button1_r);
    if (ui_button_str(ctx, STR_LIT("Reorder mods"))) {
      dialog_open(ui, ctx, UI_DIALOG_REORDER, manager);
    }

    nk_layout_space_push(ctx, button2_r);
    if (ui_button_str(ctx, STR_LIT("Settings"))) {
      dialog_open(ui, ctx, UI_DIALOG_CONFIG, manager);
    }

    nk_nav_set_region(ctx, region_splitter);
    nk_layout_space_push(ctx, splitter_r);
    {
      ui_nk_splitter_opts_t split_opts = {
        .axis           = UI_NK_AXIS_X,
        .track          = track_screen,
        .gap_before     = gap_x,
        .min_before     = 180.0f,
        .min_after      = 320.0f,
        .line_thickness = 2.0f,
        .disabled       = false, //dialog_is_open(ui),
      };

      ui_splitter(ctx, &ui->split, &split_opts);
    }

    nk_nav_set_region(ctx, region_right);
    nk_layout_space_push(ctx, right_r);
    if (nk_group_scrolled_begin(ctx, &ui->panel_scroll, "right.panel", NK_WINDOW_NO_SCROLLBAR_H)) {
      draw_right_panel(ui, ctx, manager);
      nk_group_scrolled_end(ctx);
    }

    nk_nav_set_region(ctx, previous_region);

    nk_layout_space_push(ctx, help_r);
    {
      ui_help_draw(ctx, gamepad_input);
    }

    nk_hash region = nav_focus_region(ctx);
    if (region == region_left) {
      ui->list_focus = nk_nav_save_focus(ctx);
    } else if (region == region_right && ui->list_focus.id && nk_nav_cancel_unused(ctx)) {
      ctx->nav.cancel = nk_false;
      nk_nav_restore_focus(ctx, ui->list_focus);
    }
  }
  nk_layout_space_end(ctx);
}

void
ui_mod_manager_draw(ui_mod_manager_t *ui, struct nk_context *ctx, mod_manager_t *manager, unsigned int viewport_width, unsigned int viewport_height, bool gamepad_input)
{
  const char *name = "mod_manager";

  if (!ui_mod_manager_is_open(ui)) {
    if (!nk_window_is_hidden(ctx, name)) {
      nk_window_show(ctx, name, NK_HIDDEN);
    }
    return;
  }

  nk_flags flags =
    NK_WINDOW_BORDER |
    NK_WINDOW_MOVABLE |
    NK_WINDOW_SCALABLE |
    NK_WINDOW_TITLE |
    NK_WINDOW_CLOSABLE |
    NK_WINDOW_NO_SCROLLBAR |
    NK_WINDOW_MINIMIZABLE |
    NK_WINDOW_CLOSE_BUTTON_HIDES;

  ui->vw = viewport_width;
  ui->vh = viewport_height;

  float vw         = (float)ui->vw;
  float vh         = (float)ui->vh;
  float win_width  = NK_MIN(1000.0f, vw);
  float win_height = NK_MIN(600.0f, vh);

  bool unset     = ui->bounds.x == 0 && ui->bounds.y == 0 && ui->bounds.w == 0 && ui->bounds.h == 0;
  bool offscreen = ui->bounds.x >= vw || ui->bounds.y >= vh || ui->bounds.x + ui->bounds.w <= 0 || ui->bounds.y + ui->bounds.h <= 0;

  /* the game window can be smaller than the default size, or shrink while the manager is away */
  if (unset || offscreen) {
    ui->bounds = (struct nk_rect){
      .x = (vw - win_width) * 0.5f,
      .y = (vh - win_height) * 0.5f,
      .w = win_width,
      .h = win_height,
    };

    struct nk_window *win = nk_window_find(ctx, name);
    if (win) {
      win->bounds = ui->bounds;
    }
  }

  static char title[256] = {0};
  str_write_fmt(title, sizeof(title), "Mod manager - %.1f FPS", globals.fps);

  if (nk_begin_titled(ctx, name, title, ui->bounds, flags)) {
    ui->bounds = nk_window_get_bounds(ctx);

    if (ui->focus_on_open) {
      nk_window_set_focus(ctx, name);
      ui->focus_on_open = false;
    }

    draw_body(ui, ctx, manager, gamepad_input);
  }
  nk_end(ctx);

  if (ui->dialog.config_win.inited) {
    draw_config_dialog(ui, ctx, manager);
  }

  if (ui->dialog.reorder_win.inited) {
    draw_reorder_dialog(ui, ctx, manager);
  }

  if (nk_window_is_hidden(ctx, name)) {
    ui_mod_manager_close(ui);
  }
}

void
ui_mod_manager_toggle(ui_mod_manager_t *ui)
{
  if (ui) {
    ui->closed        = !ui->closed;
    ui->focus_on_open = !ui->closed;
  }
}

void
ui_mod_manager_open(ui_mod_manager_t *ui)
{
  if (ui) {
    ui->closed        = false;
    ui->focus_on_open = true;
  }
}

void
ui_mod_manager_close(ui_mod_manager_t *ui)
{
  if (ui) {
    ui->closed = true;
  }
}

bool
ui_mod_manager_is_open(ui_mod_manager_t *ui)
{
  if (!ui) {
    return false;
  }
  return !ui->closed;
}

void
ui_mod_manager_init(ui_mod_manager_t *ui, ui_keybind_capture_t *cap)
{
  *ui = (ui_mod_manager_t){
    .keybind_capture = cap,
    .split =
      {
        .ratio    = 0.28f,
        .dragging = false,
        .hovering = false,
      },
    .dialog =
      {
        .kind = UI_DIALOG_NONE,
      },
    .inspector =
      {
        .info_open               = NK_MAXIMIZED,
        .code_open               = NK_MAXIMIZED,
        .code_dll_info_open      = NK_MINIMIZED,
        .code_runtime_open       = NK_MAXIMIZED,
        .lua_open                = NK_MAXIMIZED,
        .lua_info_open           = NK_MINIMIZED,
        .lua_runtime_open        = NK_MAXIMIZED,
        .blueprints_open         = NK_MAXIMIZED,
        .blueprints_info_open    = NK_MINIMIZED,
        .blueprints_runtime_open = NK_MAXIMIZED,
        .assets_open             = NK_MAXIMIZED,
        .assets_info_open        = NK_MAXIMIZED,
        .assets_runtime_open     = NK_MAXIMIZED,
        .options_open            = NK_MAXIMIZED,
        .options_code_open       = NK_MINIMIZED,
        .options_blueprints_open = NK_MINIMIZED,
        .options_assets_open     = NK_MINIMIZED,
        .config_manager          = NK_MAXIMIZED,
        .config_console          = NK_MAXIMIZED,
      },
    .selected = MOD_HANDLE_INVALID,
    .closed   = true,
    .inited   = true,
  };
}

