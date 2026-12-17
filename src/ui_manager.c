#include "ui_manager.h"

#include "overdub/arena.h"
#include "overdub/input.h"
#include "overdub/str.h"

#include "mod_manager.h"
#include "ui_console.h"
#include "ui_mod_manager.h"
#include "ui_nuklear.h"

#include "vendor_nuklear.h"

#include "globals.h"

#include <math.h>
#include <windows.h>

static void
set_button_colors(struct nk_style_button *button)
{
  button->normal          = UI_ITEM(UI_C_CONTROL);
  button->hover           = UI_ITEM(UI_C_CONTROL_HOVER);
  button->active          = UI_ITEM(UI_C_CONTROL_ACTIVE);
  button->border_color    = UI_C_BORDER;
  button->text_background = UI_C_CONTROL;

  button->text_normal = UI_C_TEXT;
  button->text_hover  = UI_C_TEXT;
  button->text_active = UI_C_TEXT;
}

static void
set_style(ui_manager_t *manager, struct nk_context *ctx)
{
  (void)manager;

  const struct nk_color colors[NK_COLOR_COUNT] = {
    [NK_COLOR_TEXT]                    = UI_C_TEXT,
    [NK_COLOR_WINDOW]                  = UI_C_BG_WINDOW,
    [NK_COLOR_HEADER]                  = UI_C_HEADER,
    [NK_COLOR_BORDER]                  = UI_C_BORDER,

    [NK_COLOR_BUTTON]                  = UI_C_CONTROL,
    [NK_COLOR_BUTTON_HOVER]            = UI_C_CONTROL_HOVER,
    [NK_COLOR_BUTTON_ACTIVE]           = UI_C_CONTROL_ACTIVE,

    [NK_COLOR_TOGGLE]                  = UI_C_EDIT,
    [NK_COLOR_TOGGLE_HOVER]            = UI_C_CONTROL_HOVER,
    [NK_COLOR_TOGGLE_CURSOR]           = UI_C_ACCENT,

    [NK_COLOR_SELECT]                  = UI_C_BG_PANEL,
    [NK_COLOR_SELECT_ACTIVE]           = UI_C_SELECT,

    [NK_COLOR_SLIDER]                  = UI_C_EDIT,
    [NK_COLOR_SLIDER_CURSOR]           = UI_C_ACCENT,
    [NK_COLOR_SLIDER_CURSOR_HOVER]     = UI_C_ACCENT_HOVER,
    [NK_COLOR_SLIDER_CURSOR_ACTIVE]    = UI_C_ACCENT_ACTIVE,

    [NK_COLOR_PROPERTY]                = UI_C_CONTROL,
    [NK_COLOR_EDIT]                    = UI_C_EDIT,
    [NK_COLOR_EDIT_CURSOR]             = UI_C_TEXT,
    [NK_COLOR_COMBO]                   = UI_C_CONTROL,

    [NK_COLOR_CHART]                   = UI_C_BG_PANEL,
    [NK_COLOR_CHART_COLOR]             = UI_C_ACCENT,
    [NK_COLOR_CHART_COLOR_HIGHLIGHT]   = UI_C_ACCENT_HOVER,

    [NK_COLOR_SCROLLBAR]               = UI_C_SCROLLBAR,
    [NK_COLOR_SCROLLBAR_CURSOR]        = UI_C_SCROLLBAR_CURSOR,
    [NK_COLOR_SCROLLBAR_CURSOR_HOVER]  = UI_C_SCROLLBAR_CURSOR_HOVER,
    [NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = UI_C_ACCENT,

    [NK_COLOR_TAB_HEADER]              = UI_C_HEADER,

    [NK_COLOR_KNOB]                    = UI_C_CONTROL,
    [NK_COLOR_KNOB_CURSOR]             = UI_C_ACCENT,
    [NK_COLOR_KNOB_CURSOR_HOVER]       = UI_C_ACCENT_HOVER,
    [NK_COLOR_KNOB_CURSOR_ACTIVE]      = UI_C_ACCENT_ACTIVE,
  };

  nk_style_from_table(ctx, colors);

  struct nk_style *s = &ctx->style;

  /* Navigation */
  s->nav_highlight = UI_C_BORDER_FOCUS;
  s->nav_active    = UI_C_ACCENT_HOVER;
  s->nav_move      = UI_C_GOLD;
  s->nav_resize    = UI_C_GREEN;

  /* Window */
  s->window.rounding         = 0.0f;
  s->window.border           = 1.0f;
  s->window.group_border     = 0.0f;
  s->window.scrollbar_size   = nk_vec2(10.0f, 10.0f);
  s->window.scaler           = UI_ITEM(UI_C_TEXT_DIM);

  s->window.padding          = nk_vec2(6.0f, 6.0f);
  s->window.spacing          = nk_vec2(4.0f, 4.0f);
  s->window.group_padding    = nk_vec2(4.0f, 4.0f);

  /* Window header */
  s->window.header.normal = UI_ITEM(UI_C_HEADER);
  s->window.header.hover  = UI_ITEM(UI_C_HEADER_HOVER);
  s->window.header.active = UI_ITEM(UI_C_HEADER_ACTIVE);

  s->window.header.label_normal = UI_C_TEXT_MUTED;
  s->window.header.label_hover  = UI_C_TEXT;
  s->window.header.label_active = UI_C_TEXT;

  s->window.header.close_button.hover       = UI_ITEM(UI_C_RED_BORDER);
  s->window.header.close_button.active      = UI_ITEM(UI_C_RED);
  s->window.header.close_button.text_active = UI_C_RED_TEXT;
  s->window.header.minimize_button.hover    = UI_ITEM(UI_C_CONTROL_HOVER);
  s->window.header.minimize_button.active   = UI_ITEM(UI_C_CONTROL_ACTIVE);

  /* Buttons */
  s->button.rounding = 3.0f;
  s->button.padding  = nk_vec2(4.0f, 2.0f);

  s->contextual_button.normal   = nk_style_item_hide();
  s->contextual_button.hover    = UI_ITEM(UI_C_BG_HOVER);
  s->contextual_button.active   = UI_ITEM(UI_C_BG_ACTIVE);
  s->contextual_button.rounding = 3.0f;

  s->menu_button.normal   = nk_style_item_hide();
  s->menu_button.hover    = UI_ITEM(UI_C_BG_HOVER);
  s->menu_button.active   = UI_ITEM(UI_C_BG_ACTIVE);
  s->menu_button.rounding = 3.0f;

  /* Selectable widgets */
  s->selectable.normal  = nk_style_item_hide();
  s->selectable.hover   = UI_ITEM(UI_C_BG_HOVER);
  s->selectable.pressed = UI_ITEM(UI_C_BG_ACTIVE);

  s->selectable.normal_active  = UI_ITEM(UI_C_SELECT);
  s->selectable.hover_active   = UI_ITEM(UI_C_SELECT_HOVER);
  s->selectable.pressed_active = UI_ITEM(UI_C_SELECT_ACTIVE);

  s->selectable.rounding = 3.0f;
  s->selectable.padding  = nk_vec2(4.0f, 2.0f);

  /* Checkbox / option */
  s->checkbox.normal = UI_ITEM(UI_C_EDIT);
  s->checkbox.hover  = UI_ITEM(UI_C_CONTROL_HOVER);
  s->checkbox.active = UI_ITEM(UI_C_CONTROL_ACTIVE);

  s->checkbox.cursor_normal = UI_ITEM(UI_C_ACCENT);
  s->checkbox.cursor_hover  = UI_ITEM(UI_C_ACCENT_HOVER);

  s->checkbox.border_color = UI_C_BORDER;
  s->checkbox.border       = 1.0f;
  s->checkbox.padding      = nk_vec2(2.0f, 2.0f);
  s->checkbox.spacing      = 6.0f;

  s->option = s->checkbox;

  /* Slider */
  s->slider.bar_normal = UI_C_BORDER;
  s->slider.bar_hover  = UI_C_SCROLLBAR_CURSOR;
  s->slider.bar_active = UI_C_SCROLLBAR_CURSOR_HOVER;
  s->slider.bar_filled = UI_C_SLIDER_BAR;

  s->slider.bar_height  = 4.0f;
  s->slider.cursor_size = nk_vec2(12.0f, 12.0f);
  s->slider.rounding    = 2.0f;

  set_button_colors(&s->slider.inc_button);
  set_button_colors(&s->slider.dec_button);

  /* Knob */
  s->knob.knob_normal = UI_C_CONTROL;
  s->knob.knob_hover  = UI_C_CONTROL_HOVER;
  s->knob.knob_active = UI_C_CONTROL_ACTIVE;

  /* Progress */
  s->progress.normal = UI_ITEM(UI_C_EDIT);
  s->progress.hover  = UI_ITEM(UI_C_EDIT_HOVER);
  s->progress.active = UI_ITEM(UI_C_EDIT_ACTIVE);

  s->progress.padding         = nk_vec2(2.0f, 2.0f);
  s->progress.border          = 1.0f;
  s->progress.border_color    = UI_C_BORDER;
  s->progress.rounding        = 3.0f;
  s->progress.cursor_rounding = 2.0f;

  /* Scrollbars */
  s->scrollh.normal = UI_ITEM(UI_C_SCROLLBAR);
  s->scrollh.hover  = UI_ITEM(UI_C_SCROLLBAR_HOVER);
  s->scrollh.active = UI_ITEM(UI_C_SCROLLBAR_ACTIVE);

  s->scrollh.cursor_normal = UI_ITEM(UI_C_SCROLLBAR_CURSOR);
  s->scrollh.cursor_hover  = UI_ITEM(UI_C_SCROLLBAR_CURSOR_HOVER);
  s->scrollh.cursor_active = UI_ITEM(UI_C_ACCENT);

  s->scrollh.padding         = nk_vec2(1.0f, 1.0f);
  s->scrollh.rounding        = 3.0f;
  s->scrollh.rounding_cursor = 3.0f;
  s->scrollh.cursor_min_size = 16.0f;

  set_button_colors(&s->scrollh.inc_button);
  set_button_colors(&s->scrollh.dec_button);

  s->scrollv = s->scrollh;

  /* Edit */
  s->edit.normal = UI_ITEM(UI_C_EDIT);
  s->edit.hover  = UI_ITEM(UI_C_EDIT_HOVER);
  s->edit.active = UI_ITEM(UI_C_EDIT_ACTIVE);

  s->edit.selected_normal      = UI_C_SELECT_ACTIVE;
  s->edit.selected_hover       = UI_C_SELECT_ACTIVE;
  s->edit.selected_text_normal = UI_C_TEXT;
  s->edit.selected_text_hover  = UI_C_TEXT;

  s->edit.border_color   = UI_C_BORDER;
  s->edit.border         = 1.0f;
  s->edit.rounding       = 3.0f;
  s->edit.cursor_size    = 1.0f;
  s->edit.scrollbar_size = s->window.scrollbar_size;
  s->edit.scrollbar      = s->scrollv;

  /* Properties */
  s->property.normal = UI_ITEM(UI_C_CONTROL);
  s->property.hover  = UI_ITEM(UI_C_CONTROL_HOVER);
  s->property.active = UI_ITEM(UI_C_CONTROL_ACTIVE);

  s->property.rounding = 3.0f;

  set_button_colors(&s->property.inc_button);
  set_button_colors(&s->property.dec_button);

  s->property.inc_button.normal = nk_style_item_hide();
  s->property.dec_button.normal = nk_style_item_hide();

  s->property.edit.normal = UI_ITEM(UI_C_CONTROL);
  s->property.edit.hover  = UI_ITEM(UI_C_CONTROL_HOVER);
  s->property.edit.active = UI_ITEM(UI_C_EDIT_ACTIVE);

  s->property.edit.selected_normal = UI_C_SELECT_ACTIVE;
  s->property.edit.selected_hover  = UI_C_SELECT_ACTIVE;
  s->property.edit.scrollbar       = s->scrollv;
  s->property.edit.scrollbar_size  = s->window.scrollbar_size;

  /* Combos */
  s->combo.normal = UI_ITEM(UI_C_CONTROL);
  s->combo.hover  = UI_ITEM(UI_C_CONTROL_HOVER);
  s->combo.active = UI_ITEM(UI_C_CONTROL_ACTIVE);

  s->combo.rounding = 3.0f;

  set_button_colors(&s->combo.button);

  s->combo.button.normal = nk_style_item_hide();
  s->combo.button.hover  = nk_style_item_hide();
  s->combo.button.active = nk_style_item_hide();

  /* Tabs / trees */
  s->tab.indent       = 12.0f;
  s->tab.rounding     = 3.0f;
  s->tab.border       = 0.0f;
  s->tab.border_color = UI_C_BORDER_SOFT;

  s->tab.tab_minimize_button.normal = nk_style_item_hide();
  s->tab.tab_minimize_button.hover  = nk_style_item_hide();
  s->tab.tab_minimize_button.active = nk_style_item_hide();

  s->tab.tab_maximize_button = s->tab.tab_minimize_button;

  s->tab.node_minimize_button.normal = nk_style_item_hide();
  s->tab.node_minimize_button.hover  = nk_style_item_hide();
  s->tab.node_minimize_button.active = nk_style_item_hide();

  s->tab.node_maximize_button = s->tab.node_minimize_button;
}

static void
nk_clipboard_paste(nk_handle usr, struct nk_text_edit *edit)
{
  (void)usr;

  if (!OpenClipboard(NULL)) {
    return;
  }

  HANDLE h = GetClipboardData(CF_UNICODETEXT);
  if (h) {
    wchar_t *w = (wchar_t *)GlobalLock(h);
    if (w) {
      str16_t s16 = str16_from_wstr(w);
      if (!str16_is_empty(s16)) {
        temp_t tmp = temp_begin();
        {
          str_t s = str_from_str16(tmp.alloc, s16);
          nk_textedit_paste(edit, (const char *)s.data, (int)s.len);
        }
        temp_end(tmp);
      }
      GlobalUnlock(h);
    }
  }

  CloseClipboard();
}

static void
nk_clipboard_copy(nk_handle usr, const char *text, int len)
{
  (void)usr;

  if (!text || len <= 0) {
    return;
  }

  if (!OpenClipboard(NULL)) {
    return;
  }

  EmptyClipboard();

  if (len > 0) {
    temp_t tmp = temp_begin();
    {
      str_t   s   = str_make((uint8_t *)text, (uint64_t)len);
      str16_t s16 = str16_from_str(tmp.alloc, s);

      HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (SIZE_T)(s16.len + 1) * sizeof(s16.data[0]));
      if (mem) {
        wchar_t *w = (wchar_t *)GlobalLock(mem);
        if (w) {
          mem_copy(w, s16.data, s16.len * sizeof(s16.data[0]));
          w[s16.len] = L'\0';
          GlobalUnlock(mem);
          SetClipboardData(CF_UNICODETEXT, mem);
        } else {
          GlobalFree(mem);
        }
      }
    }
    temp_end(tmp);
  }

  CloseClipboard();
}

void
ui_manager_preinit(ui_manager_t *manager, mod_manager_t *mod_manager, allocator_t alloc)
{
  ASSERT(mod_manager != NULL);

  *manager = (ui_manager_t){
    .mod_manager              = mod_manager,
    .mouse_button_mask        = 0,
    .block_keyboard_when_open = true,
    .block_gamepad_when_open  = true,
    .vw                       = 0,
    .vh                       = 0,
  };

  ui_console_init(&manager->console, alloc);
}

static void
nav_on_open_by_key(ui_manager_t *manager, bool opened, bool gamepad_only)
{
  if (!opened || !manager->ctx || !manager->ctx->nav.enabled) {
    return;
  }

  if (gamepad_only && !manager->gamepad_input) {
    return;
  }

  manager->ctx->nav.active = nk_true;
}

static void
toggle_mod_manager(ui_manager_t *manager)
{
  ui_mod_manager_toggle(&manager->main);
  nav_on_open_by_key(manager, ui_mod_manager_is_open(&manager->main), false);
}

static void
toggle_console(ui_manager_t *manager)
{
  ui_console_toggle(&manager->console);

  /* with the keyboard the console types into its field instead */
  nav_on_open_by_key(manager, ui_console_is_open(&manager->console), true);
}

static void
on_toggle_mod_manager(void *user)
{
  toggle_mod_manager(user);
}

static void
on_toggle_console(void *user)
{
  toggle_console(user);
}

void
ui_manager_register_actions(ui_manager_t *manager, actions_t *registry)
{
  mod_manager_t *mod_manager = manager->mod_manager;

  actions_register(registry, STR_LIT("overdub.mod_manager"), STR_LIT("Mod manager"), STR_LIT("Overdub"), MOD_HANDLE_INVALID, &mod_manager->cfg.overlay_toggle,  on_toggle_mod_manager, manager);
  actions_register(registry, STR_LIT("overdub.console"),     STR_LIT("Console"),     STR_LIT("Overdub"), MOD_HANDLE_INVALID, &manager->console.cfg.toggle_bind, on_toggle_console,     manager);
}

void
ui_manager_init(ui_manager_t *manager, struct nk_context *ctx, struct nk_font *font, struct nk_font *font_mono, struct nk_font *font_italic, unsigned int vw, unsigned int vh)
{
  if (manager->inited || !ctx) {
    return;
  }

  ctx->clip.paste = nk_clipboard_paste;
  ctx->clip.copy  = nk_clipboard_copy;

  manager->ctx         = ctx;
  manager->inited      = true;
  manager->vw          = vw;
  manager->vh          = vh;
  manager->font_mono   = font_mono   ? &font_mono->handle   : &font->handle;
  manager->font_italic = font_italic ? &font_italic->handle : &font->handle;

  nk_style_set_font(ctx, &font->handle);
  ui_mod_manager_init(&manager->main, &manager->keybind_capture);
  set_style(manager, ctx);
}

void
ui_manager_shutdown(ui_manager_t *manager)
{
  manager->ctx         = NULL;
  manager->inited      = false;
  manager->input_begun = false;
  manager->font_mono   = NULL;
  manager->font_italic = NULL;
}

void
ui_manager_console_toggle(ui_manager_t *manager)
{
  ASSERT(manager != NULL);
  ui_console_toggle(&manager->console);
}

void
ui_manager_console_open(ui_manager_t *manager)
{
  ASSERT(manager != NULL);
  ui_console_open(&manager->console);
}

void
ui_manager_console_close(ui_manager_t *manager)
{
  ASSERT(manager != NULL);
  ui_console_close(&manager->console);
}

bool
ui_manager_console_is_open(ui_manager_t *manager)
{
  ASSERT(manager != NULL);
  return ui_console_is_open(&manager->console);
}

void
ui_manager_main_toggle(ui_manager_t *manager)
{
  ASSERT(manager != NULL);
  ui_mod_manager_toggle(&manager->main);
}

void
ui_manager_main_open(ui_manager_t *manager)
{
  ASSERT(manager != NULL);
  ui_mod_manager_open(&manager->main);
}

void
ui_manager_main_close(ui_manager_t *manager)
{
  ASSERT(manager != NULL);
  ui_mod_manager_close(&manager->main);
}

bool
ui_manager_main_is_open(ui_manager_t *manager)
{
  ASSERT(manager != NULL);
  return ui_mod_manager_is_open(&manager->main);
}

bool
ui_manager_keybind_capture_is_open(ui_manager_t *manager)
{
  ASSERT(manager != NULL);
  return ui_keybind_capture_is_open(&manager->keybind_capture);
}

bool
ui_manager_keybind_capture_is_capturing(ui_manager_t *manager)
{
  ASSERT(manager != NULL);
  return ui_keybind_capture_is_capturing(&manager->keybind_capture);
}

static bool
is_any_window(struct nk_context *ctx, uint32_t inc_flags, uint32_t exc_flags)
{
  if (!ctx) {
    return false;
  }

  struct nk_window *win = ctx->begin;
  while (win) {
    bool result = false;
    if (inc_flags && exc_flags) {
      result = (win->flags & inc_flags) && !(win->flags & exc_flags);
    } else if (inc_flags) {
      result = (win->flags & inc_flags);
    } else if (exc_flags) {
      result = !(win->flags & exc_flags);
    }

    if (result) {
      return true;
    }

    win = win->next;
  }

  return false;
}

static bool
is_any_interactive_window_hovered(struct nk_context *ctx)
{
  ASSERT(ctx != NULL);

  struct nk_window *win = ctx->begin;
  while (win) {
    if (!(win->flags & (NK_WINDOW_HIDDEN | NK_WINDOW_CLOSED | (enum nk_window_flags)NK_WINDOW_NO_INPUT))) {
      struct nk_rect bounds = win->bounds;
      if (win->flags & NK_WINDOW_MINIMIZED) {
        bounds.h = ctx->style.font_size + 2 * ctx->style.window.header.padding.y;
      }

      if (nk_input_is_mouse_hovering_rect(&ctx->input, bounds)) {
        return true;
      }
    }
    win = win->next;
  }
  return false;
}

static inline bool
is_any_window_open(struct nk_context *ctx)
{
  return is_any_window(ctx, 0, NK_WINDOW_CLOSED | NK_WINDOW_HIDDEN);
}

static inline bool
is_any_window_interactive(struct nk_context *ctx)
{
  /* not NK_WINDOW_ROM: nuklear sets it on every window but the top one */
  return is_any_window(ctx, 0, NK_WINDOW_CLOSED | NK_WINDOW_HIDDEN | NK_WINDOW_MINIMIZED | (enum nk_window_flags)NK_WINDOW_NO_INPUT);
}

static inline bool
window_captures_keyboard(struct nk_window *win)
{
  if (!win) {
    return false;
  }

  if (win->edit.active) {
    return true;
  }

  bool popup_active = win->popup.active && win->popup.win;
  if (!popup_active) {
    return false;
  }

  if (win->popup.type == NK_PANEL_COMBO) {
    return true;
  }

  return win->popup.win->edit.active;
}

static bool
is_any_keyboard_capture_active(struct nk_context *ctx)
{
  ASSERT(ctx != NULL);

  for (struct nk_window *win = ctx->begin; win; win = win->next) {
    if (!(win->flags & (NK_WINDOW_CLOSED | NK_WINDOW_HIDDEN | (enum nk_window_flags)NK_WINDOW_NO_INPUT)) &&
        window_captures_keyboard(win)) {
      return true;
    }
  }

  return false;
}

bool
ui_manager_should_show_cursor(ui_manager_t *manager)
{
  return is_any_window_open(manager->ctx);
}

static inline bool
ui_manager_should_feed_input(ui_manager_t *manager)
{
  return is_any_window_open(manager->ctx);
}

static uint32_t
input_key_to_mouse_button_bitflag(input_key_kind_t key)
{
  switch (key) {
  case INPUT_KEY_MOUSE_LEFT:
    return (1 << 0);
  case INPUT_KEY_MOUSE_RIGHT:
    return (1 << 1);
  case INPUT_KEY_MOUSE_MIDDLE:
    return (1 << 2);
  case INPUT_KEY_MOUSE_THUMB_1:
    return (1 << 3);
  case INPUT_KEY_MOUSE_THUMB_2:
    return (1 << 4);
  }
  return 0;
}

static bool
ui_manager_mouse_event_should_consume(ui_manager_t *manager, input_event_t *ev)
{
  struct nk_context *ctx          = manager->ctx;
  bool               hovering_ui  = is_any_interactive_window_hovered(ctx);
  uint32_t           mouse_button = input_key_to_mouse_button_bitflag(ev->key);

  switch (ev->kind) {
  case INPUT_EVENT_MOUSE_DOWN:
  case INPUT_EVENT_MOUSE_DBLCLICK: {
    if (hovering_ui && mouse_button != 0) {
      manager->mouse_button_mask |= mouse_button;
      return true;
    }

    return false;
  }

  case INPUT_EVENT_MOUSE_UP: {
    if (mouse_button != 0 && (manager->mouse_button_mask & mouse_button)) {
      manager->mouse_button_mask &= ~mouse_button;
      return true;
    }

    return false;
  }

  case INPUT_EVENT_MOUSE_MOVE: {
    return manager->mouse_button_mask != 0 || hovering_ui;
  }

  case INPUT_EVENT_MOUSE_WHEEL: {
    return hovering_ui;
  }
  }

  return false;
}

static bool
ui_manager_should_consume_input_pre(ui_manager_t *manager, input_event_t *ev)
{
  if (ui_keybind_capture_is_open(&manager->keybind_capture)) {
    return true;
  }

  if (input_event_is_keyboard(ev) && is_any_keyboard_capture_active(manager->ctx)) {
    return true;
  }

  if (ev->kind == INPUT_EVENT_MOUSE_UP) {
    uint32_t mouse_button = input_key_to_mouse_button_bitflag(ev->key);
    if (mouse_button != 0 && (manager->mouse_button_mask & mouse_button)) {
      manager->mouse_button_mask &= ~mouse_button;
      return true;
    }
  }

  if (is_any_window_open(manager->ctx)) {
    if (input_event_is_mouse(ev)) {
      return ui_manager_mouse_event_should_consume(manager, ev);
    }
  }

  return false;
}

static bool
ui_manager_should_consume_input_post(ui_manager_t *manager, input_event_t *ev)
{
  if (is_any_window_interactive(manager->ctx)) {
    if (input_event_is_gamepad(ev)) {
      /* the character still moves */
      if (ev->key == INPUT_KEY_GAMEPAD_LEFT_X || ev->key == INPUT_KEY_GAMEPAD_LEFT_Y) {
        return ui_manager_wants_left_stick(manager);
      }

      if (ev->key == INPUT_KEY_GAMEPAD_L3) {
        return false;
      }

      return manager->block_gamepad_when_open;
    }

    if (input_event_is_keyboard(ev)) {
      return manager->block_keyboard_when_open;
    }
  }

  return false;
}

bool
ui_manager_wants_left_stick(const ui_manager_t *manager)
{
  if (!manager || !manager->inited || !manager->ctx) {
    return false;
  }
  return is_any_window_interactive(manager->ctx) && nk_nav_wants_analog(manager->ctx);
}

/* [KEYBOARD]:
 * - arrows:    move (Ctrl: scroll, Alt: window, Ctrl+Shift: move, Alt+Shift: resize)
 * - Enter:     accept
 * - Escape:    cancel
 * - Tab:       focus
 * - Alt+M:     maximize
 * - Alt+W:     window menu
 *
 * [GAMEPAD]:
 * - D-Pad:       move
 * - A:           accept
 * - B:           cancel
 * - X:           menu
 * - Y:           keyboard
 * - LB/RB:       previous/next window/symbol
 * - LT/RT:       previous/next word
 * - right stick: scroll
 * - start:       window menu
 */
static void
feed_nav(ui_manager_t *manager, struct nk_context *ctx, input_event_t *ev)
{
  if (ev->kind == INPUT_EVENT_ANALOG) {
    if (ev->key == INPUT_KEY_GAMEPAD_RIGHT_X || ev->key == INPUT_KEY_GAMEPAD_RIGHT_Y) {
      float *axis = ev->key == INPUT_KEY_GAMEPAD_RIGHT_X ? &manager->right_x : &manager->right_y;
      float  was  = *axis;
      *axis       = ev->analog_value;

      if (NK_ABS(*axis) > 0.5f || NK_ABS(was) > 0.35f) {
        bool on = NK_ABS(*axis) > 0.35f;

        if (ev->key == INPUT_KEY_GAMEPAD_RIGHT_X) {
          nk_input_key(ctx, NK_KEY_NAV_SCROLL_LEFT,  on && *axis < 0);
          nk_input_key(ctx, NK_KEY_NAV_SCROLL_RIGHT, on && *axis > 0);
        } else {
          nk_input_key(ctx, NK_KEY_NAV_SCROLL_UP,   on && *axis > 0);
          nk_input_key(ctx, NK_KEY_NAV_SCROLL_DOWN, on && *axis < 0);
        }

        manager->gamepad_input = true;
      }
    }
    return;
  }

  /* the stick directions the engine also sends as buttons have no key: they are not the keyboard */
  if ((ev->kind != INPUT_EVENT_KEY_DOWN && ev->kind != INPUT_EVENT_KEY_UP) || ev->key == INPUT_KEY_NONE) {
    return;
  }

  int down = ev->kind == INPUT_EVENT_KEY_DOWN;

  /* nuklear repeats held keys itself */
  if (down && (ev->is_repeat || manager->nav_down[ev->key])) {
    return;
  }

  manager->nav_down[ev->key] = down;

  bool ctrl  = (ev->modifiers & INPUT_MOD_CTRL)  != 0;
  bool shift = (ev->modifiers & INPUT_MOD_SHIFT) != 0;
  bool alt   = (ev->modifiers & INPUT_MOD_ALT)   != 0;

  if (down) {
    manager->gamepad_input = input_key_is_gamepad(ev->key);
  }

  switch (ev->key) {
    case INPUT_KEY_UP:
    case INPUT_KEY_DOWN:
    case INPUT_KEY_LEFT:
    case INPUT_KEY_RIGHT: {
      int dir = ev->key == INPUT_KEY_UP ? 0 : ev->key == INPUT_KEY_DOWN ? 1 : ev->key == INPUT_KEY_LEFT ? 2 : 3;

      nk_input_key(ctx, (enum nk_keys)(NK_KEY_NAV_UP        + dir), down && ((!ctrl && !alt) || (alt && shift) || (ctrl && shift && !alt)));
      nk_input_key(ctx, (enum nk_keys)(NK_KEY_NAV_SCROLL_UP + dir), down && ctrl && !alt && !shift);
      nk_input_key(ctx, (enum nk_keys)(NK_KEY_NAV_WINDOW_UP + dir), down && alt && !shift);
      // nk_input_key(ctx, NK_KEY_NAV_WINDOW_SIZE, down && alt  && shift);
      // nk_input_key(ctx, NK_KEY_NAV_WINDOW_MOVE, down && ctrl && shift && !alt);
      break;
    }

    case INPUT_KEY_ENTER: {
      nk_input_key(ctx, NK_KEY_NAV_ACTIVATE, down);
      break;
    }

    case INPUT_KEY_ESCAPE: {
      nk_input_key(ctx, NK_KEY_NAV_CANCEL, down);
      break;
    }

    case INPUT_KEY_TAB: {
      nk_input_key(ctx, NK_KEY_FOCUS_NEXT, down && !shift && !ctrl && !alt);
      nk_input_key(ctx, NK_KEY_FOCUS_PREV, down && shift && !ctrl && !alt);
      break;
    }

    // case INPUT_KEY_M: {
    //   nk_input_key(ctx, NK_KEY_NAV_WINDOW_MAXIMIZE, down && alt);
    //   break;
    // }

    case INPUT_KEY_W: {
      nk_input_key(ctx, NK_KEY_NAV_WINDOW_MENU, down && alt);
      break;
    }

    case INPUT_KEY_GAMEPAD_DPAD_UP: {
      nk_input_key(ctx, NK_KEY_NAV_UP, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_DPAD_DOWN: {
      nk_input_key(ctx, NK_KEY_NAV_DOWN, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_DPAD_LEFT: {
      nk_input_key(ctx, NK_KEY_NAV_LEFT, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_DPAD_RIGHT: {
      nk_input_key(ctx, NK_KEY_NAV_RIGHT, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_FACE_BOTTOM: {
      nk_input_key(ctx, NK_KEY_NAV_ACTIVATE, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_FACE_RIGHT: {
      nk_input_key(ctx, NK_KEY_NAV_CANCEL, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_FACE_LEFT: {
      nk_input_key(ctx, NK_KEY_NAV_MENU, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_FACE_TOP: {
      nk_input_key(ctx, NK_KEY_NAV_KEYBOARD, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_LB: {
      nk_input_key(ctx, NK_KEY_NAV_WINDOW_PREV, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_RB: {
      nk_input_key(ctx, NK_KEY_NAV_WINDOW_NEXT, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_LT: {
      nk_input_key(ctx, NK_KEY_NAV_WORD_PREV, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_RT: {
      nk_input_key(ctx, NK_KEY_NAV_WORD_NEXT, down);
      break;
    }

    case INPUT_KEY_GAMEPAD_SPECIAL_RIGHT: {
      nk_input_key(ctx, NK_KEY_NAV_WINDOW_MENU, down);
      break;
    }

    default: {
      break;
    }
  }
}

static void
release_keys(struct nk_context *ctx)
{
  for (int k = NK_KEY_NONE + 1; k < NK_KEY_MAX; ++k) {
    ctx->input.keyboard.keys[k].down = nk_false;
  }
}

static void
feed_input(ui_manager_t *manager, input_event_t *ev)
{
  ASSERT(manager != NULL);
  ASSERT(manager->ctx != NULL);

  struct nk_context *ctx = manager->ctx;

  int x = (int)ev->client_x;
  int y = (int)ev->client_y;

  switch (ev->kind) {
  case INPUT_EVENT_MOUSE_DOWN: {
    if (ev->key == INPUT_KEY_MOUSE_LEFT) {
      nk_input_button(ctx, NK_BUTTON_LEFT, x, y, 1);
    } else if (ev->key == INPUT_KEY_MOUSE_RIGHT) {
      nk_input_button(ctx, NK_BUTTON_RIGHT, x, y, 1);
    } else if (ev->key == INPUT_KEY_MOUSE_MIDDLE) {
      nk_input_button(ctx, NK_BUTTON_MIDDLE, x, y, 1);
    }
    break;
  }

  case INPUT_EVENT_MOUSE_UP: {
    if (ev->key == INPUT_KEY_MOUSE_LEFT) {
      nk_input_button(ctx, NK_BUTTON_LEFT, x, y, 0);
      nk_input_button(ctx, NK_BUTTON_DOUBLE, x, y, 0);
    } else if (ev->key == INPUT_KEY_MOUSE_RIGHT) {
      nk_input_button(ctx, NK_BUTTON_RIGHT, x, y, 0);
    } else if (ev->key == INPUT_KEY_MOUSE_MIDDLE) {
      nk_input_button(ctx, NK_BUTTON_MIDDLE, x, y, 0);
    }
    break;
  }

  case INPUT_EVENT_MOUSE_DBLCLICK: {
    if (ev->key == INPUT_KEY_MOUSE_LEFT) {
      nk_input_button(ctx, NK_BUTTON_DOUBLE, x, y, 1);
      nk_input_button(ctx, NK_BUTTON_LEFT, x, y, 1);
    } else if (ev->key == INPUT_KEY_MOUSE_RIGHT) {
      nk_input_button(ctx, NK_BUTTON_RIGHT, x, y, 1);
    } else if (ev->key == INPUT_KEY_MOUSE_MIDDLE) {
      nk_input_button(ctx, NK_BUTTON_MIDDLE, x, y, 1);
    }
    break;
  }

  case INPUT_EVENT_MOUSE_WHEEL: {
    nk_input_scroll(ctx, nk_vec2(0, ev->wheel_delta));
    break;
  }

  case INPUT_EVENT_MOUSE_MOVE: {
    /* the engine also reports moves that did not move; they would end navigation */
    if (!manager->mouse_seen || x != manager->mouse_x || y != manager->mouse_y) {
      manager->mouse_seen = true;
      manager->mouse_x    = x;
      manager->mouse_y    = y;
      nk_input_motion(ctx, x, y);
    }
    break;
  }

  case INPUT_EVENT_KEY_CHAR: {
    if (ev->character >= 32 && ev->character < 0x10FFFF) {
      nk_input_unicode(ctx, (nk_rune)ev->character);
    }
    break;
  }

  case INPUT_EVENT_KEY_DOWN:
  case INPUT_EVENT_KEY_UP: {
    int down = (ev->kind == INPUT_EVENT_KEY_DOWN) ? 1 : 0;

    nk_input_key(ctx, NK_KEY_SHIFT, (ev->modifiers & INPUT_MOD_SHIFT) != 0);
    nk_input_key(ctx, NK_KEY_CTRL,  (ev->modifiers & INPUT_MOD_CTRL) != 0);

    switch (ev->key) {
    case INPUT_KEY_BACKSPACE: {
      if (ev->modifiers & INPUT_MOD_CTRL) {
        nk_input_key(ctx, NK_KEY_TEXT_WORD_DELETE_LEFT, down);
      } else {
        nk_input_key(ctx, NK_KEY_BACKSPACE, down);
      }
      break;
    }

    case INPUT_KEY_DELETE: {
      if (ev->modifiers & INPUT_MOD_CTRL) {
        nk_input_key(ctx, NK_KEY_TEXT_WORD_DELETE_RIGHT, down);
      } else {
        nk_input_key(ctx, NK_KEY_DEL, down);
      }
      break;
    }

    case INPUT_KEY_ENTER:
      nk_input_key(ctx, NK_KEY_ENTER, down);
      break;
    case INPUT_KEY_TAB:
      nk_input_key(ctx, NK_KEY_TAB, down);
      break;
    case INPUT_KEY_UP:
      nk_input_key(ctx, NK_KEY_UP, down);
      break;
    case INPUT_KEY_DOWN:
      nk_input_key(ctx, NK_KEY_DOWN, down);
      break;
    case INPUT_KEY_PAGE_UP:
      nk_input_key(ctx, NK_KEY_SCROLL_UP, down);
      break;
    case INPUT_KEY_PAGE_DOWN:
      nk_input_key(ctx, NK_KEY_SCROLL_DOWN, down);
      break;

    case INPUT_KEY_LEFT: {
      if (ev->modifiers & INPUT_MOD_CTRL) {
        nk_input_key(ctx, NK_KEY_TEXT_WORD_LEFT, down);
      } else {
        nk_input_key(ctx, NK_KEY_LEFT, down);
      }
      break;
    }

    case INPUT_KEY_RIGHT: {
      if (ev->modifiers & INPUT_MOD_CTRL) {
        nk_input_key(ctx, NK_KEY_TEXT_WORD_RIGHT, down);
      } else {
        nk_input_key(ctx, NK_KEY_RIGHT, down);
      }
      break;
    }

    case INPUT_KEY_HOME: {
      nk_input_key(ctx, NK_KEY_TEXT_START, down);
      nk_input_key(ctx, NK_KEY_TEXT_LINE_START, down);
      nk_input_key(ctx, NK_KEY_SCROLL_START, down);
      break;
    }

    case INPUT_KEY_END: {
      nk_input_key(ctx, NK_KEY_TEXT_END, down);
      nk_input_key(ctx, NK_KEY_TEXT_LINE_END, down);
      nk_input_key(ctx, NK_KEY_SCROLL_END, down);
      break;
    }

    default:
      break;
    }

    if (ev->modifiers & INPUT_MOD_CTRL) {
      switch (ev->key) {
      case INPUT_KEY_A:
        nk_input_key(ctx, NK_KEY_TEXT_SELECT_ALL, down);
        break;
      case INPUT_KEY_C:
        nk_input_key(ctx, NK_KEY_COPY, down);
        break;
      case INPUT_KEY_V:
        nk_input_key(ctx, NK_KEY_PASTE, down);
        break;
      case INPUT_KEY_X:
        nk_input_key(ctx, NK_KEY_CUT, down);
        break;
      case INPUT_KEY_Z:
        nk_input_key(ctx, NK_KEY_TEXT_UNDO, down);
        break;
      case INPUT_KEY_Y:
        nk_input_key(ctx, NK_KEY_TEXT_REDO, down);
        break;
      }
    }
    break;
  }

  default:
    break;
  }
}

static struct nk_vec2
ui_nav_stick(float x, float y)
{
  const float deadzone = 0.20f;

  float magnitude = sqrtf(x * x + y * y);
  if (magnitude <= deadzone) {
    return nk_vec2(0, 0);
  }

  float strength = NK_CLAMP(0.0f, (magnitude - deadzone) / (1.0f - deadzone), 1.0f);

  strength *= strength;

  return nk_vec2(x / magnitude * strength, y / magnitude * strength);
}

void
ui_manager_note_input_device(ui_manager_t *manager, input_event_t *ev)
{
  switch (ev->kind) {
    case INPUT_EVENT_MOUSE_MOVE: {
      /* the engine also reports moves that did not move */
      float dx = (float)ev->client_x - manager->device_mouse_x;
      float dy = (float)ev->client_y - manager->device_mouse_y;

      if (dx * dx + dy * dy >= 9.0f) {
        manager->device_mouse_x = (float)ev->client_x;
        manager->device_mouse_y = (float)ev->client_y;
        manager->gamepad_input  = false;
      }
      break;
    }

    case INPUT_EVENT_MOUSE_DOWN:
    case INPUT_EVENT_MOUSE_DBLCLICK:
    case INPUT_EVENT_MOUSE_WHEEL: {
      manager->gamepad_input = false;
      break;
    }

    case INPUT_EVENT_KEY_DOWN: {
      /* not the stick directions the engine also sends as buttons, which have no key here */
      if (ev->key != INPUT_KEY_NONE) {
        manager->gamepad_input = input_key_is_gamepad(ev->key);
      }
      break;
    }

    case INPUT_EVENT_ANALOG: {
      if (ev->key == INPUT_KEY_GAMEPAD_LEFT_X) {
        manager->left_x = ev->analog_value;
      } else if (ev->key == INPUT_KEY_GAMEPAD_LEFT_Y) {
        manager->left_y = ev->analog_value;
      }

      /* sticks and triggers at rest still report small values */
      if (input_key_is_gamepad(ev->key) && NK_ABS(ev->analog_value) > 0.5f) {
        manager->gamepad_input = true;
      }

      break;
    }

    case INPUT_EVENT_APP_ACTIVATION: {
      if (!ev->app_activated) {
        manager->left_x  = 0.0f;
        manager->left_y  = 0.0f;
        manager->right_x = 0.0f;
        manager->right_y = 0.0f;

        manager->mouse_button_mask = 0;

        if (manager->ctx) {
          nk_input_cancel_pointer(manager->ctx);

          manager->ctx->nav.window_mode = NK_NAV_WINDOW_MODE_NONE;
          manager->ctx->nav.mode_window = 0;
          manager->ctx->nav.captured    = nk_false;

          release_keys(manager->ctx);

          mem_zero(manager->nav_down, sizeof(manager->nav_down));
        }
      }

      break;
    }

    default: {
      break;
    }
  }
}

bool
ui_manager_on_input_event_pre(ui_manager_t *manager, uint64_t frame_counter, input_event_t *ev)
{
  if (!manager->inited || !manager->ctx || !ev) {
    return false;
  }

  if (ui_keybind_capture_input(&manager->keybind_capture, ev)) {
    return true;
  }

  bool capture_open = ui_keybind_capture_is_capturing(&manager->keybind_capture);
  if (!capture_open && keybind_activated_by_event(manager->mod_manager->cfg.overlay_toggle, ev)) {
    if (keybind_is_pressed(manager->mod_manager->cfg.overlay_toggle)) {
      toggle_mod_manager(manager);
    }
    return true;
  }

  if (!capture_open && keybind_activated_by_event(manager->console.cfg.toggle_bind, ev)) {
    if (keybind_is_pressed(manager->console.cfg.toggle_bind)) {
      toggle_console(manager);
    }
    return true;
  }

  bool consume = ui_manager_should_consume_input_pre(manager, ev);

  if (ui_manager_should_feed_input(manager)) {
    if (manager->input_frame != frame_counter) {
      nk_input_begin(manager->ctx);
      manager->input_begun = true;
      manager->input_frame = frame_counter;
    }

    feed_input(manager, ev);

    /* the mods will not see it (a field is being edited): Escape must still leave the field */
    if (consume) {
      feed_nav(manager, manager->ctx, ev);
    }
  }

  return consume;
}

void
ui_manager_on_input_event_nav(ui_manager_t *manager, input_event_t *ev)
{
  if (manager->inited && manager->ctx && ev && ui_manager_should_feed_input(manager) && manager->input_begun) {
    feed_nav(manager, manager->ctx, ev);
  }
}

bool
ui_manager_on_input_event_post(ui_manager_t *manager, input_event_t *ev)
{
  if (!manager->inited || !manager->ctx || !ev) {
    return false;
  }

  return ui_manager_should_consume_input_post(manager, ev);
}

void
ui_manager_on_frame_begin(ui_manager_t *manager, uint64_t frame_counter, float delta)
{
  ui_console_on_frame_begin(&manager->console, frame_counter);

  if (!manager->inited || !manager->ctx) {
    return;
  }

  manager->ctx->delta_time_seconds = NK_CLAMP(0.0f, delta, 0.1f);

  bool fed = ui_manager_should_feed_input(manager);

  if (manager->input_fed && !fed) {
    release_keys(manager->ctx);

    nk_input_cancel_pointer(manager->ctx);

    mem_zero(manager->nav_down, sizeof(manager->nav_down));

    manager->right_x = manager->right_y = 0.0f;

    manager->ctx->nav.window_mode = NK_NAV_WINDOW_MODE_NONE;
    manager->ctx->nav.mode_window = 0;
    manager->ctx->nav.captured    = nk_false;
  }

  manager->input_fed = fed;

  if (!manager->input_begun) {
    nk_input_begin(manager->ctx);
    manager->input_begun = true;
    manager->input_frame = frame_counter;
  }

  if (fed && nk_nav_wants_analog(manager->ctx)) {
    struct nk_vec2 stick = ui_nav_stick(manager->left_x, -manager->left_y);
    nk_input_nav_analog(manager->ctx, stick.x, stick.y);
  }

  nk_input_end(manager->ctx);
  manager->input_begun = false;
}

void
ui_manager_on_frame_end(ui_manager_t *manager, unsigned int vw, unsigned int vh)
{
  struct nk_context *ctx = manager->ctx;
  if (!manager->inited || !ctx) {
    return;
  }

  manager->vw = vw;
  manager->vh = vh;

  nk_window_set_maximize_bounds(ctx, nk_rect(0.0f, 0.0f, (float)vw, (float)vh));

  ui_mod_manager_draw(&manager->main, ctx, manager->mod_manager, vw, vh, manager->gamepad_input);

  bool main_open = ui_mod_manager_is_open(&manager->main);
  if (manager->main_was_open && !main_open) {
    ui_keybind_capture_cancel(&manager->keybind_capture);
  }
  manager->main_was_open = main_open;

  ui_keybind_capture_draw(&manager->keybind_capture, ctx, vw, vh);

  manager->console.gamepad_input = manager->gamepad_input;

  nk_bool pushed_font = nk_false;
  if (manager->font_mono) {
    pushed_font = nk_style_push_font(ctx, manager->font_mono);
  }

  static bool font_checked = false;
  if (pushed_font && !font_checked) {
    font_checked = true;

    const struct nk_user_font *font = ctx->style.font;
    float size = ctx->style.font_size;

    float i_width = nk_text_width(ctx, font, size, "iiii", 4);
    float w_width = nk_text_width(ctx, font, size, "WWWW", 4);

    LOG_DEBUG("Console font: %p", (void *)font);
    LOG_DEBUG("Console font widths: iiii=%.3f, WWWW=%.3f", i_width, w_width);
  }

  ui_console_draw(&manager->console, ctx, manager->mod_manager, vw, vh);

  if (pushed_font) {
    nk_style_pop_font(ctx);
  }

  nk_file_pickers_draw(ctx, manager->gamepad_input);

  if (nk_nav_text_requested(ctx, NULL) && manager->gamepad_input) {
    nk_osk_open(ctx);
  }

  if (nk_input_is_key_pressed(&ctx->input, NK_KEY_NAV_KEYBOARD)) {
    if (nk_osk_is_open(ctx)) {
      nk_osk_close(ctx);
    } else {
      nk_osk_open(ctx);
    }
  }

  nk_osk(ctx, nk_osk_place(ctx, nk_rect(0.0f, 0.0f, (float)vw, (float)vh), 640.0f, 280.0f));
}

bool
input_is_gamepad_active(void)
{
  return globals.ui_manager.gamepad_input;
}
