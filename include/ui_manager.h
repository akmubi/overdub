#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "overdub/input.h"

#include "actions.h"
#include "mod_manager.h"
#include "ui_console.h"
#include "ui_keybind_capture.h"
#include "ui_mod_manager.h"

#include "vendor_nuklear.h"

typedef struct ui_manager_s ui_manager_t;
struct ui_manager_s {
  struct nk_context *ctx;

  bool inited;

  bool     input_begun;
  uint64_t input_frame;

  uint32_t mouse_button_mask;
  bool     mouse_seen;
  int      mouse_x;
  int      mouse_y;
  bool     block_keyboard_when_open;
  bool     block_gamepad_when_open;

  bool  gamepad_input; // last input was from a gamepad
  float device_mouse_x;
  float device_mouse_y;
  bool  input_fed;
  bool  main_was_open;
  bool  nav_down[INPUT_KEY_MAX];
  float right_x;
  float right_y;
  float left_x;
  float left_y;

  unsigned int vw;
  unsigned int vh;

  ui_keybind_capture_t       keybind_capture;
  ui_console_t               console;
  ui_mod_manager_t           main; // NOTE: did't come up with a better name
  mod_manager_t             *mod_manager;
  const struct nk_user_font *font_mono;
  const struct nk_user_font *font_italic;
};

void
ui_manager_preinit(ui_manager_t *manager, mod_manager_t *mod_manager, allocator_t alloc);
void
ui_manager_register_actions(ui_manager_t *manager, actions_t *registry);
void
ui_manager_init(ui_manager_t *manager, struct nk_context *ctx, struct nk_font *font, struct nk_font *font_mono, struct nk_font *font_italic, unsigned int vw, unsigned int vh);
void
ui_manager_shutdown(ui_manager_t *manager);

void
ui_manager_console_toggle(ui_manager_t *manager);
void
ui_manager_console_open(ui_manager_t *manager);
void
ui_manager_console_close(ui_manager_t *manager);
bool
ui_manager_console_is_open(ui_manager_t *manager);

void
ui_manager_main_toggle(ui_manager_t *manager);
void
ui_manager_main_open(ui_manager_t *manager);
void
ui_manager_main_close(ui_manager_t *manager);
bool
ui_manager_main_is_open(ui_manager_t *manager);

bool
ui_manager_keybind_capture_is_open(ui_manager_t *manager);
bool
ui_manager_keybind_capture_is_capturing(ui_manager_t *manager);

void
ui_manager_note_input_device(ui_manager_t *manager, input_event_t *ev);
bool
ui_manager_on_input_event_pre(ui_manager_t *manager, uint64_t frame_counter, input_event_t *ev);
/* after the mods, for the events none of them took */
void
ui_manager_on_input_event_nav(ui_manager_t *manager, input_event_t *ev);
bool
ui_manager_on_input_event_post(ui_manager_t *manager, input_event_t *ev);
void
ui_manager_on_frame_begin(ui_manager_t *manager, uint64_t frame_counter, float delta);
void
ui_manager_on_frame_end(ui_manager_t *manager, unsigned int viewport_width, unsigned int viewport_height);

bool
ui_manager_should_show_cursor(ui_manager_t *manager);
bool
ui_manager_wants_left_stick(const ui_manager_t *manager);

#endif /* UI_MANAGER_H */

