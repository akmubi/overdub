#ifndef UI_NUKLEAR_H
#define UI_NUKLEAR_H

#include "overdub/str.h"

#include "ui_keybind_capture.h"
#include "vendor_nuklear.h"

#define NK_GET_ID_STRING(CTX, STR) nk_get_id_string((CTX), ENSURE_STR_LIT(STR), sizeof(STR) - 1)

#if 0
#define UI_ITEM(C) nk_style_item_color(C)

/* Core surfaces */
#define UI_C_BG_WINDOW      nk_rgba( 18,  16,  15, 170)
#define UI_C_BG_PANEL       nk_rgba( 29,  25,  23, 245)
#define UI_C_BG_PANEL_ALT   nk_rgba( 38,  31,  27, 245)
#define UI_C_BG_HOVER       nk_rgba( 51,  39,  32, 250)
#define UI_C_BG_ACTIVE      nk_rgba( 64,  45,  34, 255)

/* Header */
#define UI_C_HEADER         nk_rgba( 82,  43,  34, 255)
#define UI_C_HEADER_HOVER   nk_rgba(101,  50,  37, 255)
#define UI_C_HEADER_ACTIVE  nk_rgba(124,  59,  40, 255)

/* Borders */
#define UI_C_BORDER         nk_rgba( 91,  71,  56, 220)
#define UI_C_BORDER_SOFT    nk_rgba( 69,  55,  47, 170)
#define UI_C_BORDER_FOCUS   nk_rgba(190, 118,  52, 245)

/* Text */
#define UI_C_TEXT           nk_rgba(239, 230, 214, 255)
#define UI_C_TEXT_MUTED     nk_rgba(191, 171, 149, 255)
#define UI_C_TEXT_DIM       nk_rgba(144, 127, 110, 255)
#define UI_C_TEXT_DISABLED  nk_rgba(102,  91,  82, 255)

/* Generic controls */
#define UI_C_CONTROL        nk_rgba( 43,  35,  31, 255)
#define UI_C_CONTROL_HOVER  nk_rgba( 57,  43,  36, 255)
#define UI_C_CONTROL_ACTIVE nk_rgba( 72,  50,  39, 255)

/* Main accent */
#define UI_C_ACCENT         nk_rgba(160,  68,  45, 255)
#define UI_C_ACCENT_HOVER   nk_rgba(191,  84,  52, 255)
#define UI_C_ACCENT_ACTIVE  nk_rgba(218, 156,  62, 255)

/* Selection */
#define UI_C_SELECT         nk_rgba( 78,  50,  38, 230)
#define UI_C_SELECT_HOVER   nk_rgba(103,  62,  43, 240)
#define UI_C_SELECT_ACTIVE  nk_rgba(131,  74,  45, 248)

/* Inputs */
#define UI_C_EDIT           nk_rgba( 20,  18,  17, 255)
#define UI_C_EDIT_HOVER     nk_rgba( 27,  24,  22, 255)
#define UI_C_EDIT_ACTIVE    nk_rgba( 35,  30,  27, 255)

/* Extra colors */
#define UI_C_BLACK          nk_rgba( 12,  10,   9, 255)
//#define UI_C_GREEN          nk_rgba( 80, 200, 120, 255)
//#define UI_C_RED            nk_rgba( 220, 80,  80, 255)
//#define UI_C_RED_HOVER      nk_rgba(170,  52,  41, 255)
#define UI_C_ORANGE         nk_rgba(203,  91,  43, 255)
#define UI_C_GOLD           nk_rgba(218, 156,  62, 255)
#define UI_C_GOLD_HOVER     nk_rgba(235, 181,  82, 255)

#define UI_C_GREEN         nk_rgba( 80, 200, 120, 255)
#define UI_C_GREEN_HOVER   nk_rgba( 96, 216, 136, 255)
#define UI_C_GREEN_TEXT    nk_rgba( 18,  16,  15, 255)
#define UI_C_GREEN_BORDER  nk_rgba( 45, 145,  78, 255)

#define UI_C_RED           nk_rgba(220,  80,  80, 255)
#define UI_C_RED_HOVER     nk_rgba(236,  96,  94, 255)
#define UI_C_RED_TEXT      nk_rgba( 18,  16,  15, 255)
#define UI_C_RED_BORDER    nk_rgba(166,  48,  48, 255)

#define UI_C_SLIDER_BAR     nk_rgba(218, 156,  62, 255)

#define UI_C_TRANSPARENT    nk_rgba(  0,   0,   0,   0)
#endif

#define UI_ITEM(C) nk_style_item_color(C)

/* Core surfaces */
#define UI_C_BG_WINDOW      nk_rgba( 24,  26,  30, 240)
#define UI_C_BG_PANEL       nk_rgba( 32,  35,  40, 255)
#define UI_C_BG_PANEL_ALT   nk_rgba( 41,  45,  51, 255)
#define UI_C_BG_HOVER       nk_rgba( 49,  54,  62, 255)
#define UI_C_BG_ACTIVE      nk_rgba( 59,  65,  74, 255)

/* Headers */
#define UI_C_HEADER         nk_rgba( 32,  35,  40, 255)
#define UI_C_HEADER_HOVER   nk_rgba( 41,  45,  51, 255)
#define UI_C_HEADER_ACTIVE  nk_rgba( 49,  54,  62, 255)

/* Borders */
#define UI_C_BORDER         nk_rgba( 66,  71,  80, 255)
#define UI_C_BORDER_SOFT    nk_rgba( 48,  52,  59, 255)
#define UI_C_BORDER_FOCUS   nk_rgba(112, 159, 226, 255)

/* Typography */
#define UI_C_TEXT            nk_rgba(233, 235, 239, 255)
#define UI_C_TEXT_MUTED      nk_rgba(161, 167, 179, 255)
#define UI_C_TEXT_DIM        nk_rgba(125, 132, 145, 255)
#define UI_C_TEXT_DISABLED   nk_rgba( 92,  98, 109, 255)

#define UI_C_PROP_TYPE_TEXT  nk_rgba(219, 180, 108, 255)
#define UI_C_PROP_VALUE_TEXT nk_rgba(113, 190, 145, 255)
#define UI_C_PROP_LINK_TEXT  nk_rgba(140, 185, 234, 255)

/* Generic controls */
#define UI_C_CONTROL        nk_rgba( 48,  52,  59, 255)
#define UI_C_CONTROL_HOVER  nk_rgba( 59,  65,  74, 255)
#define UI_C_CONTROL_ACTIVE nk_rgba( 70,  78,  89, 255)

/* Accent */
#define UI_C_ACCENT         nk_rgba(112, 159, 226, 255)
#define UI_C_ACCENT_HOVER   nk_rgba(132, 176, 236, 255)
#define UI_C_ACCENT_ACTIVE  nk_rgba( 91, 137, 201, 255)
#define UI_C_ACCENT_TEXT    nk_rgba( 18,  25,  36, 255)

/* Selection */
#define UI_C_SELECT         nk_rgba( 41,  59,  84, 255)
#define UI_C_SELECT_HOVER   nk_rgba( 49,  72, 102, 255)
#define UI_C_SELECT_ACTIVE  nk_rgba( 59,  86, 122, 255)

/* Inputs */
#define UI_C_EDIT           nk_rgba( 19,  21,  25, 255)
#define UI_C_EDIT_HOVER     nk_rgba( 24,  27,  32, 255)
#define UI_C_EDIT_ACTIVE    nk_rgba( 28,  32,  38, 255)

/* Scrollbars */
#define UI_C_SCROLLBAR              nk_rgba(24, 26, 30, 255)
#define UI_C_SCROLLBAR_HOVER        nk_rgba(32, 35, 40, 255)
#define UI_C_SCROLLBAR_ACTIVE       nk_rgba(41, 45, 51, 255)
#define UI_C_SCROLLBAR_CURSOR       nk_rgba(76, 82, 93, 255)
#define UI_C_SCROLLBAR_CURSOR_HOVER nk_rgba(102,110,124,255)

/* Success */
#define UI_C_GREEN         nk_rgba(113, 190, 145, 255)
#define UI_C_GREEN_HOVER   nk_rgba(135, 207, 165, 255)
#define UI_C_GREEN_TEXT    nk_rgba( 18,  30,  23, 255)
#define UI_C_GREEN_BORDER  nk_rgba( 64, 128,  92, 255)

/* Errors */
#define UI_C_RED           nk_rgba(228, 125, 132, 255)
#define UI_C_RED_HOVER     nk_rgba(241, 150, 155, 255)
#define UI_C_RED_TEXT      nk_rgba( 36,  18,  21, 255)
#define UI_C_RED_BORDER    nk_rgba(156,  73,  81, 255)

/* Warnings */
#define UI_C_ORANGE        nk_rgba(220, 150, 100, 255)
#define UI_C_GOLD          nk_rgba(219, 180, 108, 255)
#define UI_C_GOLD_HOVER    nk_rgba(236, 199, 132, 255)

#define UI_C_BLACK         nk_rgba( 12, 14, 17, 255)
#define UI_C_SLIDER_BAR    UI_C_ACCENT
#define UI_C_TRANSPARENT   nk_rgba(  0,  0,  0,   0)

static inline bool
ui_button_str(struct nk_context *ctx, str_t str)
{
  return nk_button_text(ctx, (const char *)str.data, (int)str.len);
}

static inline bool
ui_str_ex(struct nk_context *ctx, str_t str, const struct nk_text_options *opts)
{
  return nk_text_ex(ctx, (const char *)str.data, (int)str.len, opts);
}

static inline bool
ui_grid_str(struct nk_grid *grid, int column, str_t str, const struct nk_text_options *opts)
{
  return nk_grid_text(grid, column, (const char *)str.data, (int)str.len, opts);
}

static inline struct nk_color
ui_nk_style_item_color_or(struct nk_style_item item, struct nk_color fallback)
{
  if (item.type == NK_STYLE_ITEM_COLOR) {
    return item.data.color;
  }
  return fallback;
}

typedef struct ui_nk_item_s ui_nk_item_t;
struct ui_nk_item_s {
  struct nk_rect               bounds;
  enum nk_widget_layout_states layout_state;
  struct nk_input             *in;
  nk_flags                     widget_state;
  bool                         nav;
};
bool
ui_nk_item_begin(struct nk_context *ctx, ui_nk_item_t *item);
bool
ui_nk_item_behavior(struct nk_context *ctx, ui_nk_item_t *item);
bool
ui_nk_selectable_behavior(struct nk_context *ctx, ui_nk_item_t *item);
struct nk_color
ui_nk_select_bg(struct nk_context *ctx, nk_flags state, bool selected);
struct nk_color
ui_nk_select_fg(struct nk_context *ctx, nk_flags state, bool selected);
bool
ui_nk_current_panel_accepts_input(struct nk_context *ctx);

float
ui_text_width(struct nk_context *ctx, str_t text);

typedef struct ui_text_opts_s ui_text_opts_t;
struct ui_text_opts_s {
  float           text_width;
  nk_flags        text_alignment;
  struct nk_vec2  pad;
  struct nk_color bg;
  struct nk_color fg;
};
void
ui_text_draw(struct nk_context *ctx, struct nk_command_buffer *out, struct nk_rect bounds, str_t text, ui_text_opts_t opts);

enum ui_nk_axis_e {
  UI_NK_AXIS_X,
  UI_NK_AXIS_Y,
};
typedef enum ui_nk_axis_e ui_nk_axis_t;

typedef struct ui_nk_splitter_state_s ui_nk_splitter_state_t;
struct ui_nk_splitter_state_s {
  float ratio;
  bool  dragging;
  bool  hovering;
  float drag_offset;
};

typedef struct ui_nk_splitter_opts_s ui_nk_splitter_opts_t;
struct ui_nk_splitter_opts_s {
  ui_nk_axis_t axis;

  /*
    Screen-space track rect

    For vertical splitter:
      track.x = left/right split area x
      track.w = total usable split width

    For horizontal splitter:
      track.y = top/bottom split area y
      track.h = total usable split height
  */
  struct nk_rect track;

  float gap_before;
  float min_before;
  float min_after;

  float line_thickness;
  bool  disabled;
};

bool
ui_splitter(struct nk_context *ctx, ui_nk_splitter_state_t *state, ui_nk_splitter_opts_t *opts);

typedef struct ui_nk_select_row_opts_s ui_nk_select_row_opts_t;
struct ui_nk_select_row_opts_s {
  str_t           text;
  bool            selected;
  bool            show_dot;
  struct nk_color dot_color;
  float           pad_x;
  float           dot_d;
  nk_hash         key;
};

bool
ui_select_row(struct nk_context *ctx, ui_nk_select_row_opts_t *opts);

void
ui_win_clamp_bounds(struct nk_context *ctx, const char *name, struct nk_vec2 min_size, struct nk_vec2 max_size);
void
ui_win_make_centered(struct nk_context *ctx, const char *name, unsigned int vw, unsigned int vh);

bool
ui_tree_push(struct nk_context *ctx, enum nk_tree_type type, str_t title, bool maximized);
bool
ui_tree_state_push(struct nk_context *ctx, enum nk_tree_type type, str_t title, bool *state);

typedef struct ui_text_span_s ui_text_span_t;
struct ui_text_span_s {
  str_t str;   // text to render
  float width; // cached text width
};

ui_text_span_t
ui_text_span_make(struct nk_context *ctx, str_t str);

#define UI_TEXT_CELL(TEXT, COLOR, ...)                                \
  (ui_text_cell_t) {                                                  \
    .text = (TEXT), .fg = (COLOR), .align = NK_TEXT_LEFT, __VA_ARGS__ \
  }

typedef struct ui_text_cell_s ui_text_cell_t;
struct ui_text_cell_s {
  ui_text_span_t  text;
  struct nk_color fg;
  nk_flags        align;
};

void
ui_help_draw(struct nk_context *ctx, bool gamepad);

#endif /* UI_NUKLEAR_H */
