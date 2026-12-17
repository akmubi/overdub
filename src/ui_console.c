#include "ui_console.h"

#include "overdub/arena.h"
#include "overdub/str.h"
#include "overdub/unreal.h"

#include "config.h"
#include "globals.h"
#include "log.h"
#include "lua_mod_runtime.h"
#include "ui_nuklear.h"

#include <stdio.h>
#include <windows.h>

#define UI_CONSOLE_PREFIX_CAP (UI_CONSOLE_TIMESTAMP_CAP + 6)

enum {
  UI_CONSOLE_PREFIX_TIMESTAMP = 1 << 0,
  UI_CONSOLE_PREFIX_LEVEL     = 1 << 1,
};

void
ui_console_on_frame_begin(ui_console_t *console, uint64_t frame_counter)
{
  if (!unreal_is_in_game_thread()) {
    return;
  }

  log_ui_on_frame_begin(frame_counter);
  ui_console_flush_logs(console);
}

static void
ui_console_format_timestamp(char buffer[UI_CONSOLE_TIMESTAMP_CAP], const SYSTEMTIME *time, uint64_t frame)
{
  snprintf(buffer, UI_CONSOLE_TIMESTAMP_CAP, "%04d-%02d-%02d %02d:%02d:%02d.%03d#%03llu",
           time->wYear, time->wMonth, time->wDay, time->wHour, time->wMinute, time->wSecond, time->wMilliseconds, (unsigned long long)frame);
}

static void
ui_console_message_timestamp(const log_message_t *message, char buffer[UI_CONSOLE_TIMESTAMP_CAP])
{
  FILETIME now = {
    .dwLowDateTime  = (DWORD)message->timestamp,
    .dwHighDateTime = (DWORD)(message->timestamp >> 32),
  };
  FILETIME   local_time;
  SYSTEMTIME time = {0};
  FileTimeToLocalFileTime(&now, &local_time);
  FileTimeToSystemTime(&local_time, &time);
  ui_console_format_timestamp(buffer, &time, message->frame);
}

static str_t
ui_console_level_prefix(ui_console_log_level_t level)
{
  switch (level) {
  case UI_CONSOLE_LOG_DEBUG:
    return STR_LIT("[DBG] ");
  case UI_CONSOLE_LOG_INFO:
    return STR_LIT("[INF] ");
  case UI_CONSOLE_LOG_WARN:
    return STR_LIT("[WRN] ");
  case UI_CONSOLE_LOG_ERROR:
    return STR_LIT("[ERR] ");
  default:
    return STR_LIT("[UNK] ");
  }
}

static struct nk_color
ui_console_level_color(ui_console_log_level_t level)
{
  switch (level) {
  case UI_CONSOLE_LOG_DEBUG:
    return nk_rgb(150, 150, 150);
  case UI_CONSOLE_LOG_INFO:
    return nk_rgb(220, 220, 220);
  case UI_CONSOLE_LOG_WARN:
    return nk_rgb(255, 200, 50);
  case UI_CONSOLE_LOG_ERROR:
    return nk_rgb(255, 80, 80);
  default:
    return nk_rgb(200, 200, 200);
  }
}

static inline ui_console_position_t
ui_console_position_from_str(str_t s)
{
  if (str_equal_icase(s, STR_LIT("bottom"))) {
    return UI_CONSOLE_POSITION_BOTTOM;
  } else if (str_equal_icase(s, STR_LIT("top"))) {
    return UI_CONSOLE_POSITION_TOP;
  }

  return UI_CONSOLE_POSITION_BOTTOM;
}

static inline ui_console_log_level_t
ui_console_log_level_from_str(str_t s)
{
  if (str_equal_icase(s, STR_LIT("debug"))) {
    return UI_CONSOLE_LOG_DEBUG;
  } else if (str_equal_icase(s, STR_LIT("info"))) {
    return UI_CONSOLE_LOG_INFO;
  } else if (str_equal_icase(s, STR_LIT("warn"))) {
    return UI_CONSOLE_LOG_WARN;
  } else if (str_equal_icase(s, STR_LIT("error"))) {
    return UI_CONSOLE_LOG_ERROR;
  }

  return UI_CONSOLE_LOG_DEBUG;
}

static str_t g_level_names[UI_CONSOLE_LOG_LEVEL_MAX] = {
  [UI_CONSOLE_LOG_DEBUG] = STR_CLIT("Debug"),
  [UI_CONSOLE_LOG_INFO]  = STR_CLIT("Info"),
  [UI_CONSOLE_LOG_WARN]  = STR_CLIT("Warn"),
  [UI_CONSOLE_LOG_ERROR] = STR_CLIT("Error"),
};

static str_t g_position_names[UI_CONSOLE_POSITION_MAX] = {
  [UI_CONSOLE_POSITION_BOTTOM] = STR_CLIT("Bottom"),
  [UI_CONSOLE_POSITION_TOP]    = STR_CLIT("Top"),
};

static inline str_t
ui_console_position_to_str(ui_console_position_t pos)
{
  if (pos < UI_CONSOLE_POSITION_MAX) {
    return g_position_names[pos];
  }
  return g_position_names[UI_CONSOLE_POSITION_BOTTOM];
}

static inline str_t
ui_console_log_level_to_str(ui_console_log_level_t level)
{
  if (level < UI_CONSOLE_LOG_LEVEL_MAX) {
    return g_level_names[level];
  }
  return g_level_names[UI_CONSOLE_LOG_DEBUG];
}

str_array_t
ui_console_log_level_str_array(void)
{
  return str_array_make(g_level_names, COUNTOF(g_level_names));
}

str_array_t
ui_console_position_str_array(void)
{
  return str_array_make(g_position_names, COUNTOF(g_position_names));
}

static uint8_t *
ui_console_line_slot_ptr(ui_console_t *console, int slot_idx)
{
  uint64_t stride = (uint64_t)console->max_line_len + UI_CONSOLE_PREFIX_CAP;
  return console->line_text_storage + (uint64_t)slot_idx * stride + UI_CONSOLE_PREFIX_CAP;
}

static uint8_t
ui_console_prefix_flags(const ui_console_t *console)
{
  uint8_t flags = 0;

  if (console->cfg.show_timestamp) {
    flags |= UI_CONSOLE_PREFIX_TIMESTAMP;
  }

  if (console->cfg.show_log_level) {
    flags |= UI_CONSOLE_PREFIX_LEVEL;
  }

  return flags;
}

static void
ui_console_update_line_prefix(ui_console_line_t *line, uint8_t flags)
{
  uint8_t *start = line->text.data;

  if (flags & UI_CONSOLE_PREFIX_LEVEL) {
    str_t prefix = ui_console_level_prefix(line->level);
    start -= prefix.len;
    mem_copy(start, prefix.data, prefix.len);
  }

  if (flags & UI_CONSOLE_PREFIX_TIMESTAMP) {
    str_t timestamp = str_from_cstr(line->timestamp);
    start -= timestamp.len + 1;
    mem_copy(start, timestamp.data, timestamp.len);
    start[timestamp.len] = ' ';
  }

  uint64_t prefix_len = (uint64_t)(line->text.data - start);
  line->display_text = (str_t){.data = start, .len = prefix_len + line->text.len};
  line->row_w  = 0.0f;
  line->wrap_w = 0.0f;
  line->wrap_h = 0.0f;
}

static void
ui_console_update_prefixes(ui_console_t *console)
{
  uint8_t flags = ui_console_prefix_flags(console);
  if (console->prefix_flags == flags) {
    return;
  }

  // rebuild retained prefixes only when a toggle changes
  console->prefix_flags = flags;
  int count = MIN_VAL(console->line_count, console->max_lines);

  for (int i = 0; i < count; ++i) {
    ui_console_update_line_prefix(&console->lines[i], flags);
  }
}

static uint8_t *
ui_console_history_slot_ptr(ui_console_t *console, int slot_idx)
{
  return console->history_storage + ((uint64_t)slot_idx * (uint64_t)console->input_max);
}

static str_t
ui_console_slot_copy(uint8_t *dst, int dst_cap, str_t src)
{
  if (!dst || dst_cap <= 0) {
    return (str_t){0};
  }

  if (str_is_empty(src)) {
    dst[0] = 0;
    return str_make(dst, 0);
  }

  uint64_t n = MIN_VAL(src.len, (uint64_t)(dst_cap - 1));
  mem_copy(dst, src.data, n);
  dst[n] = 0;
  return str_make(dst, n);
}

static str_t
ui_console_line_copy(uint8_t *dst, int dst_cap, str_t src)
{
  if (!dst || dst_cap <= 0) {
    return (str_t){0};
  }

  uint64_t dst_len = 0;
  for (uint64_t src_idx = 0; src_idx < src.len && dst_len < (uint64_t)(dst_cap - 1); ++src_idx) {
    if (src.data[src_idx] == '\t') {
      uint64_t space_count = CONFIG_NK_CONSOLE_TAB_WIDTH - (dst_len % CONFIG_NK_CONSOLE_TAB_WIDTH);
      while (space_count > 0 && dst_len < (uint64_t)(dst_cap - 1)) {
        dst[dst_len++] = ' ';
        space_count -= 1;
      }
    } else {
      dst[dst_len++] = src.data[src_idx];
    }
  }

  dst[dst_len] = 0;
  // empty messages still need a slot pointer for the prefix
  return (str_t){.data = dst, .len = dst_len};
}

static void
ui_console_set_input(ui_console_t *console, str_t text)
{
  console->input = ui_console_slot_copy(console->input_buf, console->input_max, text);
}

static void
ui_console_clear_input(ui_console_t *console)
{
  ui_console_set_input(console, (str_t){0});
  console->history_pos = -1;
}

static int
ui_console_history_oldest_abs_index(ui_console_t *console)
{
  int oldest = console->history_count - console->history_max;
  return (oldest > 0) ? oldest : 0;
}

static void
ui_console_push_history(ui_console_t *console, str_t text)
{
  if (!console->history || !console->history_storage) {
    return;
  }

  text = str_trim_space(text);
  if (str_is_empty(text)) {
    return;
  }

  int      abs_idx  = console->history_count;
  int      slot_idx = abs_idx % console->history_max;
  uint8_t *slot     = ui_console_history_slot_ptr(console, slot_idx);

  console->history[slot_idx]  = ui_console_slot_copy(slot, console->input_max, text);
  console->history_count     += 1;
  console->history_pos        = -1;
}

static void
ui_console_history_prev(ui_console_t *console)
{
  if (!console->history || !console->history_storage) {
    return;
  }

  if (console->history_count <= 0) {
    return;
  }

  int oldest = ui_console_history_oldest_abs_index(console);
  if (console->history_pos < 0) {
    console->history_pos = console->history_count - 1;
  } else if (console->history_pos > oldest) {
    console->history_pos -= 1;
  }

  int slot_idx = console->history_pos % console->history_max;
  ui_console_set_input(console, console->history[slot_idx]);
}

static void
ui_console_history_next(ui_console_t *console)
{
  if (!console->history || !console->history_storage) {
    return;
  }

  if (console->history_pos < 0) {
    return;
  }

  console->history_pos += 1;
  if (console->history_pos >= console->history_count) {
    ui_console_clear_input(console);
    return;
  }

  int slot_idx = console->history_pos % console->history_max;
  ui_console_set_input(console, console->history[slot_idx]);
}

static void
ui_console_store_line(ui_console_t *console, ui_console_log_level_t level, str_t text, const char *timestamp)
{
  ASSERT(unreal_is_in_game_thread());

  if (!console->lines || !console->line_text_storage) {
    return;
  }

  int                slot_idx = console->line_count % console->max_lines;
  ui_console_line_t *l        = &console->lines[slot_idx];
  uint8_t           *slot     = ui_console_line_slot_ptr(console, slot_idx);

  l->text  = ui_console_line_copy(slot, console->max_line_len, text);
  l->level = level;
  ui_console_slot_copy((uint8_t *)l->timestamp, sizeof(l->timestamp), str_from_cstr(timestamp));
  ui_console_update_line_prefix(l, ui_console_prefix_flags(console));

  console->line_count       += 1;
  console->scroll_to_bottom  = true;
}

void
ui_console_init(ui_console_t *console, allocator_t alloc)
{
  if (console->inited) {
    return;
  }

  console->max_lines    = CONFIG_NK_CONSOLE_MAX_LINES;
  console->max_line_len = CONFIG_NK_CONSOLE_MAX_LINE_LEN + 1;
  console->input_max    = CONFIG_NK_CONSOLE_MAX_INPUT_LEN;
  console->history_max  = CONFIG_NK_CONSOLE_MAX_HISTORY;
  console->history_pos  = -1;

  uint64_t line_stride = (uint64_t)console->max_line_len + UI_CONSOLE_PREFIX_CAP;

  console->lines             = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, ui_console_line_t, console->max_lines);
  console->line_text_storage = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, uint8_t, (uint64_t)console->max_lines * line_stride);

  console->input_buf = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, uint8_t, console->input_max);
  console->input     = str_make(console->input_buf, 0);

  console->history         = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, str_t, console->history_max);
  console->history_storage = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, uint8_t, (uint64_t)console->history_max *(uint64_t)console->input_max);

  console->cfg.toggle_bind    = keybind_parse(CONFIG_NK_CONSOLE_DEFAULT_TOGGLE_KEY, KEYBIND_NULL);
  console->cfg.auto_scroll    = true;
  console->cfg.wrap_lines     = true;
  console->cfg.show_timestamp = false;
  console->cfg.show_log_level = false;
  console->cfg.position       = UI_CONSOLE_POSITION_BOTTOM;
  console->cfg.min_level      = UI_CONSOLE_LOG_DEBUG;
  console->saved_cfg          = console->cfg;
  console->prefix_flags       = 0;

  console->drag.height_ratio = CONFIG_NK_CONSOLE_DEFAULT_HEIGHT_RATIO;
  console->drag.dragging     = false;
  console->drag.hovering     = false;
  console->scroll            = (struct nk_scroll){0};
  console->scroll_to_bottom  = true;
  console->focus_input       = false;
  console->inited            = true;
  console->closed            = true;

  lua_unreal_context_init(&console->lua_unreal);
  if (lua_runtime_init(&console->lua) && !lua_unreal_register(console->lua.state, &console->lua_unreal)) {
    LOG_ERROR("Failed to register the Lua Unreal bindings");
  }
}

bool
ui_console_load_cfg(ui_console_t *console, str_list_t lines)
{
  ASSERT(console != NULL);

  for (str_node_t *node = lines.first; node; node = node->next) {
    str_t key   = {0};
    str_t value = {0};
    if (!ini_parse_kv(node->str, &key, &value)) {
      continue;
    }

    if (str_equal_icase(key, STR_LIT("toggle_keybind"))) {
      console->cfg.toggle_bind = keybind_parse(value, KEYBIND_NULL);
    } else if (str_equal_icase(key, STR_LIT("auto_scroll"))) {
      console->cfg.auto_scroll = str_parse_bool(value, true);
    } else if (str_equal_icase(key, STR_LIT("wrap_lines"))) {
      console->cfg.wrap_lines = str_parse_bool(value, true);
    } else if (str_equal_icase(key, STR_LIT("show_timestamp"))) {
      console->cfg.show_timestamp = str_parse_bool(value, false);
    } else if (str_equal_icase(key, STR_LIT("show_log_level"))) {
      console->cfg.show_log_level = str_parse_bool(value, false);
    } else if (str_equal_icase(key, STR_LIT("position"))) {
      console->cfg.position = ui_console_position_from_str(value);
    } else if (str_equal_icase(key, STR_LIT("min_level"))) {
      console->cfg.min_level = ui_console_log_level_from_str(value);
    }
  }

  return true;
}

void
ui_console_commit_cfg(ui_console_t *console)
{
  if (console) {
    console->saved_cfg = console->cfg;
  }
}

void
ui_console_save_cfg(ui_console_t *console, allocator_t alloc, str_list_t *lines)
{
  ASSERT(console != NULL);
  ASSERT(lines != NULL);

  str_t toggle_bind_str = keybind_to_str(console->cfg.toggle_bind, alloc);

  str_list_push_str_fmt(alloc, lines, "toggle_keybind = %.*s", STR_ARG(toggle_bind_str));
  str_list_push_str_fmt(alloc, lines, "auto_scroll    = %.*s", STR_ARG(STR_BOOL(console->cfg.auto_scroll)));
  str_list_push_str_fmt(alloc, lines, "wrap_lines     = %.*s", STR_ARG(STR_BOOL(console->cfg.wrap_lines)));
  str_list_push_str_fmt(alloc, lines, "show_timestamp = %.*s", STR_ARG(STR_BOOL(console->cfg.show_timestamp)));
  str_list_push_str_fmt(alloc, lines, "show_log_level = %.*s", STR_ARG(STR_BOOL(console->cfg.show_log_level)));
  str_list_push_str_fmt(alloc, lines, "position       = %.*s", STR_ARG(ui_console_position_to_str(console->cfg.position)));
  str_list_push_str_fmt(alloc, lines, "min_level      = %.*s", STR_ARG(ui_console_log_level_to_str(console->cfg.min_level)));
}

bool
ui_console_cfg_is_dirty(ui_console_t *console)
{
  if (console) {
    if (!keybind_equal(console->cfg.toggle_bind, console->saved_cfg.toggle_bind)) {
      return true;
    }

    if (console->cfg.auto_scroll != console->saved_cfg.auto_scroll) {
      return true;
    }

    if (console->cfg.wrap_lines != console->saved_cfg.wrap_lines) {
      return true;
    }

    if (console->cfg.show_timestamp != console->saved_cfg.show_timestamp) {
      return true;
    }

    if (console->cfg.show_log_level != console->saved_cfg.show_log_level) {
      return true;
    }

    if (console->cfg.position != console->saved_cfg.position) {
      return true;
    }

    if (console->cfg.min_level != console->saved_cfg.min_level) {
      return true;
    }
  }

  return false;
}

void
ui_console_append_log(ui_console_t *console, const log_message_t *message)
{
  ASSERT(unreal_is_in_game_thread());

  char timestamp[UI_CONSOLE_TIMESTAMP_CAP];
  ui_console_message_timestamp(message, timestamp);

  temp_t tmp = temp_begin();
  {
    str_list_t lines = str_split_lines(tmp.alloc, message->text);

    for (str_node_t *node = lines.first; node; node = node->next) {
      ui_console_store_line(console, ui_console_level_from_log(message->level), node->str, timestamp);
    }
  }
  temp_end(tmp);
}

void
ui_console_flush_logs(ui_console_t *console)
{
  if (!unreal_is_in_game_thread()) {
    return;
  }

  if (console->inited) {
    log_ui_flush(console);
  }
}

static log_level_t
ui_console_level_from_unreal(elog_verbosity_type_t verbosity)
{
  switch (verbosity & ELVT_VERBOSITY_MASK) {
    case ELVT_FATAL:
    case ELVT_ERROR: {
      return LOG_LEVEL_ERROR;
    }

    case ELVT_WARNING: {
      return LOG_LEVEL_WARN;
    }

    case ELVT_VERBOSE:
    case ELVT_VERY_VERBOSE: {
      return LOG_LEVEL_DEBUG;
    }

    default: {
      return LOG_LEVEL_INFO;
    }
  }
}

static void
ui_console_unreal_output(void *user, str_t text, elog_verbosity_type_t verbosity)
{
  (void)user;
  log_ui_enqueue(ui_console_level_from_unreal(verbosity), text);
}

static bool
ui_console_execute_builtin(ui_console_t *console, mod_manager_t *mod_manager, str_t cmd_name, str_t cmd_args)
{
  if (str_equal(cmd_name, STR_LIT("help"), STR_CMP_IGNORE_CASE)) {
    CONSOLE_INFO("Overdub commands:");
    CONSOLE_INFO("  :help - List available commands");
    CONSOLE_INFO("  :unreal <command> - Execute an Unreal console command");
    CONSOLE_INFO("Enter Lua expressions or statements without a prefix.");

    for (int i = 0; i < mod_manager->mod_order.count; ++i) {
      mod_handle_t h = mod_manager->mod_order.runtime[i];
      mod_t       *m = mod_handle_resolve(mod_manager, h);

      str_t lua_commands[CONFIG_NK_CONSOLE_MAX_COMMANDS];
      int   lua_command_count = lua_mod_runtime_snapshot_commands(m, lua_commands, COUNTOF(lua_commands));
      int dll_command_count = m && m->has_code && m->dll.active ? m->dll.command_count : 0;

      if (m && (lua_command_count > 0 || dll_command_count > 0)) {
        CONSOLE_INFO("Commands provided by '%.*s':", STR_ARG(m->manifest.info.name));

        for (int j = 0; j < lua_command_count; ++j) {
          CONSOLE_INFO("  :%.*s - Lua command", STR_ARG(lua_commands[j]));
        }

        for (int j = 0; j < dll_command_count; ++j) {
          mod_cmd_t *cmd = &m->dll.commands[j];
          CONSOLE_INFO("  :%.*s - %.*s", STR_ARG(cmd->name), STR_ARG(cmd->description));
        }
      }
    }
    return true;
  }

  if (str_equal(cmd_name, STR_LIT("unreal"), STR_CMP_IGNORE_CASE)) {
    if (str_is_empty(cmd_args)) {
      CONSOLE_ERROR("Usage: :unreal <command>");
      return true;
    }

    if (!unreal_execute_console_command(cmd_args, ui_console_unreal_output, console)) {
      CONSOLE_ERROR("Unreal console command execution is unavailable");
    }

    return true;
  }

  return false;
}

static void
ui_console_execute(ui_console_t *console, mod_manager_t *mod_manager, str_t input)
{
  input = str_trim_space(input);
  if (str_is_empty(input)) {
    return;
  }

  ui_console_push_history(console, input);
  CONSOLE_INFO("%s %.*s", input.data[0] == ':' ? ">" : "lua>", STR_ARG(input));

  if (input.data[0] != ':') {
    lua_runtime_execute(&console->lua, input);
    return;
  }

  input = str_trim_space(str_slice(input, 1, input.len));
  if (str_is_empty(input)) {
    CONSOLE_ERROR("Missing Overdub command after ':'. Type ':help' to list available commands.");
    return;
  }

  str_t cmd_name = input;
  str_t cmd_args = {0};

  uint64_t split_idx = 0;
  if (str_find(input, STR_LIT(" "), 0, &split_idx)) {
    cmd_name = str_slice(input, 0, split_idx);
    cmd_args = str_trim_leading_space(str_slice(input, split_idx + 1, input.len));
  }

  if (ui_console_execute_builtin(console, mod_manager, cmd_name, cmd_args)) {
    return;
  }

  if (mod_manager_dispatch_command(mod_manager, cmd_name, cmd_args)) {
    return;
  }

  CONSOLE_ERROR("Unknown Overdub command ':%.*s'. Type ':help' to list available commands.", STR_ARG(cmd_name));
}

static int
ui_console_codepoints(str_t text)
{
  int count = 0;

  for (uint64_t i = 0; i < text.len; ++i) {
    count += (text.data[i] & 0xC0) != 0x80;
  }
  return count;
}

/* stands in for rows that are not drawn */
static void
ui_console_skip_rows(struct nk_context *ctx, float height, float width)
{
  float row_h = height - ctx->style.window.spacing.y;

  /* an empty row: nk_spacing on a full row would add another one */
  if (row_h > 0.0f) {
    nk_layout_row_static(ctx, row_h, (int)NK_MAX(1.0f, width), 1);
  }
}

/* Only the rows in view are drawn: shaping every line each frame cost most of the frame with a full log.
 * A row's height is kept from when it was drawn; before that it is guessed from its length (the font is monospace). */
static void
ui_console_draw_lines(ui_console_t *console, struct nk_context *ctx)
{
  if (!console->lines) {
    return;
  }

  ui_console_update_prefixes(console);

  bool           wrap      = console->cfg.wrap_lines;
  struct nk_rect view      = nk_window_get_content_region(ctx);
  float          spacing   = ctx->style.window.spacing.y;
  struct nk_vec2 padding   = ctx->style.text.padding;
  float          line_h    = ctx->style.font_size + 2.0f * padding.y;
  float          single_h  = wrap ? line_h + 2.0f * padding.y : CONFIG_NK_CONSOLE_LINE_HEIGHT;
  float          wrap_w    = NK_MAX(1.0f, nk_layout_row_calculate_usable_space(&ctx->style, ctx->current->layout->type, ctx->current->layout->bounds.w, 1) - 2.0f * padding.x);
  float          char_w    = NK_MAX(1.0f, ui_text_width(ctx, STR_LIT("M")));
  float          view_top  = (float)console->scroll.y - single_h;
  float          view_end  = (float)console->scroll.y + view.h + single_h;
  float          y         = 0.0f;
  float          skipped   = 0.0f;
  float          widest    = view.w;
  int            total     = console->line_count;
  int            visible   = MIN_VAL(total, console->max_lines);
  int            start     = MAX_VAL(0, total - visible);
  int            shown     = 0;
  float          origin_y  = ctx->current->layout->bounds.y - (float)console->scroll.y;

  /* the lines out of view still count for a selection over them and its copy */
  struct nk_text_options hidden = {.flags = NK_TEXT_OPTION_SELECTABLE};

  for (int i = 0; i < visible; ++i) {
    ui_console_line_t *line = &console->lines[(start + i) % console->max_lines];

    if (line->level < console->cfg.min_level) {
      continue;
    }

    str_t text = line->display_text;
    float h    = single_h;

    if (wrap && line->wrap_w == wrap_w && line->wrap_h > 0.0f) {
      h = line->wrap_h;
    } else if (wrap) {
      float rows = NK_MAX(1.0f, (float)(int)((float)ui_console_codepoints(text) * char_w / wrap_w + 0.999f));
      h          = line_h * rows + 2.0f * padding.y;
    } else {
      widest = NK_MAX(widest, line->row_w);
    }

    shown += 1;

    if (y + h + spacing < view_top || y > view_end) {
      nk_text_hidden(ctx, (const char *)text.data, (int)text.len, &hidden, nk_rect(view.x, origin_y + y, view.w, h));
      skipped += h + spacing;
      y       += h + spacing;
      continue;
    }

    ui_console_skip_rows(ctx, skipped, widest);
    skipped = 0.0f;

    struct nk_text_options options = {
      .alignment = NK_TEXT_LEFT,
      .flags     = NK_TEXT_OPTION_SELECTABLE,
      .color     = ui_console_level_color(line->level),
    };

    if (wrap) {
      options.flags |= NK_TEXT_OPTION_WRAP | NK_TEXT_OPTION_AUTO_HEIGHT;
    } else {
      if (line->row_w == 0.0f) {
        line->row_w = ui_text_width(ctx, text);
      }

      widest = NK_MAX(widest, line->row_w);
      nk_layout_row_static(ctx, CONFIG_NK_CONSOLE_LINE_HEIGHT, (int)line->row_w, 1);
    }

    ui_str_ex(ctx, text, &options);

    if (wrap) {
      line->wrap_w = wrap_w;
      line->wrap_h = ctx->current->layout->row.height - spacing;
      h            = line->wrap_h;
    }

    y += h + spacing;
  }

  ui_console_skip_rows(ctx, skipped, widest);

  if (shown == 0) {
    nk_layout_row_static(ctx, CONFIG_NK_CONSOLE_LINE_HEIGHT, 1, 1);
    nk_spacing(ctx, 1);
  }
}

static bool
ui_console_draw_log_widget(ui_console_t *console, struct nk_context *ctx)
{
  bool selection_active = false;

  if (nk_group_scrolled_begin(ctx, &console->scroll, "console.log", 0)) {
    if (console->cfg.wrap_lines) {
      console->scroll.x = 0;
    }
    ui_console_draw_lines(console, ctx);
    selection_active = ctx->current->layout->text_selection.selection.active;
    nk_group_scrolled_end(ctx);
  }

  if (console->cfg.auto_scroll) {
    if (console->scroll_to_bottom) {
      console->scroll.y = console->scroll.prev_max_y;
    }
    console->scroll_to_bottom = false;
  }

  return selection_active;
}

static void
ui_console_draw_cmd_widget(ui_console_t *console, mod_manager_t *mod_manager, struct nk_context *ctx, bool log_selection_active)
{
  struct nk_input *in = &ctx->input;

  bool history_changed = false;
  if (nk_window_is_any_hovered(ctx) || nk_item_is_any_active(ctx)) {
    if (nk_input_is_key_pressed(in, NK_KEY_UP)) {
      ui_console_history_prev(console);
      history_changed = true;
    } else if (nk_input_is_key_pressed(in, NK_KEY_DOWN)) {
      ui_console_history_next(console);
      history_changed = true;
    }
  }

  bool just_focused = console->focus_input;

  if (console->focus_input || nk_window_is_active(ctx, CONFIG_UI_CONSOLE_WINDOW_NAME)) {
    /* with a gamepad, Y activates the field instead */
    if (!console->gamepad_input) {
      nk_edit_focus(ctx, NK_EDIT_ALWAYS_INSERT_MODE);
      console->input_auto_focused = true;
    }
    console->focus_input = false;
  }

  /* the field the console focused itself lets the gamepad go, so the right stick scrolls the log */
  if (console->gamepad_input && console->input_auto_focused) {
    nk_edit_unfocus(ctx);
    console->input_auto_focused = false;
  }

  int   input_len = (int)console->input.len;
  int   max       = console->input_max;
  char *buf       = (char *)console->input_buf;

  enum nk_keys log_selection_keys[] = {
    NK_KEY_COPY,
    NK_KEY_LEFT,
    NK_KEY_RIGHT,
    NK_KEY_TEXT_SELECT_ALL,
    NK_KEY_TEXT_WORD_LEFT,
    NK_KEY_TEXT_WORD_RIGHT,
  };

  struct nk_key saved_log_selection_keys[COUNTOF(log_selection_keys)];
  struct nk_key text_end_key = in->keyboard.keys[NK_KEY_TEXT_END];
  struct nk_key shift_key    = in->keyboard.keys[NK_KEY_SHIFT];

  for (int i = 0; i < COUNTOF(log_selection_keys); ++i) {
    enum nk_keys key            = log_selection_keys[i];
    saved_log_selection_keys[i] = in->keyboard.keys[key];
    if (log_selection_active) {
      in->keyboard.keys[key].clicked = 0;
    }
  }

  if (console->input_sel_restore && !just_focused && ctx->current->edit.active && !history_changed) {
    struct nk_edit_state *edit_state = &ctx->current->edit;
    int                   runes      = nk_utf_len(buf, input_len);

    edit_state->cursor    = NK_CLAMP(0, console->input_cursor,    runes);
    edit_state->sel_start = NK_CLAMP(0, console->input_sel_start, runes);
    edit_state->sel_end   = NK_CLAMP(0, console->input_sel_end,   runes);

    console->input_sel_restore = false;
  } else if (console->input_sel_restore && !just_focused) {
    console->input_sel_restore = false;
  }

  if (history_changed) {
    struct nk_edit_state *edit_state = &ctx->current->edit;
    edit_state->cursor               = 0;
    edit_state->sel_start            = 0;
    edit_state->sel_end              = 0;
    in->keyboard.keys[NK_KEY_SHIFT]  = (struct nk_key){0};

    if (input_len > 0) {
      in->keyboard.keys[NK_KEY_TEXT_END] = (struct nk_key){.down = nk_true, .clicked = 1};
    } else {
      edit_state->scrollbar.x = 0;
    }
  }

  nk_flags flags =
    (nk_flags)NK_EDIT_FIELD      |
    NK_EDIT_SELECTABLE           |
    NK_EDIT_CLIPBOARD            |
    NK_EDIT_SIG_ENTER            |
    NK_EDIT_GOTO_END_ON_ACTIVATE |
    NK_EDIT_ALWAYS_INSERT_MODE;

  nk_flags edit = nk_edit_string(ctx, flags, buf, &input_len, max, nk_filter_default);

  for (int i = 0; i < COUNTOF(log_selection_keys); ++i) {
    in->keyboard.keys[log_selection_keys[i]] = saved_log_selection_keys[i];
  }
  in->keyboard.keys[NK_KEY_TEXT_END] = text_end_key;
  in->keyboard.keys[NK_KEY_SHIFT]    = shift_key;

  console->input = str_make(console->input_buf, (uint64_t)input_len);

  if (ctx->current->edit.active && !console->input_sel_restore) {
    console->input_cursor    = ctx->current->edit.cursor;
    console->input_sel_start = ctx->current->edit.sel_start;
    console->input_sel_end   = ctx->current->edit.sel_end;
  }

  if (edit & NK_EDIT_COMMITED) {
    ui_console_execute(console, mod_manager, console->input);
    ui_console_clear_input(console);
  }
}

static void
ui_console_draw_level_selector(ui_console_t *console, struct nk_context *ctx, float popup_w)
{
  const char *items[UI_CONSOLE_LOG_LEVEL_MAX] = {
    [UI_CONSOLE_LOG_DEBUG] = (const char *)g_level_names[UI_CONSOLE_LOG_DEBUG].data,
    [UI_CONSOLE_LOG_INFO]  = (const char *)g_level_names[UI_CONSOLE_LOG_INFO].data,
    [UI_CONSOLE_LOG_WARN]  = (const char *)g_level_names[UI_CONSOLE_LOG_WARN].data,
    [UI_CONSOLE_LOG_ERROR] = (const char *)g_level_names[UI_CONSOLE_LOG_ERROR].data,
  };

  int selected = console->cfg.min_level;
  selected = nk_combo(ctx, items, COUNTOF(items), selected, (int)CONFIG_NK_CONSOLE_INPUT_HEIGHT, nk_vec2(popup_w, FLT_MAX));
  if (selected >= 0 && selected < UI_CONSOLE_LOG_LEVEL_MAX) {
    ui_console_log_level_t new_level = (ui_console_log_level_t)selected;

    if (new_level != console->cfg.min_level) {
      console->cfg.min_level    = new_level;
      console->scroll_to_bottom = true;
    }
  }
}

void
ui_console_toggle(ui_console_t *console)
{
  if (console) {
    console->closed = !console->closed;
    if (!console->closed) {
      console->focus_input       = true;
      console->input_sel_restore = true;
    }
  }
}

void
ui_console_open(ui_console_t *console)
{
  if (console) {
    if (console->closed) {
      console->input_sel_restore = true;
    }
    console->closed      = false;
    console->focus_input = true;
  }
}

void
ui_console_close(ui_console_t *console)
{
  if (console) {
    console->closed        = true;
    console->drag.dragging = false;
    console->drag.hovering = false;
  }
}

bool
ui_console_is_open(ui_console_t *console)
{
  if (!console) {
    return false;
  }
  return !console->closed;
}

static void
ui_console_draw_handle(ui_console_t *console, struct nk_context *ctx, float viewport_h, float window_y, float window_h)
{
  struct nk_interaction item = {0};

  nk_hash key = nk_murmur_hash(&console, (int)sizeof(console), NK_FLAG(29));

  bool visible = nk_interaction_begin(
    ctx,
    &item,
    key,
    NK_NAV_STOP_ADJUST |
    NK_NAV_STOP_NO_CLICK |
    NK_NAV_STOP_NO_DEFAULT |
    NK_NAV_STOP_CONTINUOUS,
    nk_vec2(0, 0),
    viewport_h > 0.0f);

  console->drag.hovering = item.hovered;
  console->drag.dragging = item.enabled && item.pointer_captured;

  if (item.enabled) {
    float pixels = item.nav_adjust_delta.y;
    if (console->cfg.position == UI_CONSOLE_POSITION_TOP) {
      pixels = -pixels;
    }

    console->drag.height_ratio += pixels / NK_MAX(viewport_h, 1.0f);

    if (visible && item.pointer_pressed && item.pointer_captured) {
      console->drag.drag_offset_y = item.pointer_origin.y - item.bounds.y;
    }

    if ((item.pointer_captured || item.pointer_released) && !(item.pointer_pressed && item.pointer_released)) {
      float handle_y = item.pointer_position.y - console->drag.drag_offset_y;
      float console_h;

      if (console->cfg.position == UI_CONSOLE_POSITION_BOTTOM) {
        float handle_offset = item.bounds.y - window_y;
        float new_window_y  = handle_y - handle_offset;

        console_h = viewport_h - new_window_y;
      } else {
        float handle_bottom_gap = (window_y + window_h) - (item.bounds.y + item.bounds.h);

        console_h = handle_y + item.bounds.h + handle_bottom_gap - window_y;
      }

      console->drag.height_ratio = console_h / NK_MAX(viewport_h, 1.0f);
    }
  }

  float min_ratio = CONFIG_NK_CONSOLE_MIN_HEIGHT / NK_MAX(viewport_h, 1.0f);
  min_ratio = NK_MIN(min_ratio, 1.0f);

  console->drag.height_ratio = NK_CLAMP(min_ratio, console->drag.height_ratio, 1.0f);
  if (!visible) {
    return;
  }

  struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
  struct nk_color           idle   = ui_nk_style_item_color_or(ctx->style.selectable.normal_active, ctx->style.text.color);
  struct nk_color           hover  = ui_nk_style_item_color_or(ctx->style.selectable.hover_active, idle);
  struct nk_color           drag   = ui_nk_style_item_color_or(ctx->style.selectable.pressed_active, hover);
  struct nk_color           color  = idle;

  if (item.state & NK_WIDGET_STATE_ACTIVE) {
    color = drag;
  } else if (item.hovered || item.focused) {
    color = hover;
  }

  float line_h = 2.0f;
  float line_y = item.bounds.y + (item.bounds.h - line_h) * 0.5f;
  nk_fill_rect(canvas, nk_rect(item.bounds.x, line_y, item.bounds.w, line_h), 0.0f, color);
}

void
ui_console_draw(ui_console_t *console, struct nk_context *ctx, mod_manager_t *mod_manager, unsigned int viewport_width, unsigned int viewport_height)
{
  if (!unreal_is_in_game_thread()) {
    return;
  }

  ui_console_flush_logs(console);

  if (!console->inited || !ctx) {
    return;
  }

  if (!ui_console_is_open(console)) {
    if (!nk_window_is_hidden(ctx, CONFIG_UI_CONSOLE_WINDOW_NAME)) {
      nk_window_show(ctx, CONFIG_UI_CONSOLE_WINDOW_NAME, NK_HIDDEN);
    }
    return;
  }

  float vw = (float)viewport_width;
  float vh = (float)viewport_height;

  nk_window_set_maximize_bounds(ctx, nk_rect(0.0f, 0.0f, vw, vh));

  float console_x = 0.0f;
  float console_w = vw;
  float console_h = vh * console->drag.height_ratio;
  float console_y = (console->cfg.position == UI_CONSOLE_POSITION_TOP) ? 0.0f : vh - console_h;

  nk_flags flags = NK_WINDOW_BORDER | NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_CLOSE_BUTTON_HIDES;

  struct nk_rect bounds = nk_rect(console_x, console_y, console_w, console_h);
  if (nk_begin(ctx, CONFIG_UI_CONSOLE_WINDOW_NAME, bounds, flags)) {
    if (console->focus_input) {
      nk_window_set_focus(ctx, CONFIG_UI_CONSOLE_WINDOW_NAME);
    }

    struct nk_rect content = nk_window_get_content_region(ctx);

    float pad_y = ctx->style.window.padding.y;
    float gap_y = ctx->style.window.spacing.y;
    float gap_x = ctx->style.window.spacing.x;

    float handle_h = CONFIG_NK_CONSOLE_HANDLE_HEIGHT;
    float input_h  = CONFIG_NK_CONSOLE_INPUT_HEIGHT;
    float log_h    = content.h - handle_h - input_h - gap_y * 2.0f - pad_y * 2.0f;

    log_h = NK_MAX(log_h, CONFIG_NK_CONSOLE_LINE_HEIGHT);

    float level_w = 90.0f;
    float input_w = content.w - gap_x - level_w;

    input_w = NK_MAX(input_w, 80.0f);

    struct nk_rect handle_r = {0};
    struct nk_rect log_r    = {0};
    struct nk_rect input_r  = {0};
    struct nk_rect level_r  = {0};

    if (console->cfg.position == UI_CONSOLE_POSITION_BOTTOM) {
      handle_r = nk_rect(0, 0, content.w, handle_h);

      log_r    = nk_rect(0, handle_r.y + handle_r.h + gap_y, content.w, log_h);
      input_r  = nk_rect(0, log_r.y + log_r.h + gap_y, input_w, input_h);
      level_r  = nk_rect(input_w + gap_x, log_r.y + log_r.h + gap_y, level_w, input_h);
    } else {
      log_r    = nk_rect(0, 0, content.w, log_h);
      input_r  = nk_rect(0, log_r.y + log_r.h + gap_y, input_w, input_h);
      level_r  = nk_rect(input_w + gap_x, log_r.y + log_r.h + gap_y, level_w, input_h);

      handle_r = nk_rect(0, input_r.y + input_r.h + gap_y, content.w, handle_h);
    }

    nk_layout_space_begin(ctx, NK_STATIC, content.h, 4);
    {
      nk_layout_space_push(ctx, handle_r);

      ui_console_draw_handle(console, ctx, vh, console_y, console_h);

      nk_layout_space_push(ctx, log_r);
      bool log_selection_active = ui_console_draw_log_widget(console, ctx);

      nk_layout_space_push(ctx, input_r);
      ui_console_draw_cmd_widget(console, mod_manager, ctx, log_selection_active);

      nk_layout_space_push(ctx, level_r);
      ui_console_draw_level_selector(console, ctx, level_r.w);
    }
    nk_layout_space_end(ctx);
  }
  nk_end(ctx);

  if (nk_window_is_hidden(ctx, CONFIG_UI_CONSOLE_WINDOW_NAME)) {
    ui_console_close(console);
  }
}
