#ifndef INPUT_INTERNAL_H
#define INPUT_INTERNAL_H

#include "overdub/types.h"
#include "overdub/input.h"

typedef struct input_key_state_s input_key_state_t;
struct input_key_state_s {
  bool down;
  bool pressed;
  bool released;
};

typedef enum {
  INPUT_STICK_OWNER_GAME = 0,
  INPUT_STICK_OWNER_UI,
  INPUT_STICK_OWNER_WAIT_NEUTRAL,
} input_stick_owner_t;

input_stick_owner_t
input_stick_owner_update(input_stick_owner_t owner, bool ui_requested, float x, float y);

void
input_key_map_init(void);

void
input_key_lost_focus(void);
void
input_key_clear_transient_state(void);

input_event_t
input_event_from_key_event(input_event_kind_t kind, fkey_event_t *e);
input_event_t
input_event_from_character_event(fcharacter_event_t *e);
input_event_t
input_event_from_pointer_event(input_event_kind_t kind, fpointer_event_t *e);
input_event_t
input_event_from_analog_event(fanalog_input_event_t *e);
input_event_t
input_event_from_app_activation_event(bool app_activated);

void
input_inject(input_event_t *ev);

#endif /* INPUT_INTERNAL_H */

