#ifndef UI_KEYBIND_CAPTURE_H
#define UI_KEYBIND_CAPTURE_H

#include "overdub/input.h"
#include "overdub/types.h"

#include "vendor_nuklear.h"

typedef struct ui_keybind_capture_s ui_keybind_capture_t;
struct ui_keybind_capture_s {
  bool     active;    // the dialog is open
  bool     gamepad;   // sets the gamepad part, otherwise the keyboard one
  bool     capturing;
  bool     combo_active;
  uint64_t owner;

  keybind_t  original;
  keybind_t  pending;   // the part being set
  keybind_t  pad_order; // in the order pressed: the first one leads
  keybind_t *target;

  bool      result_ready;
  bool      result_accepted;
  uint64_t  result_hash;
  keybind_t result;
};

bool
ui_keybind_capture_is_open(ui_keybind_capture_t *cap);
bool
ui_keybind_capture_is_capturing(ui_keybind_capture_t *cap);
void
ui_keybind_capture_cancel(ui_keybind_capture_t *cap);
bool
ui_keybind_capture_input(ui_keybind_capture_t *cap, input_event_t *ev);
bool
ui_keybind_capture(ui_keybind_capture_t *cap, struct nk_context *ctx, str_t name, keybind_t *bind);
void
ui_keybind_capture_draw(ui_keybind_capture_t *cap,
                        struct nk_context    *ctx,
                        unsigned int          viewport_width,
                        unsigned int          viewport_height);

#endif /* UI_KEYBIND_CAPTURE_H */

