#ifndef NK_NUKLEAR_H_
#define NK_NUKLEAR_H_

#include "nuklear_config.h"

#ifdef __cplusplus
extern "C" {
#endif
/*
 * ==============================================================
 *
 *                          CONSTANTS
 *
 * ===============================================================
 */

#define NK_UNDEFINED   (-1.0f)
#define NK_UTF_INVALID 0xFFFD /**< internal invalid utf8 rune */
#define NK_UTF_SIZE    4      /**< describes the number of bytes a glyph consists of*/

#ifndef NK_INPUT_MAX
#  define NK_INPUT_MAX 16
#endif

#ifndef NK_MAX_NUMBER_BUFFER
#  define NK_MAX_NUMBER_BUFFER 64
#endif

#ifndef NK_SCROLLBAR_HIDING_TIMEOUT
#  define NK_SCROLLBAR_HIDING_TIMEOUT 4.0f
#endif

/*
 * ==============================================================
 *
 *                          HELPER
 *
 * ===============================================================
 */

#ifndef NK_API
#  ifdef NK_PRIVATE
#    if (defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199409L))
#      define NK_API static inline
#    elif defined(__cplusplus)
#      define NK_API static inline
#    else
#      define NK_API static
#    endif
#  else
#    define NK_API extern
#  endif
#endif

#ifndef NK_LIB
#  ifdef NK_SINGLE_FILE
#    define NK_LIB static
#  else
#    define NK_LIB extern
#  endif
#endif

#define NK_INTERN  static
#define NK_STORAGE static
#define NK_GLOBAL  static

#define NK_FLAG(x)                           (1 << (x))
#define NK_STRINGIFY(x)                      #x
#define NK_MACRO_STRINGIFY(x)                NK_STRINGIFY(x)
#define NK_STRING_JOIN_IMMEDIATE(arg1, arg2) arg1##arg2
#define NK_STRING_JOIN_DELAY(arg1, arg2)     NK_STRING_JOIN_IMMEDIATE(arg1, arg2)
#define NK_STRING_JOIN(arg1, arg2)           NK_STRING_JOIN_DELAY(arg1, arg2)

#ifdef _MSC_VER
#  define NK_UNIQUE_NAME(name) NK_STRING_JOIN(name, __COUNTER__)
#else
#  define NK_UNIQUE_NAME(name) NK_STRING_JOIN(name, __LINE__)
#endif

#ifndef NK_STATIC_ASSERT
#  define NK_STATIC_ASSERT(exp) typedef char NK_UNIQUE_NAME(_dummy_array)[(exp) ? 1 : -1]
#endif

#ifndef NK_FILE_LINE
#  ifdef _MSC_VER
#    define NK_FILE_LINE __FILE__ ":" NK_MACRO_STRINGIFY(__COUNTER__)
#  else
#    define NK_FILE_LINE __FILE__ ":" NK_MACRO_STRINGIFY(__LINE__)
#  endif
#endif

#define NK_MIN(a, b)      ((a) < (b) ? (a) : (b))
#define NK_MAX(a, b)      ((a) < (b) ? (b) : (a))
#define NK_CLAMP(i, v, x) (NK_MAX(NK_MIN(v, x), i))

#ifdef NK_INCLUDE_STANDARD_VARARGS
#  include <stdarg.h>

#  if defined(_MSC_VER) && (_MSC_VER >= 1600) /* VS 2010 and above */
#    include <sal.h>
#    define NK_PRINTF_FORMAT_STRING _Printf_format_string_
#  else
#    define NK_PRINTF_FORMAT_STRING
#  endif

#  if defined(__GNUC__)
#    define NK_PRINTF_VARARG_FUNC(fmtargnumber) __attribute__((format(__printf__, fmtargnumber, fmtargnumber + 1)))
#    define NK_PRINTF_VALIST_FUNC(fmtargnumber) __attribute__((format(__printf__, fmtargnumber, 0)))
#  else
#    define NK_PRINTF_VARARG_FUNC(fmtargnumber)
#    define NK_PRINTF_VALIST_FUNC(fmtargnumber)
#  endif
#endif

/*
 * ===============================================================
 *
 *                          BASIC
 *
 * ===============================================================
 */
#ifdef NK_INCLUDE_FIXED_TYPES
#  include <stdint.h>
#  define NK_INT8         int8_t
#  define NK_UINT8        uint8_t
#  define NK_INT16        int16_t
#  define NK_UINT16       uint16_t
#  define NK_INT32        int32_t
#  define NK_UINT32       uint32_t
#  define NK_SIZE_TYPE    uintptr_t
#  define NK_POINTER_TYPE uintptr_t
#else
#  ifndef NK_INT8
#    define NK_INT8 signed char
#  endif

#  ifndef NK_UINT8
#    define NK_UINT8 unsigned char
#  endif

#  ifndef NK_INT16
#    define NK_INT16 signed short
#  endif

#  ifndef NK_UINT16
#    define NK_UINT16 unsigned short
#  endif

#  ifndef NK_INT32
#    if defined(_MSC_VER)
#      define NK_INT32 __int32
#    else
#      define NK_INT32 signed int
#    endif
#  endif

#  ifndef NK_UINT32
#    if defined(_MSC_VER)
#      define NK_UINT32 unsigned __int32
#    else
#      define NK_UINT32 unsigned int
#    endif
#  endif

#  ifndef NK_SIZE_TYPE
#    if defined(_WIN64) && defined(_MSC_VER)
#      define NK_SIZE_TYPE unsigned __int64
#    elif defined(_WIN64) && (defined(__MINGW64__) || defined(__clang__))
#      define NK_SIZE_TYPE unsigned long long
#    elif (defined(_WIN32) || defined(WIN32)) && defined(_MSC_VER)
#      define NK_SIZE_TYPE unsigned __int32
#    elif (defined(_WIN32) || defined(WIN32)) && (defined(__MINGW32__) || defined(__clang__))
#      define NK_SIZE_TYPE unsigned long
#    elif defined(__GNUC__) || defined(__clang__)
#      if defined(__x86_64__) || defined(__ppc64__) || defined(__PPC64__) || defined(__aarch64__)
#        define NK_SIZE_TYPE unsigned long
#      else
#        define NK_SIZE_TYPE unsigned int
#      endif
#    else
#      define NK_SIZE_TYPE unsigned long
#    endif
#  endif

#  ifndef NK_POINTER_TYPE
#    if defined(_WIN64) && defined(_MSC_VER)
#      define NK_POINTER_TYPE unsigned __int64
#    elif defined(_WIN64) && (defined(__MINGW64__) || defined(__clang__))
#      define NK_POINTER_TYPE unsigned long long
#    elif (defined(_WIN32) || defined(WIN32)) && defined(_MSC_VER)
#      define NK_POINTER_TYPE unsigned __int32
#    elif (defined(_WIN32) || defined(WIN32)) && (defined(__MINGW32__) || defined(__clang__))
#      define NK_POINTER_TYPE unsigned long
#    elif defined(__GNUC__) || defined(__clang__)
#      if defined(__x86_64__) || defined(__ppc64__) || defined(__PPC64__) || defined(__aarch64__)
#        define NK_POINTER_TYPE unsigned long
#      else
#        define NK_POINTER_TYPE unsigned int
#      endif
#    else
#      define NK_POINTER_TYPE unsigned long
#    endif
#  endif
#endif

/**< could be any type with semantic of standard bool, either equal or smaller than int */
#ifndef NK_BOOL
#  ifdef NK_INCLUDE_STANDARD_BOOL
#    include <stdbool.h>
#    define NK_BOOL bool
#  else
#    define NK_BOOL int
#  endif
#endif

typedef NK_INT8         nk_char;
typedef NK_UINT8        nk_uchar;
typedef NK_UINT8        nk_byte;
typedef NK_INT16        nk_short;
typedef NK_UINT16       nk_ushort;
typedef NK_INT32        nk_int;
typedef NK_UINT32       nk_uint;
typedef NK_SIZE_TYPE    nk_size;
typedef NK_POINTER_TYPE nk_ptr;
typedef NK_BOOL         nk_bool;

typedef nk_uint nk_hash;
typedef nk_uint nk_flags;
typedef nk_uint nk_rune;

/* Make sure correct type size:
 * This will fire with a negative subscript error if the type sizes
 * are set incorrectly by the compiler, and compile out if not */
NK_STATIC_ASSERT(sizeof(nk_short) == 2);
NK_STATIC_ASSERT(sizeof(nk_ushort) == 2);
NK_STATIC_ASSERT(sizeof(nk_uint) == 4);
NK_STATIC_ASSERT(sizeof(nk_int) == 4);
NK_STATIC_ASSERT(sizeof(nk_byte) == 1);
NK_STATIC_ASSERT(sizeof(nk_flags) >= 4);
NK_STATIC_ASSERT(sizeof(nk_rune) >= 4);
NK_STATIC_ASSERT(sizeof(nk_size) >= sizeof(void *));
NK_STATIC_ASSERT(sizeof(nk_ptr) >= sizeof(void *));
NK_STATIC_ASSERT(sizeof(nk_bool) <= sizeof(int));

/* ============================================================================
 *
 *                                  API
 *
 * =========================================================================== */
struct nk_buffer;
struct nk_allocator;
struct nk_command_buffer;
struct nk_draw_command;
struct nk_convert_config;
struct nk_style_item;
struct nk_text_edit;
struct nk_draw_list;
struct nk_user_font;
struct nk_panel;
struct nk_context;
struct nk_draw_vertex_layout_element;
struct nk_style_button;
struct nk_style_toggle;
struct nk_style_selectable;
struct nk_style_slide;
struct nk_style_progress;
struct nk_style_scrollbar;
struct nk_style_edit;
struct nk_style_property;
struct nk_style_chart;
struct nk_style_combo;
struct nk_style_tab;
struct nk_style_window_header;
struct nk_style_window;
struct nk_interaction_allocator;

enum {
  nk_false,
  nk_true,
};

struct nk_color {
  nk_byte r, g, b, a;
};

struct nk_colorf {
  float r, g, b, a;
};

struct nk_vec2 {
  float x, y;
};

struct nk_vec2i {
  short x, y;
};

struct nk_rect {
  float x, y, w, h;
};

struct nk_recti {
  short x, y, w, h;
};

typedef char nk_glyph[NK_UTF_SIZE];

typedef union {
  void *ptr;
  int   id;
} nk_handle;

struct nk_image {
  nk_handle handle;
  nk_ushort w, h;
  nk_ushort region[4];
};

struct nk_nine_slice {
  struct nk_image img;
  nk_ushort       l, t, r, b;
};

struct nk_cursor {
  struct nk_image img;
  struct nk_vec2  size, offset;
};

enum {
  NK_SCROLL_HAS_PREV_MAX_X = NK_FLAG(0),
  NK_SCROLL_HAS_PREV_MAX_Y = NK_FLAG(1),
};

struct nk_scroll {
  nk_uint x;
  nk_uint y;
  nk_uint prev_max_x;
  nk_uint prev_max_y;
  nk_uint flags;
};

/* Make sure the semantic of nk_true/nk_false is compatible with nk_bool */
NK_STATIC_ASSERT(!((nk_bool)0) == !(nk_false));
NK_STATIC_ASSERT(!((nk_bool)1) == !(nk_true));

enum nk_heading {
  NK_UP,
  NK_RIGHT,
  NK_DOWN,
  NK_LEFT,
};

enum nk_button_behavior {
  NK_BUTTON_DEFAULT,
  NK_BUTTON_REPEATER,
};

enum nk_modify {
  NK_FIXED      = nk_false,
  NK_MODIFIABLE = nk_true,
};

enum nk_orientation {
  NK_VERTICAL,
  NK_HORIZONTAL,
};

enum nk_collapse_states {
  NK_MINIMIZED = nk_false,
  NK_MAXIMIZED = nk_true,
};

enum nk_show_states {
  NK_HIDDEN = nk_false,
  NK_SHOWN  = nk_true,
};

enum nk_chart_type {
  NK_CHART_LINES,
  NK_CHART_COLUMN,
  NK_CHART_MAX,
};

enum nk_chart_event {
  NK_CHART_HOVERING = 0x01,
  NK_CHART_CLICKED  = 0x02,
};

enum nk_color_format {
  NK_RGB,
  NK_RGBA,
};

enum nk_popup_type {
  NK_POPUP_STATIC,
  NK_POPUP_DYNAMIC,
};

enum nk_layout_format {
  NK_DYNAMIC,
  NK_STATIC,
};

enum nk_tree_type {
  NK_TREE_NODE,
  NK_TREE_TAB,
};

enum nk_tooltip_pos {
  NK_TOP_LEFT,
  NK_TOP_CENTER,
  NK_TOP_RIGHT,

  NK_MIDDLE_LEFT,
  NK_MIDDLE_CENTER,
  NK_MIDDLE_RIGHT,

  NK_BOTTOM_LEFT,
  NK_BOTTOM_CENTER,
  NK_BOTTOM_RIGHT
};

typedef void *(*nk_plugin_alloc)(nk_handle, void *old, nk_size);
typedef void (*nk_plugin_free)(nk_handle, void *old);
typedef nk_bool (*nk_plugin_filter)(const struct nk_text_edit *, nk_rune unicode);
typedef void (*nk_plugin_paste)(nk_handle, struct nk_text_edit *);
typedef void (*nk_plugin_copy)(nk_handle, const char *, int len);

struct nk_allocator {
  nk_handle       userdata;
  nk_plugin_alloc alloc;
  nk_plugin_free  free;
};

enum nk_symbol_type {
  NK_SYMBOL_NONE,
  NK_SYMBOL_X,
  NK_SYMBOL_UNDERSCORE,
  NK_SYMBOL_CIRCLE_SOLID,
  NK_SYMBOL_CIRCLE_OUTLINE,
  NK_SYMBOL_RECT_SOLID,
  NK_SYMBOL_RECT_OUTLINE,
  NK_SYMBOL_TRIANGLE_UP,
  NK_SYMBOL_TRIANGLE_DOWN,
  NK_SYMBOL_TRIANGLE_LEFT,
  NK_SYMBOL_TRIANGLE_RIGHT,
  NK_SYMBOL_PLUS,
  NK_SYMBOL_MINUS,
  NK_SYMBOL_TRIANGLE_UP_OUTLINE,
  NK_SYMBOL_TRIANGLE_DOWN_OUTLINE,
  NK_SYMBOL_TRIANGLE_LEFT_OUTLINE,
  NK_SYMBOL_TRIANGLE_RIGHT_OUTLINE,
  NK_SYMBOL_MAX,
};
/* =============================================================================
 *
 *                                  CONTEXT
 *
 * =============================================================================*/
/**
 * \page Context
 * Contexts are the main entry point and the majestro of nuklear and contain all required state.
 * They are used for window, memory, input, style, stack, commands and time management and need
 * to be passed into all nuklear GUI specific functions.
 *
 * # Usage
 * To use a context it first has to be initialized which can be achieved by calling
 * one of either `nk_init_default`, `nk_init_fixed`, `nk_init`, `nk_init_custom`.
 * Each takes in a font handle and a specific way of handling memory. Memory control
 * hereby ranges from standard library to just specifying a fixed sized block of memory
 * which nuklear has to manage itself from.
 *
 * ```c
 * struct nk_context ctx;
 * nk_init_xxx(&ctx, ...);
 * while (1) {
 *     // [...]
 *     nk_clear(&ctx);
 * }
 * nk_free(&ctx);
 * ```
 *
 * # Reference
 * Function            | Description
 * --------------------|-------------------------------------------------------
 * \ref nk_init_default | Initializes context with standard library memory allocation (malloc,free)
 * \ref nk_init_fixed   | Initializes context from single fixed size memory block
 * \ref nk_init         | Initializes context with memory allocator callbacks for alloc and free
 * \ref nk_init_custom  | Initializes context from two buffers. One for draw commands the other for window/panel/table
 * allocations
 * \ref nk_clear        | Called at the end of the frame to reset and prepare the context for the next frame
 * \ref nk_free         | Shutdown and free all memory allocated inside the context
 * \ref nk_set_user_data| Utility function to pass user data to draw command
 */

#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR

/**
 * # nk_init_default
 * Initializes a `nk_context` struct with a default standard library allocator.
 * Should be used if you don't want to be bothered with memory management in nuklear.
 *
 * ```c
 * nk_bool nk_init_default(struct nk_context *ctx, const struct nk_user_font *font);
 * ```
 *
 * Parameter   | Description
 * ------------|---------------------------------------------------------------
 * \param[in] ctx     | Must point to an either stack or heap allocated `nk_context` struct
 * \param[in] font    | Must point to a previously initialized font handle for more info look at font documentation
 *
 * \returns either `false(0)` on failure or `true(1)` on success.
 */
NK_API nk_bool
nk_init_default(struct nk_context *, const struct nk_user_font *);
#endif

/**
 * # nk_init_fixed
 * Initializes a `nk_context` struct from single fixed size memory block
 * Should be used if you want complete control over nuklear's memory management.
 * Especially recommended for system with little memory or systems with virtual memory.
 * For the later case you can just allocate for example 16MB of virtual memory
 * and only the required amount of memory will actually be committed.
 *
 * ```c
 * nk_bool nk_init_fixed(struct nk_context *ctx, void *memory, nk_size size, const struct nk_user_font *font);
 * ```
 *
 * !!! Warning
 *     make sure the passed memory block is aligned correctly for `nk_draw_commands`.
 *
 * Parameter   | Description
 * ------------|--------------------------------------------------------------
 * \param[in] ctx     | Must point to an either stack or heap allocated `nk_context` struct
 * \param[in] memory  | Must point to a previously allocated memory block
 * \param[in] size    | Must contain the total size of memory
 * \param[in] font    | Must point to a previously initialized font handle for more info look at font documentation
 *
 * \returns either `false(0)` on failure or `true(1)` on success.
 */
NK_API nk_bool
nk_init_fixed(struct nk_context *, void *memory, nk_size size, const struct nk_user_font *);

NK_API nk_bool
nk_init_fixed_with_interactions(
  struct nk_context *ctx,
  void *memory,
  nk_size size,
  const struct nk_user_font *font,
  const struct nk_interaction_allocator *allocator
);

/**
 * # nk_init
 * Initializes a `nk_context` struct with memory allocation callbacks for nuklear to allocate
 * memory from. Used internally for `nk_init_default` and provides a kitchen sink allocation
 * interface to nuklear. Can be useful for cases like monitoring memory consumption.
 *
 * ```c
 * nk_bool nk_init(struct nk_context *ctx, const struct nk_allocator *alloc, const struct nk_user_font *font);
 * ```
 *
 * Parameter   | Description
 * ------------|---------------------------------------------------------------
 * \param[in] ctx     | Must point to an either stack or heap allocated `nk_context` struct
 * \param[in] alloc   | Must point to a previously allocated memory allocator
 * \param[in] font    | Must point to a previously initialized font handle for more info look at font documentation
 *
 * \returns either `false(0)` on failure or `true(1)` on success.
 */
NK_API nk_bool
nk_init(struct nk_context *, const struct nk_allocator *, const struct nk_user_font *);

/**
 * \brief Initializes a `nk_context` struct from two different either fixed or growing buffers.
 *
 * \details
 * The first buffer is for allocating draw commands while the second buffer is
 * used for allocating windows, panels and state tables.
 *
 * ```c
 * nk_bool nk_init_custom(struct nk_context *ctx, struct nk_buffer *cmds, struct nk_buffer *pool, const struct
 * nk_user_font *font);
 * ```
 *
 * \param[in] ctx    Must point to an either stack or heap allocated `nk_context` struct
 * \param[in] cmds   Must point to a previously initialized memory buffer either fixed or dynamic to store draw commands
 * into
 * \param[in] pool   Must point to a previously initialized memory buffer either fixed or dynamic to store windows,
 * panels and tables
 * \param[in] font   Must point to a previously initialized font handle for more info look at font documentation
 *
 * \returns either `false(0)` on failure or `true(1)` on success.
 */
NK_API nk_bool
nk_init_custom(struct nk_context *, struct nk_buffer *cmds, struct nk_buffer *pool, const struct nk_user_font *);

/**
 * \brief Resets the context state at the end of the frame.
 *
 * \details
 * This includes mostly garbage collector tasks like removing windows or table
 * not called and therefore used anymore.
 *
 * ```c
 * void nk_clear(struct nk_context *ctx);
 * ```
 *
 * \param[in] ctx  Must point to a previously initialized `nk_context` struct
 */
NK_API void
nk_clear(struct nk_context *);

/**
 * \brief Frees all memory allocated by nuklear; Not needed if context was initialized with `nk_init_fixed`.
 *
 * \details
 * ```c
 * void nk_free(struct nk_context *ctx);
 * ```
 *
 * \param[in] ctx  Must point to a previously initialized `nk_context` struct
 */
NK_API void
nk_free(struct nk_context *);

#ifdef NK_INCLUDE_COMMAND_USERDATA
/**
 * \brief Sets the currently passed userdata passed down into each draw command.
 *
 * \details
 * ```c
 * void nk_set_user_data(struct nk_context *ctx, nk_handle data);
 * ```
 *
 * \param[in] ctx Must point to a previously initialized `nk_context` struct
 * \param[in] data  Handle with either pointer or index to be passed into every draw commands
 */
NK_API void
nk_set_user_data(struct nk_context *, nk_handle handle);
#endif
/* =============================================================================
 *
 *                                  INPUT
 *
 * =============================================================================*/
/**
 * \page Input
 *
 * The input API is responsible for holding the current input state composed of
 * mouse, key and text input states.
 * It is worth noting that no direct OS or window handling is done in nuklear.
 * Instead all input state has to be provided by platform specific code. This on one hand
 * expects more work from the user and complicates usage but on the other hand
 * provides simple abstraction over a big number of platforms, libraries and other
 * already provided functionality.
 *
 * ```c
 * nk_input_begin(&ctx);
 * while (GetEvent(&evt)) {
 *     if (evt.type == MOUSE_MOVE)
 *         nk_input_motion(&ctx, evt.motion.x, evt.motion.y);
 *     else if (evt.type == [...]) {
 *         // [...]
 *     }
 * } nk_input_end(&ctx);
 * ```
 *
 * # Usage
 * Input state needs to be provided to nuklear by first calling `nk_input_begin`
 * which resets internal state like delta mouse position and button transitions.
 * After `nk_input_begin` all current input state needs to be provided. This includes
 * mouse motion, button and key pressed and released, text input and scrolling.
 * Both event- or state-based input handling are supported by this API
 * and should work without problems. Finally after all input state has been
 * mirrored `nk_input_end` needs to be called to finish input process.
 *
 * ```c
 * struct nk_context ctx;
 * nk_init_xxx(&ctx, ...);
 * while (1) {
 *     Event evt;
 *     nk_input_begin(&ctx);
 *     while (GetEvent(&evt)) {
 *         if (evt.type == MOUSE_MOVE)
 *             nk_input_motion(&ctx, evt.motion.x, evt.motion.y);
 *         else if (evt.type == [...]) {
 *             // [...]
 *         }
 *     }
 *     nk_input_end(&ctx);
 *     // [...]
 *     nk_clear(&ctx);
 * } nk_free(&ctx);
 * ```
 *
 * # Reference
 * Function            | Description
 * --------------------|-------------------------------------------------------
 * \ref nk_input_begin  | Begins the input mirroring process. Needs to be called before all other `nk_input_xxx` calls
 * \ref nk_input_motion | Mirrors mouse cursor position
 * \ref nk_input_key    | Mirrors key state with either pressed or released
 * \ref nk_input_button | Mirrors mouse button state with either pressed or released
 * \ref nk_input_scroll | Mirrors mouse scroll values
 * \ref nk_input_char   | Adds a single ASCII text character into an internal text buffer
 * \ref nk_input_glyph  | Adds a single multi-byte UTF-8 character into an internal text buffer
 * \ref nk_input_unicode| Adds a single unicode rune into an internal text buffer
 * \ref nk_input_end    | Ends the input mirroring process by calculating state changes. Don't call any `nk_input_xxx`
 * function referenced above after this call
 */

enum nk_keys {
  NK_KEY_NONE,
  NK_KEY_SHIFT,
  NK_KEY_CTRL,
  NK_KEY_DEL,
  NK_KEY_ENTER,
  NK_KEY_TAB,
  NK_KEY_BACKSPACE,
  NK_KEY_COPY,
  NK_KEY_CUT,
  NK_KEY_PASTE,
  NK_KEY_UP,
  NK_KEY_DOWN,
  NK_KEY_LEFT,
  NK_KEY_RIGHT,
  /* Shortcuts: text field */
  NK_KEY_TEXT_INSERT_MODE,
  NK_KEY_TEXT_REPLACE_MODE,
  NK_KEY_TEXT_RESET_MODE,
  NK_KEY_TEXT_LINE_START,
  NK_KEY_TEXT_LINE_END,
  NK_KEY_TEXT_START,
  NK_KEY_TEXT_END,
  NK_KEY_TEXT_UNDO,
  NK_KEY_TEXT_REDO,
  NK_KEY_TEXT_SELECT_ALL,
  NK_KEY_TEXT_WORD_LEFT,
  NK_KEY_TEXT_WORD_RIGHT,
  NK_KEY_TEXT_WORD_DELETE_LEFT,
  NK_KEY_TEXT_WORD_DELETE_RIGHT,
  /* Shortcuts: scrollbar */
  NK_KEY_SCROLL_START,
  NK_KEY_SCROLL_END,
  NK_KEY_SCROLL_DOWN,
  NK_KEY_SCROLL_UP,
  /* Tab and Shift+Tab: keyboard focus between fields */
  NK_KEY_FOCUS_NEXT,
  NK_KEY_FOCUS_PREV,
  /* navigation without a mouse: see nk_nav_enable */
  NK_KEY_NAV_UP,              /**!< held directions repeat, and values speed up */
  NK_KEY_NAV_DOWN,
  NK_KEY_NAV_LEFT,
  NK_KEY_NAV_RIGHT,
  NK_KEY_NAV_ACTIVATE,        /**!< click the focus */
  NK_KEY_NAV_CANCEL,          /**!< close the popup, leave the edit field */
  NK_KEY_NAV_MENU,            /**!< right click the focus */
  NK_KEY_NAV_WINDOW_NEXT,     /**!< next window; on-screen keyboard: next character */
  NK_KEY_NAV_WINDOW_PREV,     /**!< previous window; on-screen keyboard: previous character */
  NK_KEY_NAV_SCROLL_UP,       /**!< held: scroll */
  NK_KEY_NAV_SCROLL_DOWN,
  NK_KEY_NAV_SCROLL_LEFT,
  NK_KEY_NAV_SCROLL_RIGHT,
  NK_KEY_NAV_WINDOW_UP,       /**!< the window that way */
  NK_KEY_NAV_WINDOW_DOWN,
  NK_KEY_NAV_WINDOW_LEFT,
  NK_KEY_NAV_WINDOW_RIGHT,
  NK_KEY_NAV_WINDOW_MAXIMIZE, /**!< maximize or restore */
  NK_KEY_NAV_WINDOW_SIZE,     /**!< held: directions resize */
  NK_KEY_NAV_WINDOW_MOVE,     /**!< held: directions move */
  NK_KEY_NAV_KEYBOARD,        /**!< for the application: an on-screen keyboard */
  NK_KEY_NAV_WORD_PREV,       /**!< on-screen keyboard: previous word */
  NK_KEY_NAV_WORD_NEXT,       /**!< on-screen keyboard: next word */
  NK_KEY_NAV_WINDOW_MENU,     /**!< window menu */
  NK_KEY_MAX
};

enum nk_buttons {
  NK_BUTTON_LEFT,
  NK_BUTTON_MIDDLE,
  NK_BUTTON_RIGHT,
  NK_BUTTON_DOUBLE, /* Double click of the Left mouse button. */
  NK_BUTTON_X1,     /* Commonly used for "Back" in UI navigation. Mouse Button 4. */
  NK_BUTTON_X2,     /* Commonly used for "Forward" in UI navigation. Mouse Button 5. */
  NK_BUTTON_MAX
};

/**
 * \brief Begins the input mirroring process by resetting text, scroll
 * mouse, previous mouse position and movement as well as key state transitions.
 *
 * \details
 * ```c
 * void nk_input_begin(struct nk_context*);
 * ```
 *
 * \param[in] ctx Must point to a previously initialized `nk_context` struct
 */
NK_API void
nk_input_begin(struct nk_context *);

/**
 * \brief Mirrors current mouse position to nuklear
 *
 * \details
 * ```c
 * void nk_input_motion(struct nk_context *ctx, int x, int y);
 * ```
 *
 * \param[in] ctx   Must point to a previously initialized `nk_context` struct
 * \param[in] x     Must hold an integer describing the current mouse cursor x-position
 * \param[in] y     Must hold an integer describing the current mouse cursor y-position
 */
NK_API void
nk_input_motion(struct nk_context *, int x, int y);

/**
 * \brief Mirrors the state of a specific key to nuklear
 *
 * \details
 * ```c
 * void nk_input_key(struct nk_context*, enum nk_keys key, nk_bool down);
 * ```
 *
 * \param[in] ctx      Must point to a previously initialized `nk_context` struct
 * \param[in] key      Must be any value specified in enum `nk_keys` that needs to be mirrored
 * \param[in] down     Must be 0 for key is up and 1 for key is down
 */
NK_API void
nk_input_key(struct nk_context *, enum nk_keys, nk_bool down);

/**
 * \brief Mirrors the state of a specific mouse button to nuklear
 *
 * \details
 * ```c
 * void nk_input_button(struct nk_context *ctx, enum nk_buttons btn, int x, int y, nk_bool down);
 * ```
 *
 * \param[in] ctx     Must point to a previously initialized `nk_context` struct
 * \param[in] btn     Must be any value specified in enum `nk_buttons` that needs to be mirrored
 * \param[in] x       Must contain an integer describing mouse cursor x-position on click up/down
 * \param[in] y       Must contain an integer describing mouse cursor y-position on click up/down
 * \param[in] down    Must be 0 for key is up and 1 for key is down
 */
NK_API void
nk_input_button(struct nk_context *, enum nk_buttons, int x, int y, nk_bool down);

/**
 * \brief Copies the last mouse scroll value to nuklear.
 *
 * \details
 * Is generally a scroll value. So does not have to come from mouse and could
 * also originate from balls, tracks, linear guide rails, or other programs.
 *
 * ```c
 * void nk_input_scroll(struct nk_context *ctx, struct nk_vec2 val);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 * \param[in] val     | vector with both X- as well as Y-scroll value
 */
NK_API void
nk_input_scroll(struct nk_context *, struct nk_vec2 val);

/**
 * \brief Copies a single ASCII character into an internal text buffer
 *
 * \details
 * This is basically a helper function to quickly push ASCII characters into
 * nuklear.
 *
 * \note
 *     Stores up to NK_INPUT_MAX bytes between `nk_input_begin` and `nk_input_end`.
 *
 * ```c
 * void nk_input_char(struct nk_context *ctx, char c);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 * \param[in] c       | Must be a single ASCII character preferable one that can be printed
 */
NK_API void
nk_input_char(struct nk_context *, char);

/**
 * \brief Converts an encoded unicode rune into UTF-8 and copies the result into an
 * internal text buffer.
 *
 * \note
 *     Stores up to NK_INPUT_MAX bytes between `nk_input_begin` and `nk_input_end`.
 *
 * ```c
 * void nk_input_glyph(struct nk_context *ctx, const nk_glyph g);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 * \param[in] g       | UTF-32 unicode codepoint
 */
NK_API void
nk_input_glyph(struct nk_context *, const nk_glyph);

/**
 * \brief Converts a unicode rune into UTF-8 and copies the result
 * into an internal text buffer.
 *
 * \details
 * \note
 *     Stores up to NK_INPUT_MAX bytes between `nk_input_begin` and `nk_input_end`.
 *
 * ```c
 * void nk_input_unicode(struct nk_context*, nk_rune rune);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 * \param[in] rune    | UTF-32 unicode codepoint
 */
NK_API void
nk_input_unicode(struct nk_context *, nk_rune);

/**
 * \brief End the input mirroring process by resetting mouse grabbing
 * state to ensure the mouse cursor is not grabbed indefinitely.
 *
 * \details
 * ```c
 * void nk_input_end(struct nk_context *ctx);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 */
NK_API void
nk_input_end(struct nk_context *);

/* =============================================================================
 *
 *                                  DRAWING
 *
 * =============================================================================*/
/**
 * \page Drawing
 * This library was designed to be render backend agnostic so it does
 * not draw anything to screen directly. Instead all drawn shapes, widgets
 * are made of, are buffered into memory and make up a command queue.
 * Each frame therefore fills the command buffer with draw commands
 * that then need to be executed by the user and his own render backend.
 * After that the command buffer needs to be cleared and a new frame can be
 * started. It is probably important to note that the command buffer is the main
 * drawing API and the optional vertex buffer API only takes this format and
 * converts it into a hardware accessible format.
 *
 * # Usage
 * To draw all draw commands accumulated over a frame you need your own render
 * backend able to draw a number of 2D primitives. This includes at least
 * filled and stroked rectangles, circles, text, lines, triangles and scissors.
 * As soon as this criterion is met you can iterate over each draw command
 * and execute each draw command in a interpreter like fashion:
 *
 * ```c
 * const struct nk_command *cmd = 0;
 * nk_foreach(cmd, &ctx) {
 *     switch (cmd->type) {
 *     case NK_COMMAND_LINE:
 *         your_draw_line_function(...)
 *         break;
 *     case NK_COMMAND_RECT
 *         your_draw_rect_function(...)
 *         break;
 *     case //...:
 *          //[...]
 *     }
 * }
 * ```
 *
 * In program flow context draw commands need to be executed after input has been
 * gathered and the complete UI with windows and their contained widgets have
 * been executed and before calling `nk_clear` which frees all previously
 * allocated draw commands.
 *
 * ```c
 * struct nk_context ctx;
 * nk_init_xxx(&ctx, ...);
 * while (1) {
 *     Event evt;
 *     nk_input_begin(&ctx);
 *     while (GetEvent(&evt)) {
 *         if (evt.type == MOUSE_MOVE)
 *             nk_input_motion(&ctx, evt.motion.x, evt.motion.y);
 *         else if (evt.type == [...]) {
 *             [...]
 *         }
 *     }
 *     nk_input_end(&ctx);
 *     //
 *     // [...]
 *     //
 *     const struct nk_command *cmd = 0;
 *     nk_foreach(cmd, &ctx) {
 *     switch (cmd->type) {
 *     case NK_COMMAND_LINE:
 *         your_draw_line_function(...)
 *         break;
 *     case NK_COMMAND_RECT
 *         your_draw_rect_function(...)
 *         break;
 *     case ...:
 *         // [...]
 *     }
 *     nk_clear(&ctx);
 * }
 * nk_free(&ctx);
 * ```
 *
 * You probably noticed that you have to draw all of the UI each frame which is
 * quite wasteful. While the actual UI updating loop is quite fast rendering
 * without actually needing it is not. So there are multiple things you could do.
 *
 * First is only update on input. This of course is only an option if your
 * application only depends on the UI and does not require any outside calculations.
 * If you actually only update on input make sure to update the UI two times each
 * frame and call `nk_clear` directly after the first pass and only draw in
 * the second pass. In addition it is recommended to also add additional timers
 * to make sure the UI is not drawn more than a fixed number of frames per second.
 *
 * ```c
 * struct nk_context ctx;
 * nk_init_xxx(&ctx, ...);
 * while (1) {
 *     // [...wait for input ]
 *     // [...do two UI passes ...]
 *     do_ui(...)
 *     nk_clear(&ctx);
 *     do_ui(...)
 *     //
 *     // draw
 *     const struct nk_command *cmd = 0;
 *     nk_foreach(cmd, &ctx) {
 *     switch (cmd->type) {
 *     case NK_COMMAND_LINE:
 *         your_draw_line_function(...)
 *         break;
 *     case NK_COMMAND_RECT
 *         your_draw_rect_function(...)
 *         break;
 *     case ...:
 *         //[...]
 *     }
 *     nk_clear(&ctx);
 * }
 * nk_free(&ctx);
 * ```
 *
 * The second probably more applicable trick is to only draw if anything changed.
 * It is not really useful for applications with continuous draw loop but
 * quite useful for desktop applications. To actually get nuklear to only
 * draw on changes you first have to define `NK_ZERO_COMMAND_MEMORY` and
 * allocate a memory buffer that will store each unique drawing output.
 * After each frame you compare the draw command memory inside the library
 * with your allocated buffer by memcmp. If memcmp detects differences
 * you have to copy the command buffer into the allocated buffer
 * and then draw like usual (this example uses fixed memory but you could
 * use dynamically allocated memory).
 *
 * ```c
 * //[... other defines ...]
 * #define NK_ZERO_COMMAND_MEMORY
 * #include "nuklear.h"
 * //
 * // setup context
 * struct nk_context ctx;
 * void *last = calloc(1,64*1024);
 * void *buf = calloc(1,64*1024);
 * nk_init_fixed(&ctx, buf, 64*1024);
 * //
 * // loop
 * while (1) {
 *     // [...input...]
 *     // [...ui...]
 *     void *cmds = nk_buffer_memory(&ctx.memory);
 *     if (memcmp(cmds, last, ctx.memory.allocated)) {
 *         memcpy(last,cmds,ctx.memory.allocated);
 *         const struct nk_command *cmd = 0;
 *         nk_foreach(cmd, &ctx) {
 *             switch (cmd->type) {
 *             case NK_COMMAND_LINE:
 *                 your_draw_line_function(...)
 *                 break;
 *             case NK_COMMAND_RECT
 *                 your_draw_rect_function(...)
 *                 break;
 *             case ...:
 *                 // [...]
 *             }
 *         }
 *     }
 *     nk_clear(&ctx);
 * }
 * nk_free(&ctx);
 * ```
 *
 * Finally while using draw commands makes sense for higher abstracted platforms like
 * X11 and Win32 or drawing libraries it is often desirable to use graphics
 * hardware directly. Therefore it is possible to just define
 * `NK_INCLUDE_VERTEX_BUFFER_OUTPUT` which includes optional vertex output.
 * To access the vertex output you first have to convert all draw commands into
 * vertexes by calling `nk_convert` which takes in your preferred vertex format.
 * After successfully converting all draw commands just iterate over and execute all
 * vertex draw commands:
 *
 * ```c
 * // fill configuration
 * struct your_vertex
 * {
 *     float pos[2]; // important to keep it to 2 floats
 *     float uv[2];
 *     unsigned char col[4];
 * };
 * struct nk_convert_config cfg = {};
 * static const struct nk_draw_vertex_layout_element vertex_layout[] = {
 *     {NK_VERTEX_POSITION, NK_FORMAT_FLOAT, NK_OFFSETOF(struct your_vertex, pos)},
 *     {NK_VERTEX_TEXCOORD, NK_FORMAT_FLOAT, NK_OFFSETOF(struct your_vertex, uv)},
 *     {NK_VERTEX_COLOR, NK_FORMAT_R8G8B8A8, NK_OFFSETOF(struct your_vertex, col)},
 *     {NK_VERTEX_LAYOUT_END}
 * };
 * cfg.shape_AA = NK_ANTI_ALIASING_ON;
 * cfg.line_AA = NK_ANTI_ALIASING_ON;
 * cfg.vertex_layout = vertex_layout;
 * cfg.vertex_size = sizeof(struct your_vertex);
 * cfg.vertex_alignment = NK_ALIGNOF(struct your_vertex);
 * cfg.circle_segment_count = 22;
 * cfg.curve_segment_count = 22;
 * cfg.arc_segment_count = 22;
 * cfg.global_alpha = 1.0f;
 * cfg.tex_null = dev->tex_null;
 * //
 * // setup buffers and convert
 * struct nk_buffer cmds, verts, idx;
 * nk_buffer_init_default(&cmds);
 * nk_buffer_init_default(&verts);
 * nk_buffer_init_default(&idx);
 * nk_convert(&ctx, &cmds, &verts, &idx, &cfg);
 * //
 * // draw
 * nk_draw_foreach(cmd, &ctx, &cmds) {
 * if (!cmd->elem_count) continue;
 *     //[...]
 * }
 * nk_buffer_free(&cms);
 * nk_buffer_free(&verts);
 * nk_buffer_free(&idx);
 * ```
 *
 * # Reference
 * Function            | Description
 * --------------------|-------------------------------------------------------
 * \ref nk__begin       | Returns the first draw command in the context draw command list to be drawn
 * \ref nk__next        | Increments the draw command iterator to the next command inside the context draw command list
 * \ref nk_foreach      | Iterates over each draw command inside the context draw command list
 * \ref nk_convert      | Converts from the abstract draw commands list into a hardware accessible vertex format
 * \ref nk_draw_begin   | Returns the first vertex command in the context vertex draw list to be executed
 * \ref nk__draw_next   | Increments the vertex command iterator to the next command inside the context vertex command
 * list
 * \ref nk__draw_end    | Returns the end of the vertex draw list
 * \ref nk_draw_foreach | Iterates over each vertex draw command inside the vertex draw list
 */

enum nk_anti_aliasing { NK_ANTI_ALIASING_OFF, NK_ANTI_ALIASING_ON };

enum nk_convert_result {
  NK_CONVERT_SUCCESS             = 0,
  NK_CONVERT_INVALID_PARAM       = 1,
  NK_CONVERT_COMMAND_BUFFER_FULL = NK_FLAG(1),
  NK_CONVERT_VERTEX_BUFFER_FULL  = NK_FLAG(2),
  NK_CONVERT_ELEMENT_BUFFER_FULL = NK_FLAG(3)
};

struct nk_draw_null_texture {
  nk_handle      texture; /**!< texture handle to a texture with a white pixel */
  struct nk_vec2 uv;      /**!< coordinates to a white pixel in the texture  */
};

struct nk_convert_config {
  float                       global_alpha;                     /**!< global alpha value */
  enum nk_anti_aliasing       line_AA;                          /**!< line anti-aliasing flag can be turned off if you are tight on memory */
  enum nk_anti_aliasing       shape_AA;                         /**!< shape anti-aliasing flag can be turned off if you are tight on memory */
  unsigned                    circle_segment_count;             /**!< number of segments used for circles: default to 22 */
  unsigned                    arc_segment_count;                /**!< number of segments used for arcs: default to 22 */
  unsigned                    curve_segment_count;              /**!< number of segments used for curves: default to 22 */
  struct nk_draw_null_texture tex_null;                         /**!< handle to texture with a white pixel for shape drawing */
  const struct nk_draw_vertex_layout_element *vertex_layout;    /**!< describes the vertex output format and packing */
  nk_size                                     vertex_size;      /**!< sizeof one vertex for vertex packing */
  nk_size                                     vertex_alignment; /**!< vertex alignment: Can be obtained by NK_ALIGNOF */
};

/**
 * \brief Returns a draw command list iterator to iterate all draw
 * commands accumulated over one frame.
 *
 * \details
 * ```c
 * const struct nk_command* nk__begin(struct nk_context*);
 * ```
 *
 * \param[in] ctx     | must point to an previously initialized `nk_context` struct at the end of a frame
 *
 * \returns draw command pointer pointing to the first command inside the draw command list
 */
NK_API const struct nk_command *
nk__begin(struct nk_context *);

/**
 * \brief Returns draw command pointer pointing to the next command inside the draw command list
 *
 * \details
 * ```c
 * const struct nk_command* nk__next(struct nk_context*, const struct nk_command*);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct at the end of a frame
 * \param[in] cmd     | Must point to an previously a draw command either returned by `nk__begin` or `nk__next`
 *
 * \returns draw command pointer pointing to the next command inside the draw command list
 */
NK_API const struct nk_command *
nk__next(struct nk_context *, const struct nk_command *);

/**
 * \brief Iterates over each draw command inside the context draw command list
 *
 * ```c
 * #define nk_foreach(c, ctx)
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct at the end of a frame
 * \param[in] cmd     | Command pointer initialized to NULL
 */
#define nk_foreach(c, ctx) for ((c) = nk__begin(ctx); (c) != 0; (c) = nk__next(ctx, c))

#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT

/**
 * \brief Converts all internal draw commands into vertex draw commands and fills
 * three buffers with vertexes, vertex draw commands and vertex indices.
 *
 * \details
 * The vertex format as well as some other configuration values have to be
 * configured by filling out a `nk_convert_config` struct.
 *
 * ```c
 * nk_flags nk_convert(struct nk_context *ctx, struct nk_buffer *cmds,
 *     struct nk_buffer *vertices, struct nk_buffer *elements, const struct nk_convert_config*);
 * ```
 *
 * \param[in] ctx      Must point to an previously initialized `nk_context` struct at the end of a frame
 * \param[out] cmds     Must point to a previously initialized buffer to hold converted vertex draw commands
 * \param[out] vertices Must point to a previously initialized buffer to hold all produced vertices
 * \param[out] elements Must point to a previously initialized buffer to hold all produced vertex indices
 * \param[in] config   Must point to a filled out `nk_config` struct to configure the conversion process
 *
 * \returns one of enum nk_convert_result error codes
 *
 * Parameter                       | Description
 * --------------------------------|-----------------------------------------------------------
 * NK_CONVERT_SUCCESS              | Signals a successful draw command to vertex buffer conversion
 * NK_CONVERT_INVALID_PARAM        | An invalid argument was passed in the function call
 * NK_CONVERT_COMMAND_BUFFER_FULL  | The provided buffer for storing draw commands is full or failed to allocate more
 * memory NK_CONVERT_VERTEX_BUFFER_FULL   | The provided buffer for storing vertices is full or failed to allocate more
 * memory NK_CONVERT_ELEMENT_BUFFER_FULL  | The provided buffer for storing indices is full or failed to allocate more
 * memory
 */
NK_API nk_flags
nk_convert(struct nk_context *,
           struct nk_buffer *cmds,
           struct nk_buffer *vertices,
           struct nk_buffer *elements,
           const struct nk_convert_config *);

/**
 * \brief Returns a draw vertex command buffer iterator to iterate over the vertex draw command buffer
 *
 * \details
 * ```c
 * const struct nk_draw_command* nk__draw_begin(const struct nk_context*, const struct nk_buffer*);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct at the end of a frame
 * \param[in] buf     | Must point to an previously by `nk_convert` filled out vertex draw command buffer
 *
 * \returns vertex draw command pointer pointing to the first command inside the vertex draw command buffer
 */
NK_API const struct nk_draw_command *
nk__draw_begin(const struct nk_context *, const struct nk_buffer *);

/**

 * # # nk__draw_end
 * \returns the vertex draw command at the end of the vertex draw command buffer
 *
 * ```c
 * const struct nk_draw_command* nk__draw_end(const struct nk_context *ctx, const struct nk_buffer *buf);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct at the end of a frame
 * \param[in] buf     | Must point to an previously by `nk_convert` filled out vertex draw command buffer
 *
 * \returns vertex draw command pointer pointing to the end of the last vertex draw command inside the vertex draw
 command buffer

 */
NK_API const struct nk_draw_command *
nk__draw_end(const struct nk_context *, const struct nk_buffer *);

/**
 * # # nk__draw_next
 * Increments the vertex draw command buffer iterator
 *
 * ```c
 * const struct nk_draw_command* nk__draw_next(const struct nk_draw_command*, const struct nk_buffer*, const struct
 nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] cmd     | Must point to an previously either by `nk__draw_begin` or `nk__draw_next` returned vertex draw
 command
 * \param[in] buf     | Must point to an previously by `nk_convert` filled out vertex draw command buffer
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct at the end of a frame
 *
 * \returns vertex draw command pointer pointing to the end of the last vertex draw command inside the vertex draw
 command buffer

 */
NK_API const struct nk_draw_command *
nk__draw_next(const struct nk_draw_command *, const struct nk_buffer *, const struct nk_context *);

/**
 * # # nk_draw_foreach
 * Iterates over each vertex draw command inside a vertex draw command buffer
 *
 * ```c
 * #define nk_draw_foreach(cmd,ctx, b)
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] cmd     | `nk_draw_command`iterator set to NULL
 * \param[in] buf     | Must point to an previously by `nk_convert` filled out vertex draw command buffer
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct at the end of a frame
 */

#  define nk_draw_foreach(cmd, ctx, b) \
    for ((cmd) = nk__draw_begin(ctx, b); (cmd) != 0; (cmd) = nk__draw_next(cmd, b, ctx))
#endif

/* =============================================================================
 *
 *                                  WINDOW
 *
 * =============================================================================*/
/**
 * \page Window
 * Windows are the main persistent state used inside nuklear and are life time
 * controlled by simply "retouching" (i.e.\ calling) each window each frame.
 * All widgets inside nuklear can only be added inside the function pair `nk_begin_xxx`
 * and `nk_end`. Calling any widgets outside these two functions will result in an
 * assert in debug or no state change in release mode.<br /><br />
 *
 * Each window holds frame persistent state like position, size, flags, state tables,
 * and some garbage collected internal persistent widget state. Each window
 * is linked into a window stack list which determines the drawing and overlapping
 * order. The topmost window thereby is the currently active window.<br /><br />
 *
 * To change window position inside the stack occurs either automatically by
 * user input by being clicked on or programmatically by calling `nk_window_focus`.
 * Windows by default are visible unless explicitly being defined with flag
 * `NK_WINDOW_HIDDEN`, the user clicked the close button on windows with flag
 * `NK_WINDOW_CLOSABLE` or if a window was explicitly hidden by calling
 * `nk_window_show`. To explicitly close and destroy a window call `nk_window_close`.<br /><br />
 *
 * # Usage
 * To create and keep a window you have to call one of the two `nk_begin_xxx`
 * functions to start window declarations and `nk_end` at the end. Furthermore it
 * is recommended to check the return value of `nk_begin_xxx` and only process
 * widgets inside the window if the value is not 0. Either way you have to call
 * `nk_end` at the end of window declarations. Furthermore, do not attempt to
 * nest `nk_begin_xxx` calls which will hopefully result in an assert or if not
 * in a segmentation fault.
 *
 * ```c
 * if (nk_begin_xxx(...) {
 *     // [... widgets ...]
 * }
 * nk_end(ctx);
 * ```
 *
 * In the grand concept window and widget declarations need to occur after input
 * handling and before drawing to screen. Not doing so can result in higher
 * latency or at worst invalid behavior. Furthermore make sure that `nk_clear`
 * is called at the end of the frame. While nuklear's default platform backends
 * already call `nk_clear` for you if you write your own backend not calling
 * `nk_clear` can cause asserts or even worse undefined behavior.
 *
 * ```c
 * struct nk_context ctx;
 * nk_init_xxx(&ctx, ...);
 * while (1) {
 *     Event evt;
 *     nk_input_begin(&ctx);
 *     while (GetEvent(&evt)) {
 *         if (evt.type == MOUSE_MOVE)
 *             nk_input_motion(&ctx, evt.motion.x, evt.motion.y);
 *         else if (evt.type == [...]) {
 *             nk_input_xxx(...);
 *         }
 *     }
 *     nk_input_end(&ctx);
 *
 *     if (nk_begin_xxx(...) {
 *         //[...]
 *     }
 *     nk_end(ctx);
 *
 *     const struct nk_command *cmd = 0;
 *     nk_foreach(cmd, &ctx) {
 *     case NK_COMMAND_LINE:
 *         your_draw_line_function(...)
 *         break;
 *     case NK_COMMAND_RECT
 *         your_draw_rect_function(...)
 *         break;
 *     case //...:
 *          //[...]
 *     }
 *     nk_clear(&ctx);
 * }
 * nk_free(&ctx);
 * ```
 *
 * # Reference
 * Function                                 | Description
 * -----------------------------------------|----------------------------------------
 * \ref nk_begin                            | Starts a new window; needs to be called every frame for every window (unless hidden) or otherwise the window gets removed
 * \ref nk_begin_titled                     | Extended window start with separated title and identifier to allow multiple windows with same name but not title
 * \ref nk_end                              | Needs to be called at the end of the window building process to process scaling, scrollbars and general cleanup
 *
 * Function                                 | Description
 * -----------------------------------------|----------------------------------------
 * \ref nk_window_find                      | Finds and returns the window with give name
 * \ref nk_window_get_bounds                | Returns a rectangle with screen position and size of the currently processed window.
 * \ref nk_window_get_position              | Returns the position of the currently processed window
 * \ref nk_window_get_size                  | Returns the size with width and height of the currently processed window
 * \ref nk_window_get_width                 | Returns the width of the currently processed window
 * \ref nk_window_get_height                | Returns the height of the currently processed window
 * \ref nk_window_get_panel                 | Returns the underlying panel which contains all processing state of the current window
 * \ref nk_window_get_content_region        | Returns the position and size of the currently visible and non-clipped space inside the currently processed window
 * \ref nk_window_get_content_region_min    | Returns the upper rectangle position of the currently visible and non-clipped space inside the currently processed window
 * \ref nk_window_get_content_region_max    | Returns the upper rectangle position of the currently visible and non-clipped space inside the currently processed window
 * \ref nk_window_get_content_region_size   | Returns the size of the currently visible and non-clipped space inside the currently processed window
 * \ref nk_window_get_canvas                | Returns the draw command buffer. Can be used to draw custom widgets
 * \ref nk_window_get_scroll                | Gets the scroll offset of the current window
 * \ref nk_window_has_focus                 | Returns if the currently processed window is currently active
 * \ref nk_window_is_collapsed              | Returns if the window with given name is currently minimized/collapsed
 * \ref nk_window_is_closed                 | Returns if the currently processed window was closed
 * \ref nk_window_is_hidden                 | Returns if the currently processed window was hidden
 * \ref nk_window_is_active                 | Same as nk_window_has_focus for some reason
 * \ref nk_window_is_hovered                | Returns if the currently processed window is currently being hovered by mouse
 * \ref nk_window_is_any_hovered            | Return if any window currently hovered
 * \ref nk_item_is_any_active               | Returns if any window or widgets is currently hovered or active
 *
 * Function                                 | Description
 * -----------------------------------------|----------------------------------------
 * \ref nk_window_set_bounds                | Updates position and size of the currently processed window
 * \ref nk_window_set_position              | Updates position of the currently process window
 * \ref nk_window_set_size                  | Updates the size of the currently processed window
 * \ref nk_window_set_focus                 | Set the currently processed window as active window
 * \ref nk_window_set_scroll                | Sets the scroll offset of the current window
 *
 * Function                                 | Description
 * -----------------------------------------|----------------------------------------
 * \ref nk_window_close                     | Closes the window with given window name which deletes the window at the end of the frame
 * \ref nk_window_collapse                  | Collapses the window with given window name
 * \ref nk_window_collapse_if               | Collapses the window with given window name if the given condition was met
 * \ref nk_window_show                      | Hides a visible or reshows a hidden window
 * \ref nk_window_show_if                   | Hides/shows a window depending on condition

 * # nk_panel_flags
 * Flag                              | Description
 * ----------------------------------|----------------------------------------
 * NK_WINDOW_BORDER                  | Draws a border around the window to visually separate window from the background
 * NK_WINDOW_MOVABLE                 | The movable flag indicates that a window can be moved by user input or by dragging the window header
 * NK_WINDOW_SCALABLE                | The scalable flag indicates that a window can be scaled by user input by dragging a scaler icon at the button of the window
 * NK_WINDOW_CLOSABLE                | Adds a closable icon into the header
 * NK_WINDOW_MINIMIZABLE             | Adds a minimize icon into the header
 * NK_WINDOW_TITLE                   | Forces a header at the top at the window showing the title
 * NK_WINDOW_SCROLL_AUTO_HIDE        | Automatically hides the window scrollbar if no user interaction: also requires delta time in `nk_context` to be set each frame
 * NK_WINDOW_BACKGROUND              | Always keep window in the background
 * NK_WINDOW_SCALE_LEFT              | Puts window scaler in the left-bottom corner instead right-bottom
 * NK_WINDOW_NO_INPUT                | Prevents window of scaling, moving or getting focus
 * NK_WINDOW_NO_VERTICAL_SCROLLBAR   | Disables vertical scrolling and vertical scrollbar
 * NK_WINDOW_NO_HORIZONTAL_SCROLLBAR | Disables horizontal scrolling and horizontal scrollbar
 * NK_WINDOW_NO_SCROLLBAR            | Disables both vertical and horizontal scrolling
 * NK_WINDOW_CLOSE_BUTTON_HIDES      | Header close button hides the window instead of closing/destroying it
 * NK_WINDOW_NO_NAV                  | Keyboard/gamepad navigation skips the window: it handles those keys itself
 *
 * # nk_collapse_states
 * State           | Description
 * ----------------|-----------------------------------------------------------
 * NK_MINIMIZED| UI section is collapsed and not visible until maximized
 * NK_MAXIMIZED| UI section is extended and visible until minimized
 */

enum nk_panel_flags {
  NK_WINDOW_BORDER             = NK_FLAG(0),
  NK_WINDOW_MOVABLE            = NK_FLAG(1),
  NK_WINDOW_SCALABLE           = NK_FLAG(2),
  NK_WINDOW_CLOSABLE           = NK_FLAG(3),
  NK_WINDOW_MINIMIZABLE        = NK_FLAG(4),
  NK_WINDOW_MAXIMIZABLE        = NK_FLAG(5),
  NK_WINDOW_NO_SCROLLBAR_V     = NK_FLAG(6),
  NK_WINDOW_NO_SCROLLBAR_H     = NK_FLAG(7),
  NK_WINDOW_TITLE              = NK_FLAG(8),
  NK_WINDOW_SCROLL_AUTO_HIDE   = NK_FLAG(9),
  NK_WINDOW_BACKGROUND         = NK_FLAG(10),
  NK_WINDOW_SCALE_LEFT         = NK_FLAG(11),
  NK_WINDOW_NO_INPUT           = NK_FLAG(12),
  NK_WINDOW_CLOSE_BUTTON_HIDES = NK_FLAG(13),
  NK_WINDOW_NO_NAV             = NK_FLAG(14),
  NK_WINDOW_NO_SCROLLBAR       = NK_WINDOW_NO_SCROLLBAR_V | NK_WINDOW_NO_SCROLLBAR_H,
};

/**
 * # # nk_begin
 * Starts a new window; needs to be called every frame for every
 * window (unless hidden) or otherwise the window gets removed.
 * A newly created window takes focus unless it is hidden, minimized, in the
 * background, or marked `NK_WINDOW_NO_INPUT` or `NK_WINDOW_NO_NAV`.
 *
 * ```c
 * nk_bool nk_begin(struct nk_context *ctx, const char *title, struct nk_rect bounds, nk_flags flags);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] title   | Window title and identifier. Needs to be persistent over frames to identify the window
 * \param[in] bounds  | Initial position and window size. However if you do not define `NK_WINDOW_SCALABLE` or
 `NK_WINDOW_MOVABLE` you can set window position and size every frame
 * \param[in] flags   | Window flags defined in the nk_panel_flags section with a number of different window behaviors
 *
 * \returns `true(1)` if the window can be filled up with widgets from this point
 * until `nk_end` or `false(0)` otherwise for example if minimized

 */
NK_API nk_bool
nk_begin(struct nk_context *ctx, const char *title, struct nk_rect bounds, nk_flags flags);

/**
 * # # nk_begin_titled
 * Extended window start with separated title and identifier to allow multiple
 * windows with same title but not name
 *
 * ```c
 * nk_bool nk_begin_titled(struct nk_context *ctx, const char *name, const char *title, struct nk_rect bounds, nk_flags
 flags);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Window identifier. Needs to be persistent over frames to identify the window
 * \param[in] title   | Window title displayed inside header if flag `NK_WINDOW_TITLE` or either `NK_WINDOW_CLOSABLE` or
 `NK_WINDOW_MINIMIZED` was set
 * \param[in] bounds  | Initial position and window size. However if you do not define `NK_WINDOW_SCALABLE` or
 `NK_WINDOW_MOVABLE` you can set window position and size every frame
 * \param[in] flags   | Window flags defined in the nk_panel_flags section with a number of different window behaviors
 *
 * \returns `true(1)` if the window can be filled up with widgets from this point
 * until `nk_end` or `false(0)` otherwise for example if minimized

 */
NK_API nk_bool
nk_begin_titled(struct nk_context *ctx, const char *name, const char *title, struct nk_rect bounds, nk_flags flags);

/**
 * # # nk_end
 * Needs to be called at the end of the window building process to process scaling, scrollbars and general cleanup.
 * All widget calls after this functions will result in asserts or no state changes
 *
 * ```c
 * void nk_end(struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct

 */
NK_API void
nk_end(struct nk_context *ctx);

/**
 * # # nk_window_find
 * Finds and returns a window from passed name
 *
 * ```c
 * struct nk_window *nk_window_find(struct nk_context *ctx, const char *name);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Window identifier
 *
 * \returns a `nk_window` struct pointing to the identified window or NULL if
 * no window with the given name was found
 */
NK_API struct nk_window *
nk_window_find(const struct nk_context *ctx, const char *name);

NK_API void
nk_window_set_maximize_bounds(struct nk_context *ctx, struct nk_rect bounds);

/**
 * # # nk_window_get_bounds
 * \returns a rectangle with screen position and size of the currently processed window
 *
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 * ```c
 * struct nk_rect nk_window_get_bounds(const struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns a `nk_rect` struct with window upper left window position and size

 */
NK_API struct nk_rect
nk_window_get_bounds(const struct nk_context *ctx);

/**
 * # # nk_window_get_position
 * \returns the position of the currently processed window.
 *
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 * ```c
 * struct nk_vec2 nk_window_get_position(const struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns a `nk_vec2` struct with window upper left position

 */
NK_API struct nk_vec2
nk_window_get_position(const struct nk_context *ctx);

/**
 * # # nk_window_get_size
 * \returns the size with width and height of the currently processed window.
 *
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 * ```c
 * struct nk_vec2 nk_window_get_size(const struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns a `nk_vec2` struct with window width and height

 */
NK_API struct nk_vec2
nk_window_get_size(const struct nk_context *ctx);

/**
 * nk_window_get_width
 * \returns the width of the currently processed window.
 *
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 * ```c
 * float nk_window_get_width(const struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns the current window width
 */
NK_API float
nk_window_get_width(const struct nk_context *ctx);

/**
 * # # nk_window_get_height
 * \returns the height of the currently processed window.
 *
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 * ```c
 * float nk_window_get_height(const struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns the current window height

 */
NK_API float
nk_window_get_height(const struct nk_context *ctx);

/**
 * # # nk_window_get_panel
 * \returns the underlying panel which contains all processing state of the current window.
 *
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 * !!! \warning
 *     Do not keep the returned panel pointer around, it is only valid until `nk_end`
 * ```c
 * struct nk_panel* nk_window_get_panel(struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns a pointer to window internal `nk_panel` state.

 */
NK_API struct nk_panel *
nk_window_get_panel(const struct nk_context *ctx);

/**
 * # # nk_window_get_content_region
 * \returns the position and size of the currently visible and non-clipped space
 * inside the currently processed window.
 *
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 *
 * ```c
 * struct nk_rect nk_window_get_content_region(struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns `nk_rect` struct with screen position and size (no scrollbar offset)
 * of the visible space inside the current window

 */
NK_API struct nk_rect
nk_window_get_content_region(const struct nk_context *ctx);

/**
 * # # nk_window_get_content_region_min
 * \returns the upper left position of the currently visible and non-clipped
 * space inside the currently processed window.
 *
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 *
 * ```c
 * struct nk_vec2 nk_window_get_content_region_min(struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * returns `nk_vec2` struct with  upper left screen position (no scrollbar offset)
 * of the visible space inside the current window

 */
NK_API struct nk_vec2
nk_window_get_content_region_min(const struct nk_context *ctx);

/**
 * # # nk_window_get_content_region_max
 * \returns the lower right screen position of the currently visible and
 * non-clipped space inside the currently processed window.
 *
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 *
 * ```c
 * struct nk_vec2 nk_window_get_content_region_max(struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns `nk_vec2` struct with lower right screen position (no scrollbar offset)
 * of the visible space inside the current window

 */
NK_API struct nk_vec2
nk_window_get_content_region_max(const struct nk_context *ctx);

/**
 * # # nk_window_get_content_region_size
 * \returns the size of the currently visible and non-clipped space inside the
 * currently processed window
 *
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 *
 * ```c
 * struct nk_vec2 nk_window_get_content_region_size(struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns `nk_vec2` struct with size the visible space inside the current window

 */
NK_API struct nk_vec2
nk_window_get_content_region_size(const struct nk_context *ctx);

/**
 * # # nk_window_get_canvas
 * \returns the draw command buffer. Can be used to draw custom widgets
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 * !!! \warning
 *     Do not keep the returned command buffer pointer around it is only valid until `nk_end`
 *
 * ```c
 * struct nk_command_buffer* nk_window_get_canvas(struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns a pointer to window internal `nk_command_buffer` struct used as
 * drawing canvas. Can be used to do custom drawing.
 */
NK_API struct nk_command_buffer *
nk_window_get_canvas(const struct nk_context *ctx);

/**
 * # # nk_window_get_scroll
 * Gets the scroll offset for the current window
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 *
 * ```c
 * void nk_window_get_scroll(struct nk_context *ctx, nk_uint *offset_x, nk_uint *offset_y);
 * ```
 *
 * Parameter    | Description
 * -------------|-----------------------------------------------------------
 * \param[in] ctx      | Must point to an previously initialized `nk_context` struct
 * \param[in] offset_x | A pointer to the x offset output (or NULL to ignore)
 * \param[in] offset_y | A pointer to the y offset output (or NULL to ignore)

 */
NK_API void
nk_window_get_scroll(const struct nk_context *ctx, nk_uint *offset_x, nk_uint *offset_y);

/**
 * # # nk_window_has_focus
 * \returns if the currently processed window is currently active
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 * ```c
 * nk_bool nk_window_has_focus(const struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns `false(0)` if current window is not active or `true(1)` if it is

 */
NK_API nk_bool
nk_window_has_focus(const struct nk_context *ctx);

/**
 * # # nk_window_is_hovered
 * Return if the current window is being hovered
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 * ```c
 * nk_bool nk_window_is_hovered(struct nk_context *ctx);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns `true(1)` if current window is hovered or `false(0)` otherwise

 */
NK_API nk_bool
nk_window_is_hovered(const struct nk_context *ctx);

/**
 * # # nk_window_is_collapsed
 * \returns if the window with given name is currently minimized/collapsed
 * ```c
 * nk_bool nk_window_is_collapsed(struct nk_context *ctx, const char *name);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of window you want to check if it is collapsed
 *
 * \returns `true(1)` if current window is minimized and `false(0)` if window not
 * found or is not minimized

 */
NK_API nk_bool
nk_window_is_collapsed(const struct nk_context *ctx, const char *name);

/**
 * # # nk_window_is_closed
 * \returns if the window with given name was closed by calling `nk_close`
 * ```c
 * nk_bool nk_window_is_closed(struct nk_context *ctx, const char *name);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of window you want to check if it is closed
 *
 * \returns `true(1)` if current window was closed or `false(0)` window not found or not closed

 */
NK_API nk_bool
nk_window_is_closed(const struct nk_context *ctx, const char *name);

/**
 * # # nk_window_is_hidden
 * \returns if the window with given name is hidden
 * ```c
 * nk_bool nk_window_is_hidden(struct nk_context *ctx, const char *name);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of window you want to check if it is hidden
 *
 * \returns `true(1)` if current window is hidden or `false(0)` window not found or visible

 */
NK_API nk_bool
nk_window_is_hidden(const struct nk_context *ctx, const char *name);

/**
 * # # nk_window_is_active
 * Same as nk_window_has_focus for some reason
 * ```c
 * nk_bool nk_window_is_active(struct nk_context *ctx, const char *name);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of window you want to check if it is active
 *
 * \returns `true(1)` if current window is active or `false(0)` window not found or not active
 */
NK_API nk_bool
nk_window_is_active(const struct nk_context *ctx, const char *name);

/**
 * # # nk_window_is_any_hovered
 * \returns if the any window is being hovered
 * ```c
 * nk_bool nk_window_is_any_hovered(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns `true(1)` if any window is hovered or `false(0)` otherwise
 */
NK_API nk_bool
nk_window_is_any_hovered(const struct nk_context *ctx);

/**
 * # # nk_item_is_any_active
 * \returns if the any window is being hovered or any widget is currently active.
 * Can be used to decide if input should be processed by UI or your specific input handling.
 * Example could be UI and 3D camera to move inside a 3D space.
 * ```c
 * nk_bool nk_item_is_any_active(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 *
 * \returns `true(1)` if any window is hovered or any item is active or `false(0)` otherwise

 */
NK_API nk_bool
nk_item_is_any_active(const struct nk_context *ctx);

/**
 * # # nk_window_set_bounds
 * Updates position and size of window with passed in name
 * ```c
 * void nk_window_set_bounds(struct nk_context*, const char *name, struct nk_rect bounds);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of the window to modify both position and size
 * \param[in] bounds  | Must point to a `nk_rect` struct with the new position and size

 */
NK_API void
nk_window_set_bounds(struct nk_context *ctx, const char *name, struct nk_rect bounds);

/**
 * # # nk_window_set_position
 * Updates position of window with passed name
 * ```c
 * void nk_window_set_position(struct nk_context*, const char *name, struct nk_vec2 pos);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of the window to modify both position
 * \param[in] pos     | Must point to a `nk_vec2` struct with the new position

 */
NK_API void
nk_window_set_position(struct nk_context *ctx, const char *name, struct nk_vec2 pos);

/**
 * # # nk_window_set_size
 * Updates size of window with passed in name
 * ```c
 * void nk_window_set_size(struct nk_context*, const char *name, struct nk_vec2);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of the window to modify both window size
 * \param[in] size    | Must point to a `nk_vec2` struct with new window size

 */
NK_API void
nk_window_set_size(struct nk_context *ctx, const char *name, struct nk_vec2 size);

/**
 * # # nk_window_set_focus
 * Sets the window with given name as active
 * ```c
 * void nk_window_set_focus(struct nk_context*, const char *name);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of the window to set focus on

 */
NK_API void
nk_window_set_focus(struct nk_context *ctx, const char *name);

/**
 * # # nk_window_set_scroll
 * Sets the scroll offset for the current window
 * !!! \warning
 *     Only call this function between calls `nk_begin_xxx` and `nk_end`
 *
 * ```c
 * void nk_window_set_scroll(struct nk_context *ctx, nk_uint offset_x, nk_uint offset_y);
 * ```
 *
 * Parameter    | Description
 * -------------|-----------------------------------------------------------
 * \param[in] ctx      | Must point to an previously initialized `nk_context` struct
 * \param[in] offset_x | The x offset to scroll to
 * \param[in] offset_y | The y offset to scroll to

 */
NK_API void
nk_window_set_scroll(struct nk_context *ctx, nk_uint offset_x, nk_uint offset_y);

/**
 * # # nk_window_close
 * Closes a window and marks it for being freed at the end of the frame
 * ```c
 * void nk_window_close(struct nk_context *ctx, const char *name);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of the window to close

 */
NK_API void
nk_window_close(struct nk_context *ctx, const char *name);

/**
 * # # nk_window_collapse
 * Updates collapse state of a window with given name
 * ```c
 * void nk_window_collapse(struct nk_context*, const char *name, enum nk_collapse_states state);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of the window to close
 * \param[in] state   | value out of nk_collapse_states section

 */
NK_API void
nk_window_collapse(struct nk_context *ctx, const char *name, enum nk_collapse_states state);

/**
 * # # nk_window_collapse_if
 * Updates collapse state of a window with given name if given condition is met
 * ```c
 * void nk_window_collapse_if(struct nk_context*, const char *name, enum nk_collapse_states, int cond);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of the window to either collapse or maximize
 * \param[in] state   | value out of nk_collapse_states section the window should be put into
 * \param[in] cond    | condition that has to be met to actually commit the collapse state change

 */
NK_API void
nk_window_collapse_if(struct nk_context *ctx, const char *name, enum nk_collapse_states state, int cond);

/**
 * # # nk_window_show
 * Updates visibility for the named window. A hidden window takes focus when shown
 * if it meets the focus conditions of `nk_begin`.
 * ```c
 * void nk_window_show(struct nk_context*, const char *name, enum nk_show_states);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of the window to either collapse or maximize
 * \param[in] state   | state with either visible or hidden to modify the window with
 */
NK_API void
nk_window_show(struct nk_context *ctx, const char *name, enum nk_show_states state);

/**
 * # # nk_window_show_if
 * Updates visibility state of a window with given name if a given condition is met
 * ```c
 * void nk_window_show_if(struct nk_context*, const char *name, enum nk_show_states, int cond);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] name    | Identifier of the window to either hide or show
 * \param[in] state   | state with either visible or hidden to modify the window with
 * \param[in] cond    | condition that has to be met to actually commit the visibility state change

 */
NK_API void
nk_window_show_if(struct nk_context *ctx, const char *name, enum nk_show_states state, int cond);

/**
 * # # nk_window_show_if
 * Line for visual separation. Draws a line with thickness determined by the current row height.
 * ```c
 * void nk_rule_horizontal(struct nk_context *ctx, struct nk_color color, nk_bool rounding)
 * ```
 *
 * Parameter       | Description
 * ----------------|-------------------------------------------------------
 * \param[in] ctx         | Must point to an previously initialized `nk_context` struct
 * \param[in] color       | Color of the horizontal line
 * \param[in] rounding    | Whether or not to make the line round
 */
NK_API void
nk_rule_horizontal(struct nk_context *ctx, struct nk_color color, nk_bool rounding);

/* =============================================================================
 *
 *                                  LAYOUT
 *
 * =============================================================================*/
/**
 * \page Layouting
 * Layouting in general describes placing widget inside a window with position and size.
 * While in this particular implementation there are five different APIs for layouting
 * each with different trade offs between control and ease of use. <br /><br />
 *
 * All layouting methods in this library are based around the concept of a row.
 * A row has a height the window content grows by and a number of columns and each
 * layouting method specifies how each widget is placed inside the row.
 * After a row has been allocated by calling a layouting functions and then
 * filled with widgets will advance an internal pointer over the allocated row. <br /><br />
 *
 * To actually define a layout you just call the appropriate layouting function
 * and each subsequent widget call will place the widget as specified. Important
 * here is that if you define more widgets then columns defined inside the layout
 * functions it will allocate the next row without you having to make another layouting call. <br /><br />
 *
 * Biggest limitation with using all these APIs outside the `nk_layout_space_xxx` API
 * is that you have to define the row height for each. However the row height
 * often depends on the height of the font. <br /><br />
 *
 * To fix that internally nuklear uses a minimum row height that is set to the
 * height plus padding of currently active font and overwrites the row height
 * value if zero. <br /><br />
 *
 * If you manually want to change the minimum row height then
 * use nk_layout_set_min_row_height, and use nk_layout_reset_min_row_height to
 * reset it back to be derived from font height. <br /><br />
 *
 * Also if you change the font in nuklear it will automatically change the minimum
 * row height for you and. This means if you change the font but still want
 * a minimum row height smaller than the font you have to repush your value. <br /><br />
 *
 * For actually more advanced UI I would even recommend using the `nk_layout_space_xxx`
 * layouting method in combination with a cassowary constraint solver (there are
 * some versions on github with permissive license model) to take over all control over widget
 * layouting yourself. However for quick and dirty layouting using all the other layouting
 * functions should be fine.
 *
 * # Usage
 * 1. __nk_layout_row_dynamic__<br /><br />
 *    The easiest layouting function is `nk_layout_row_dynamic`. It provides each
 *    widgets with same horizontal space inside the row and dynamically grows
 *    if the owning window grows in width. So the number of columns dictates
 *    the size of each widget dynamically by formula:
 *
 *    ```c
 *    widget_width = (window_width - padding - spacing) * (1/column_count)
 *    ```
 *
 *    Just like all other layouting APIs if you define more widget than columns this
 *    library will allocate a new row and keep all layouting parameters previously
 *    defined.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // first row with height: 30 composed of two widgets
 *        nk_layout_row_dynamic(&ctx, 30, 2);
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // second row with same parameter as defined above
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // third row uses 0 for height which will use auto layouting
 *        nk_layout_row_dynamic(&ctx, 0, 2);
 *        nk_widget(...);
 *        nk_widget(...);
 *    }
 *    nk_end(...);
 *    ```
 *
 * 2. __nk_layout_row_static__<br /><br />
 *    Another easy layouting function is `nk_layout_row_static`. It provides each
 *    widget with same horizontal pixel width inside the row and does not grow
 *    if the owning window scales smaller or bigger.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // first row with height: 30 composed of two widgets with width: 80
 *        nk_layout_row_static(&ctx, 30, 80, 2);
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // second row with same parameter as defined above
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // third row uses 0 for height which will use auto layouting
 *        nk_layout_row_static(&ctx, 0, 80, 2);
 *        nk_widget(...);
 *        nk_widget(...);
 *    }
 *    nk_end(...);
 *    ```
 *
 * 3. __nk_layout_row_xxx__<br /><br />
 *    A little bit more advanced layouting API are functions `nk_layout_row_begin`,
 *    `nk_layout_row_push` and `nk_layout_row_end`. They allow to directly
 *    specify each column pixel or window ratio in a row. It supports either
 *    directly setting per column pixel width or widget window ratio but not
 *    both. Furthermore it is a immediate mode API so each value is directly
 *    pushed before calling a widget. Therefore the layout is not automatically
 *    repeating like the last two layouting functions.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // first row with height: 25 composed of two widgets with width 60 and 40
 *        nk_layout_row_begin(ctx, NK_STATIC, 25, 2);
 *        nk_layout_row_push(ctx, 60);
 *        nk_widget(...);
 *        nk_layout_row_push(ctx, 40);
 *        nk_widget(...);
 *        nk_layout_row_end(ctx);
 *        //
 *        // second row with height: 25 composed of two widgets with window ratio 0.25 and 0.75
 *        nk_layout_row_begin(ctx, NK_DYNAMIC, 25, 2);
 *        nk_layout_row_push(ctx, 0.25f);
 *        nk_widget(...);
 *        nk_layout_row_push(ctx, 0.75f);
 *        nk_widget(...);
 *        nk_layout_row_end(ctx);
 *        //
 *        // third row with auto generated height: composed of two widgets with window ratio 0.25 and 0.75
 *        nk_layout_row_begin(ctx, NK_DYNAMIC, 0, 2);
 *        nk_layout_row_push(ctx, 0.25f);
 *        nk_widget(...);
 *        nk_layout_row_push(ctx, 0.75f);
 *        nk_widget(...);
 *        nk_layout_row_end(ctx);
 *    }
 *    nk_end(...);
 *    ```
 *
 * 4. __nk_layout_row__<br /><br />
 *    The array counterpart to API nk_layout_row_xxx is the single nk_layout_row
 *    functions. Instead of pushing either pixel or window ratio for every widget
 *    it allows to define it by array. The trade of for less control is that
 *    `nk_layout_row` is automatically repeating. Otherwise the behavior is the
 *    same.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // two rows with height: 30 composed of two widgets with width 60 and 40
 *        const float ratio[] = {60,40};
 *        nk_layout_row(ctx, NK_STATIC, 30, 2, ratio);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // two rows with height: 30 composed of two widgets with window ratio 0.25 and 0.75
 *        const float ratio[] = {0.25, 0.75};
 *        nk_layout_row(ctx, NK_DYNAMIC, 30, 2, ratio);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // two rows with auto generated height composed of two widgets with window ratio 0.25 and 0.75
 *        const float ratio[] = {0.25, 0.75};
 *        nk_layout_row(ctx, NK_DYNAMIC, 30, 2, ratio);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *    }
 *    nk_end(...);
 *    ```
 *
 * 5. __nk_layout_row_template_xxx__<br /><br />
 *    The most complex and second most flexible API is a simplified flexbox version without
 *    line wrapping and weights for dynamic widgets. It is an immediate mode API but
 *    unlike `nk_layout_row_xxx` it has auto repeat behavior and needs to be called
 *    before calling the templated widgets.
 *    The row template layout has three different per widget size specifier. The first
 *    one is the `nk_layout_row_template_push_static`  with fixed widget pixel width.
 *    They do not grow if the row grows and will always stay the same.
 *    The second size specifier is `nk_layout_row_template_push_variable`
 *    which defines a minimum widget size but it also can grow if more space is available
 *    not taken by other widgets.
 *    Finally there are dynamic widgets with `nk_layout_row_template_push_dynamic`
 *    which are completely flexible and unlike variable widgets can even shrink
 *    to zero if not enough space is provided.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // two rows with height: 30 composed of three widgets
 *        nk_layout_row_template_begin(ctx, 30);
 *        nk_layout_row_template_push_dynamic(ctx);
 *        nk_layout_row_template_push_variable(ctx, 80);
 *        nk_layout_row_template_push_static(ctx, 80);
 *        nk_layout_row_template_end(ctx);
 *                        //
 *                        // first row
 *        nk_widget(...); // dynamic widget can go to zero if not enough space
 *        nk_widget(...); // variable widget with min 80 pixel but can grow bigger if enough space
 *        nk_widget(...); // static widget with fixed 80 pixel width
 *                        //
 *                        // second row same layout
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *    }
 *    nk_end(...);
 *    ```
 *
 * 6. __nk_layout_space_xxx__<br /><br />
 *    Finally the most flexible API directly allows you to place widgets inside the
 *    window. The space layout API is an immediate mode API which does not support
 *    row auto repeat and directly sets position and size of a widget. Position
 *    and size hereby can be either specified as ratio of allocated space or
 *    allocated space local position and pixel size. Since this API is quite
 *    powerful there are a number of utility functions to get the available space
 *    and convert between local allocated space and screen space.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // static row with height: 500 (you can set column count to INT_MAX if you don't want to be bothered)
 *        nk_layout_space_begin(ctx, NK_STATIC, 500, INT_MAX);
 *        nk_layout_space_push(ctx, nk_rect(0,0,150,200));
 *        nk_widget(...);
 *        nk_layout_space_push(ctx, nk_rect(200,200,100,200));
 *        nk_widget(...);
 *        nk_layout_space_end(ctx);
 *        //
 *        // dynamic row with height: 500 (you can set column count to INT_MAX if you don't want to be bothered)
 *        nk_layout_space_begin(ctx, NK_DYNAMIC, 500, INT_MAX);
 *        nk_layout_space_push(ctx, nk_rect(0.5,0.5,0.1,0.1));
 *        nk_widget(...);
 *        nk_layout_space_push(ctx, nk_rect(0.7,0.6,0.1,0.1));
 *        nk_widget(...);
 *    }
 *    nk_end(...);
 *    ```
 *
 * # Reference
 * Function                                     | Description
 * ---------------------------------------------|------------------------------------
 * \ref nk_layout_set_min_row_height            | Set the currently used minimum row height to a specified value
 * \ref nk_layout_reset_min_row_height          | Resets the currently used minimum row height to font height
 * \ref nk_layout_widget_bounds                 | Calculates current width a static layout row can fit inside a window
 * \ref nk_layout_ratio_from_pixel              | Utility functions to calculate window ratio from pixel size
 * \ref nk_layout_row_dynamic                   | Current layout is divided into n same sized growing columns
 * \ref nk_layout_row_static                    | Current layout is divided into n same fixed sized columns
 * \ref nk_layout_row_begin                     | Starts a new row with given height and number of columns
 * \ref nk_layout_row_push                      | Pushes another column with given size or window ratio
 * \ref nk_layout_row_end                       | Finished previously started row
 * \ref nk_layout_row                           | Specifies row columns in array as either window ratio or size
 * \ref nk_layout_row_template_begin            | Begins the row template declaration
 * \ref nk_layout_row_template_push_dynamic     | Adds a dynamic column that dynamically grows and can go to zero if not
 * enough space
 * \ref nk_layout_row_template_push_variable    | Adds a variable column that dynamically grows but does not shrink
 * below specified pixel width
 * \ref nk_layout_row_template_push_static      | Adds a static column that does not grow and will always have the same
 * size
 * \ref nk_layout_row_template_end              | Marks the end of the row template
 * \ref nk_layout_space_begin                   | Begins a new layouting space that allows to specify each widgets
 * position and size
 * \ref nk_layout_space_push                    | Pushes position and size of the next widget in own coordinate space
 * either as pixel or ratio
 * \ref nk_layout_space_end                     | Marks the end of the layouting space
 * \ref nk_layout_space_bounds                  | Callable after nk_layout_space_begin and returns total space allocated
 * \ref nk_layout_space_to_screen               | Converts vector from nk_layout_space coordinate space into screen
 * space
 * \ref nk_layout_space_to_local                | Converts vector from screen space into nk_layout_space coordinates
 * \ref nk_layout_space_rect_to_screen          | Converts rectangle from nk_layout_space coordinate space into screen
 * space
 * \ref nk_layout_space_rect_to_local           | Converts rectangle from screen space into nk_layout_space coordinates
 */

enum nk_widget_align {
  NK_WIDGET_ALIGN_LEFT     = 0x01,
  NK_WIDGET_ALIGN_CENTERED = 0x02,
  NK_WIDGET_ALIGN_RIGHT    = 0x04,
  NK_WIDGET_ALIGN_TOP      = 0x08,
  NK_WIDGET_ALIGN_MIDDLE   = 0x10,
  NK_WIDGET_ALIGN_BOTTOM   = 0x20
};

enum nk_widget_alignment {
  NK_WIDGET_LEFT     = NK_WIDGET_ALIGN_MIDDLE | NK_WIDGET_ALIGN_LEFT,
  NK_WIDGET_CENTERED = NK_WIDGET_ALIGN_MIDDLE | NK_WIDGET_ALIGN_CENTERED,
  NK_WIDGET_RIGHT    = NK_WIDGET_ALIGN_MIDDLE | NK_WIDGET_ALIGN_RIGHT
};

/**
 * Sets the currently used minimum row height.
 * !!! \warning
 *     The passed height needs to include both your preferred row height
 *     as well as padding. No internal padding is added.
 *
 * ```c
 * void nk_layout_set_min_row_height(struct nk_context*, float height);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] height  | New minimum row height to be used for auto generating the row height
 */
NK_API void
nk_layout_set_min_row_height(struct nk_context *, float height);

/**
 * Reset the currently used minimum row height back to `font_height + text_padding + padding`
 * ```c
 * void nk_layout_reset_min_row_height(struct nk_context*);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 */
NK_API void
nk_layout_reset_min_row_height(struct nk_context *);

/**
 * \brief Returns the width of the next row allocate by one of the layouting functions
 *
 * \details
 * ```c
 * struct nk_rect nk_layout_widget_bounds(struct nk_context*);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 *
 * \return `nk_rect` with both position and size of the next row
 */
NK_API struct nk_rect
nk_layout_widget_bounds(const struct nk_context *ctx);

/**
 * \brief Utility functions to calculate window ratio from pixel size
 *
 * \details
 * ```c
 * float nk_layout_ratio_from_pixel(struct nk_context*, float pixel_width);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] pixel   | Pixel_width to convert to window ratio
 *
 * \returns `nk_rect` with both position and size of the next row
 */
NK_API float
nk_layout_ratio_from_pixel(const struct nk_context *ctx, float pixel_width);

/**
 * \brief Sets current row layout to share horizontal space
 * between @cols number of widgets evenly. Once called all subsequent widget
 * calls greater than @cols will allocate a new row with same layout.
 *
 * \details
 * ```c
 * void nk_layout_row_dynamic(struct nk_context *ctx, float height, int cols);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 * \param[in] columns | Number of widget inside row
 */
NK_API void
nk_layout_row_dynamic(struct nk_context *ctx, float height, int cols);

/**
 * \brief Sets current row layout to fill @cols number of widgets
 * in row with same @item_width horizontal size. Once called all subsequent widget
 * calls greater than @cols will allocate a new row with same layout.
 *
 * \details
 * ```c
 * void nk_layout_row_static(struct nk_context *ctx, float height, int item_width, int cols);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 * \param[in] width   | Holds pixel width of each widget in the row
 * \param[in] columns | Number of widget inside row
 */
NK_API void
nk_layout_row_static(struct nk_context *ctx, float height, int item_width, int cols);

/**
 * \brief Starts a new dynamic or fixed row with given height and columns.
 *
 * \details
 * ```c
 * void nk_layout_row_begin(struct nk_context *ctx, enum nk_layout_format fmt, float row_height, int cols);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] fmt     | either `NK_DYNAMIC` for window ratio or `NK_STATIC` for fixed size columns
 * \param[in] height  | holds height of each widget in row or zero for auto layouting
 * \param[in] columns | Number of widget inside row
 */
NK_API void
nk_layout_row_begin(struct nk_context *ctx, enum nk_layout_format fmt, float row_height, int cols);

/**
 * \breif Specifies either window ratio or width of a single column
 *
 * \details
 * ```c
 * void nk_layout_row_push(struct nk_context*, float value);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] value   | either a window ratio or fixed width depending on @fmt in previous `nk_layout_row_begin` call
 */
NK_API void
nk_layout_row_push(struct nk_context *, float value);

/**
 * \brief Finished previously started row
 *
 * \details
 * ```c
 * void nk_layout_row_end(struct nk_context*);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 */
NK_API void
nk_layout_row_end(struct nk_context *);

/**
 * \brief Specifies row columns in array as either window ratio or size
 *
 * \details
 * ```c
 * void nk_layout_row(struct nk_context*, enum nk_layout_format, float height, int cols, const float *ratio);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] fmt     | Either `NK_DYNAMIC` for window ratio or `NK_STATIC` for fixed size columns
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 * \param[in] columns | Number of widget inside row
 */
NK_API void
nk_layout_row(struct nk_context *, enum nk_layout_format, float height, int cols, const float *ratio);

/**
 * # # nk_layout_row_template_begin
 * Begins the row template declaration
 * ```c
 * void nk_layout_row_template_begin(struct nk_context*, float row_height);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 */
NK_API void
nk_layout_row_template_begin(struct nk_context *, float row_height);

/**
 * # # nk_layout_row_template_push_dynamic
 * Adds a dynamic column that dynamically grows and can go to zero if not enough space
 * ```c
 * void nk_layout_row_template_push_dynamic(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 */
NK_API void
nk_layout_row_template_push_dynamic(struct nk_context *);

/**
 * # # nk_layout_row_template_push_variable
 * Adds a variable column that dynamically grows but does not shrink below specified pixel width
 * ```c
 * void nk_layout_row_template_push_variable(struct nk_context*, float min_width);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] width   | Holds the minimum pixel width the next column must always be
 */
NK_API void
nk_layout_row_template_push_variable(struct nk_context *, float min_width);

/**
 * # # nk_layout_row_template_push_static
 * Adds a static column that does not grow and will always have the same size
 * ```c
 * void nk_layout_row_template_push_static(struct nk_context*, float width);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] width   | Holds the absolute pixel width value the next column must be
 */
NK_API void
nk_layout_row_template_push_static(struct nk_context *, float width);

/**
 * # # nk_layout_row_template_end
 * Marks the end of the row template
 * ```c
 * void nk_layout_row_template_end(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 */
NK_API void
nk_layout_row_template_end(struct nk_context *);

/**
 * # # nk_layout_space_begin
 * Begins a new layouting space that allows to specify each widgets position and size.
 * ```c
 * void nk_layout_space_begin(struct nk_context*, enum nk_layout_format, float height, int widget_count);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] fmt     | Either `NK_DYNAMIC` for window ratio or `NK_STATIC` for fixed size columns
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 * \param[in] columns | Number of widgets inside row
 */
NK_API void
nk_layout_space_begin(struct nk_context *, enum nk_layout_format, float height, int widget_count);

/**
 * # # nk_layout_space_push
 * Pushes position and size of the next widget in own coordinate space either as pixel or ratio
 * ```c
 * void nk_layout_space_push(struct nk_context *ctx, struct nk_rect bounds);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 * \param[in] bounds  | Position and size in laoyut space local coordinates
 */
NK_API void
nk_layout_space_push(struct nk_context *, struct nk_rect bounds);

/**
 * # # nk_layout_space_end
 * Marks the end of the layout space
 * ```c
 * void nk_layout_space_end(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 */
NK_API void
nk_layout_space_end(struct nk_context *);

/**
 * # # nk_layout_space_bounds
 * Utility function to calculate total space allocated for `nk_layout_space`
 * ```c
 * struct nk_rect nk_layout_space_bounds(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 *
 * \returns `nk_rect` holding the total space allocated
 */
NK_API struct nk_rect
nk_layout_space_bounds(const struct nk_context *ctx);

/**
 * # # nk_layout_space_to_screen
 * Converts vector from nk_layout_space coordinate space into screen space
 * ```c
 * struct nk_vec2 nk_layout_space_to_screen(struct nk_context*, struct nk_vec2);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 * \param[in] vec     | Position to convert from layout space into screen coordinate space
 *
 * \returns transformed `nk_vec2` in screen space coordinates
 */
NK_API struct nk_vec2
nk_layout_space_to_screen(const struct nk_context *ctx, struct nk_vec2 vec);

/**
 * # # nk_layout_space_to_local
 * Converts vector from layout space into screen space
 * ```c
 * struct nk_vec2 nk_layout_space_to_local(struct nk_context*, struct nk_vec2);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 * \param[in] vec     | Position to convert from screen space into layout coordinate space
 *
 * \returns transformed `nk_vec2` in layout space coordinates
 */
NK_API struct nk_vec2
nk_layout_space_to_local(const struct nk_context *ctx, struct nk_vec2 vec);

/**
 * # # nk_layout_space_rect_to_screen
 * Converts rectangle from screen space into layout space
 * ```c
 * struct nk_rect nk_layout_space_rect_to_screen(struct nk_context*, struct nk_rect);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 * \param[in] bounds  | Rectangle to convert from layout space into screen space
 *
 * \returns transformed `nk_rect` in screen space coordinates
 */
NK_API struct nk_rect
nk_layout_space_rect_to_screen(const struct nk_context *ctx, struct nk_rect bounds);

/**
 * # # nk_layout_space_rect_to_local
 * Converts rectangle from layout space into screen space
 * ```c
 * struct nk_rect nk_layout_space_rect_to_local(struct nk_context*, struct nk_rect);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 * \param[in] bounds  | Rectangle to convert from layout space into screen space
 *
 * \returns transformed `nk_rect` in layout space coordinates
 */
NK_API struct nk_rect
nk_layout_space_rect_to_local(const struct nk_context *ctx, struct nk_rect bounds);

/**
 * # # nk_spacer
 * Spacer is a dummy widget that consumes space as usual but doesn't draw anything
 * ```c
 * void nk_spacer(struct nk_context* );
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 *
 */
NK_API void
nk_spacer(struct nk_context *ctx);

NK_API float
nk_layout_get_remaining_height(const struct nk_context *ctx);

/* =============================================================================
 *
 *                                  GROUP
 *
 * =============================================================================*/
/**
 * \page Groups
 * Groups are basically windows inside windows. They allow to subdivide space
 * in a window to layout widgets as a group. Almost all more complex widget
 * layouting requirements can be solved using groups and basic layouting
 * fuctionality. Groups just like windows are identified by an unique name and
 * internally keep track of scrollbar offsets by default. However additional
 * versions are provided to directly manage the scrollbar.
 *
 * # Usage
 * To create a group you have to call one of the three `nk_group_begin_xxx`
 * functions to start group declarations and `nk_group_end` at the end. Furthermore it
 * is required to check the return value of `nk_group_begin_xxx` and only process
 * widgets inside the window if the value is not 0.
 * Nesting groups is possible and even encouraged since many layouting schemes
 * can only be achieved by nesting. Groups, unlike windows, need `nk_group_end`
 * to be only called if the corresponding `nk_group_begin_xxx` call does not return 0:
 *
 * ```c
 * if (nk_group_begin_xxx(ctx, ...) {
 *     // [... widgets ...]
 *     nk_group_end(ctx);
 * }
 * ```
 *
 * In the grand concept groups can be called after starting a window
 * with `nk_begin_xxx` and before calling `nk_end`:
 *
 * ```c
 * struct nk_context ctx;
 * nk_init_xxx(&ctx, ...);
 * while (1) {
 *     // Input
 *     Event evt;
 *     nk_input_begin(&ctx);
 *     while (GetEvent(&evt)) {
 *         if (evt.type == MOUSE_MOVE)
 *             nk_input_motion(&ctx, evt.motion.x, evt.motion.y);
 *         else if (evt.type == [...]) {
 *             nk_input_xxx(...);
 *         }
 *     }
 *     nk_input_end(&ctx);
 *     //
 *     // Window
 *     if (nk_begin_xxx(...) {
 *         // [...widgets...]
 *         nk_layout_row_dynamic(...);
 *         if (nk_group_begin_xxx(ctx, ...) {
 *             //[... widgets ...]
 *             nk_group_end(ctx);
 *         }
 *     }
 *     nk_end(ctx);
 *     //
 *     // Draw
 *     const struct nk_command *cmd = 0;
 *     nk_foreach(cmd, &ctx) {
 *     switch (cmd->type) {
 *     case NK_COMMAND_LINE:
 *         your_draw_line_function(...)
 *         break;
 *     case NK_COMMAND_RECT
 *         your_draw_rect_function(...)
 *         break;
 *     case ...:
 *         // [...]
 *     }
 *     nk_clear(&ctx);
 * }
 * nk_free(&ctx);
 * ```
 * # Reference
 * Function                        | Description
 * --------------------------------|-------------------------------------------
 * \ref nk_group_begin                  | Start a new group with internal scrollbar handling
 * \ref nk_group_begin_titled           | Start a new group with separated name and title and internal scrollbar
 * handling
 * \ref nk_group_end                    | Ends a group. Should only be called if nk_group_begin returned non-zero
 * \ref nk_group_scrolled_offset_begin  | Start a new group with manual separated handling of scrollbar x- and y-offset
 * \ref nk_group_scrolled_begin         | Start a new group with manual scrollbar handling
 * \ref nk_group_scrolled_end           | Ends a group with manual scrollbar handling. Should only be called if
 * nk_group_begin returned non-zero
 * \ref nk_group_get_scroll             | Gets the scroll offset for the given group
 * \ref nk_group_set_scroll             | Sets the scroll offset for the given group
 */

/**
 * \brief Starts a new widget group. Requires a previous layouting function to specify a pos/size.
 * ```c
 * nk_bool nk_group_begin(struct nk_context*, const char *title, nk_flags);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] title   | Must be an unique identifier for this group that is also used for the group header
 * \param[in] flags   | Window flags defined in the nk_panel_flags section with a number of different group behaviors
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
NK_API nk_bool
nk_group_begin(struct nk_context *, const char *title, nk_flags);

/**
 * \brief Starts a new widget group. Requires a previous layouting function to specify a pos/size.
 * ```c
 * nk_bool nk_group_begin_titled(struct nk_context*, const char *name, const char *title, nk_flags);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] id      | Must be an unique identifier for this group
 * \param[in] title   | Group header title
 * \param[in] flags   | Window flags defined in the nk_panel_flags section with a number of different group behaviors
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
NK_API nk_bool
nk_group_begin_titled(struct nk_context *, const char *name, const char *title, nk_flags);

/**
 * # # nk_group_end
 * Ends a widget group
 * ```c
 * void nk_group_end(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 */
NK_API void
nk_group_end(struct nk_context *);

/**
 * # # nk_group_scrolled_offset_begin
 * starts a new widget group. requires a previous layouting function to specify
 * a size. Does not keep track of scrollbar.
 * ```c
 * nk_bool nk_group_scrolled_offset_begin(struct nk_context*, nk_uint *x_offset, nk_uint *y_offset, nk_uint *prev_max_x,
 * nk_uint *prev_max_y, nk_uint *scroll_flags, const char *title, nk_flags flags);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] x_offset| Scrollbar x-offset to offset all widgets inside the group horizontally.
 * \param[in] y_offset| Scrollbar y-offset to offset all widgets inside the group vertically
 * \param[in] prev_max_x|
 * \param[in] prev_max_y|
 * \param[in] scroll_flags|
 * \param[in] title   | Window unique group title used to both identify and display in the group header
 * \param[in] flags   | Window flags from the nk_panel_flags section
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
NK_API nk_bool
nk_group_scrolled_offset_begin(struct nk_context *,
                               nk_uint    *x_offset,
                               nk_uint    *y_offset,
                               nk_uint    *prev_max_x,
                               nk_uint    *prev_max_y,
                               nk_uint    *scroll_flags,
                               const char *title,
                               nk_flags    flags);

/**
 * # # nk_group_scrolled_begin
 * Starts a new widget group. requires a previous
 * layouting function to specify a size. Does not keep track of scrollbar.
 * ```c
 * nk_bool nk_group_scrolled_begin(struct nk_context*, struct nk_scroll *off, const char *title, nk_flags);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] off     | Both x- and y- scroll offset. Allows for manual scrollbar control
 * \param[in] title   | Window unique group title used to both identify and display in the group header
 * \param[in] flags   | Window flags from nk_panel_flags section
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
NK_API nk_bool
nk_group_scrolled_begin(struct nk_context *, struct nk_scroll *off, const char *title, nk_flags);

/**
 * # # nk_group_scrolled_end
 * Ends a widget group after calling nk_group_scrolled_offset_begin or nk_group_scrolled_begin.
 * ```c
 * void nk_group_scrolled_end(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 */
NK_API void
nk_group_scrolled_end(struct nk_context *);

/**
 * # # nk_group_get_scroll
 * Gets the scroll position of the given group.
 * ```c
 * void nk_group_get_scroll(struct nk_context*, const char *id, nk_uint *x_offset, nk_uint *y_offset);
 * ```
 *
 * Parameter    | Description
 * -------------|-----------------------------------------------------------
 * \param[in] ctx      | Must point to an previously initialized `nk_context` struct
 * \param[in] id       | The id of the group to get the scroll position of
 * \param[in] x_offset | A pointer to the x offset output (or NULL to ignore)
 * \param[in] x_offset | A pointer to the x offset output (or NULL to ignore)
 * \param[in] prev_max_x |
 * \param[in] prev_max_y |
 * \param[in] scroll_flags |
 */
NK_API void
nk_group_get_scroll(struct nk_context *,
                    const char *id,
                    nk_uint    *x_offset,
                    nk_uint    *y_offset,
                    nk_uint    *prev_max_x,
                    nk_uint    *prev_max_y,
                    nk_uint    *scroll_flags);

/**
 * # # nk_group_set_scroll
 * Sets the scroll position of the given group.
 * ```c
 * void nk_group_set_scroll(struct nk_context*, const char *id, nk_uint x_offset, nk_uint y_offset);
 * ```
 *
 * Parameter    | Description
 * -------------|-----------------------------------------------------------
 * \param[in] ctx      | Must point to an previously initialized `nk_context` struct
 * \param[in] id       | The id of the group to scroll
 * \param[in] x_offset | The x offset to scroll to
 * \param[in] y_offset | The y offset to scroll to
 */
NK_API void
nk_group_set_scroll(struct nk_context *, const char *id, nk_uint x_offset, nk_uint y_offset);

/* =============================================================================
 *
 *                                  TREE
 *
 * =============================================================================*/
/**
 * \page Tree
 * Trees represent two different concept. First the concept of a collapsible
 * UI section that can be either in a hidden or visible state. They allow the UI
 * user to selectively minimize the current set of visible UI to comprehend.
 * The second concept are tree widgets for visual UI representation of trees.<br /><br />
 *
 * Trees thereby can be nested for tree representations and multiple nested
 * collapsible UI sections. All trees are started by calling of the
 * `nk_tree_xxx_push_tree` functions and ended by calling one of the
 * `nk_tree_xxx_pop_xxx()` functions. Each starting functions takes a title label
 * and optionally an image to be displayed and the initial collapse state from
 * the nk_collapse_states section.<br /><br />
 *
 * The runtime state of the tree is either stored outside the library by the caller
 * or inside which requires a unique ID. The unique ID can either be generated
 * automatically from `__FILE__` and `__LINE__` with function `nk_tree_push`,
 * by `__FILE__` and a user provided ID generated for example by loop index with
 * function `nk_tree_push_id` or completely provided from outside by user with
 * function `nk_tree_push_hashed`.
 *
 * # Usage
 * To create a tree you have to call one of the seven `nk_tree_xxx_push_xxx`
 * functions to start a collapsible UI section and `nk_tree_xxx_pop` to mark the
 * end.
 * Each starting function will either return `false(0)` if the tree is collapsed
 * or hidden and therefore does not need to be filled with content or `true(1)`
 * if visible and required to be filled.
 *
 * !!! Note
 *     The tree header does not require and layouting function and instead
 *     calculates a auto height based on the currently used font size
 *
 * The tree ending functions only need to be called if the tree content is
 * actually visible. So make sure the tree push function is guarded by `if`
 * and the pop call is only taken if the tree is visible.
 *
 * ```c
 * if (nk_tree_push(ctx, NK_TREE_TAB, "Tree", NK_MINIMIZED)) {
 *     nk_layout_row_dynamic(...);
 *     nk_widget(...);
 *     nk_tree_pop(ctx);
 * }
 * ```
 *
 * # Reference
 * Function                    | Description
 * ----------------------------|-------------------------------------------
 * nk_tree_push                | Start a collapsible UI section with internal state management
 * nk_tree_push_id             | Start a collapsible UI section with internal state management callable in a look
 * nk_tree_push_hashed         | Start a collapsible UI section with internal state management with full control over
 * internal unique ID use to store state nk_tree_image_push          | Start a collapsible UI section with image and
 * label header nk_tree_image_push_id       | Start a collapsible UI section with image and label header and internal
 * state management callable in a look nk_tree_image_push_hashed   | Start a collapsible UI section with image and label
 * header and internal state management with full control over internal unique ID use to store state nk_tree_pop | Ends
 * a collapsible UI section nk_tree_state_push          | Start a collapsible UI section with external state management
 * nk_tree_state_image_push    | Start a collapsible UI section with image and label header and external state
 * management nk_tree_state_pop           | Ends a collapsabale UI section
 *
 * # nk_tree_type
 * Flag            | Description
 * ----------------|----------------------------------------
 * NK_TREE_NODE    | Highlighted tree header to mark a collapsible UI section
 * NK_TREE_TAB     | Non-highlighted tree header closer to tree representations
 */

/**
 * # # nk_tree_push
 * Starts a collapsible UI section with internal state management
 * !!! \warning
 *     To keep track of the runtime tree collapsible state this function uses
 *     defines `__FILE__` and `__LINE__` to generate a unique ID. If you want
 *     to call this function in a loop please use `nk_tree_push_id` or
 *     `nk_tree_push_hashed` instead.
 *
 * ```c
 * #define nk_tree_push(ctx, type, title, state)
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] type    | Value from the nk_tree_type section to visually mark a tree node header as either a collapseable
 * UI section or tree node
 * \param[in] title   | Label printed in the tree header
 * \param[in] state   | Initial tree state value out of nk_collapse_states
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
#define nk_tree_push(ctx, type, title, state) \
  nk_tree_push_hashed(ctx, type, title, state, NK_FILE_LINE, nk_strlen(NK_FILE_LINE), __LINE__)
#define nk_tree_push_text(ctx, type, title, title_len, state) \
  nk_tree_push_hashed_text(ctx, type, title, title_len, state, NK_FILE_LINE, nk_strlen(NK_FILE_LINE), __LINE__)

/**
 * # # nk_tree_push_id
 * Starts a collapsible UI section with internal state management callable in a look
 * ```c
 * #define nk_tree_push_id(ctx, type, title, state, id)
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] type    | Value from the nk_tree_type section to visually mark a tree node header as either a collapseable
 * UI section or tree node
 * \param[in] title   | Label printed in the tree header
 * \param[in] state   | Initial tree state value out of nk_collapse_states
 * \param[in] id      | Loop counter index if this function is called in a loop
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
#define nk_tree_push_id(ctx, type, title, state, id) \
  nk_tree_push_hashed(ctx, type, title, state, NK_FILE_LINE, nk_strlen(NK_FILE_LINE), id)
#define nk_tree_push_id_text(ctx, type, title, title_len, state, id) \
  nk_tree_push_hashed_text(ctx, type, title, title_len, state, NK_FILE_LINE, nk_strlen(NK_FILE_LINE), id)

/**
 * # # nk_tree_push_hashed
 * Start a collapsible UI section with internal state management with full
 * control over internal unique ID used to store state
 * ```c
 * nk_bool nk_tree_push_hashed(struct nk_context*, enum nk_tree_type, const char *title, enum nk_collapse_states
 * initial_state, const char *hash, int len,int seed);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] type    | Value from the nk_tree_type section to visually mark a tree node header as either a collapseable
 * UI section or tree node
 * \param[in] title   | Label printed in the tree header
 * \param[in] state   | Initial tree state value out of nk_collapse_states
 * \param[in] hash    | Memory block or string to generate the ID from
 * \param[in] len     | Size of passed memory block or string in __hash__
 * \param[in] seed    | Seeding value if this function is called in a loop or default to `0`
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
NK_API nk_bool
nk_tree_push_hashed(struct nk_context *,
                    enum nk_tree_type,
                    const char             *title,
                    enum nk_collapse_states initial_state,
                    const char             *hash,
                    int                     len,
                    int                     seed);
NK_API nk_bool
nk_tree_push_hashed_text(struct nk_context *,
                         enum nk_tree_type,
                         const char             *title,
                         int                     title_len,
                         enum nk_collapse_states initial_state,
                         const char             *hash,
                         int                     len,
                         int                     seed);

/**
 * # # nk_tree_image_push
 * Start a collapsible UI section with image and label header
 * !!! \warning
 *     To keep track of the runtime tree collapsible state this function uses
 *     defines `__FILE__` and `__LINE__` to generate a unique ID. If you want
 *     to call this function in a loop please use `nk_tree_image_push_id` or
 *     `nk_tree_image_push_hashed` instead.
 *
 * ```c
 * #define nk_tree_image_push(ctx, type, img, title, state)
 * ```
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] type    | Value from the nk_tree_type section to visually mark a tree node header as either a collapseable
 * UI section or tree node
 * \param[in] img     | Image to display inside the header on the left of the label
 * \param[in] title   | Label printed in the tree header
 * \param[in] state   | Initial tree state value out of nk_collapse_states
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
#define nk_tree_image_push(ctx, type, img, title, state) \
  nk_tree_image_push_hashed(ctx, type, img, title, state, NK_FILE_LINE, nk_strlen(NK_FILE_LINE), __LINE__)

/**
 * # # nk_tree_image_push_id
 * Start a collapsible UI section with image and label header and internal state
 * management callable in a look
 *
 * ```c
 * #define nk_tree_image_push_id(ctx, type, img, title, state, id)
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] type    | Value from the nk_tree_type section to visually mark a tree node header as either a collapseable
 * UI section or tree node
 * \param[in] img     | Image to display inside the header on the left of the label
 * \param[in] title   | Label printed in the tree header
 * \param[in] state   | Initial tree state value out of nk_collapse_states
 * \param[in] id      | Loop counter index if this function is called in a loop
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
#define nk_tree_image_push_id(ctx, type, img, title, state, id) \
  nk_tree_image_push_hashed(ctx, type, img, title, state, NK_FILE_LINE, nk_strlen(NK_FILE_LINE), id)

/**
 * # # nk_tree_image_push_hashed
 * Start a collapsible UI section with internal state management with full
 * control over internal unique ID used to store state
 * ```c
 * nk_bool nk_tree_image_push_hashed(struct nk_context*, enum nk_tree_type, struct nk_image, const char *title, enum
 * nk_collapse_states initial_state, const char *hash, int len,int seed);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct
 * \param[in] type    | Value from the nk_tree_type section to visually mark a tree node header as either a collapseable
 * UI section or tree node
 * \param[in] img     | Image to display inside the header on the left of the label
 * \param[in] title   | Label printed in the tree header
 * \param[in] state   | Initial tree state value out of nk_collapse_states
 * \param[in] hash    | Memory block or string to generate the ID from
 * \param[in] len     | Size of passed memory block or string in __hash__
 * \param[in] seed    | Seeding value if this function is called in a loop or default to `0`
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
NK_API nk_bool
nk_tree_image_push_hashed(struct nk_context *,
                          enum nk_tree_type,
                          struct nk_image,
                          const char             *title,
                          enum nk_collapse_states initial_state,
                          const char             *hash,
                          int                     len,
                          int                     seed);

/**
 * # # nk_tree_pop
 * Ends a collapsabale UI section
 * ```c
 * void nk_tree_pop(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after calling `nk_tree_xxx_push_xxx`
 */
NK_API void
nk_tree_pop(struct nk_context *);

/**
 * # # nk_tree_state_push
 * Start a collapsible UI section with external state management
 * ```c
 * nk_bool nk_tree_state_push(struct nk_context*, enum nk_tree_type, const char *title, enum nk_collapse_states *state);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after calling `nk_tree_xxx_push_xxx`
 * \param[in] type    | Value from the nk_tree_type section to visually mark a tree node header as either a collapseable
 * UI section or tree node
 * \param[in] title   | Label printed in the tree header
 * \param[in] state   | Persistent state to update
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
NK_API nk_bool
nk_tree_state_push(struct nk_context *, enum nk_tree_type, const char *title, enum nk_collapse_states *state);
NK_API nk_bool
nk_tree_state_push_text(
  struct nk_context *ctx, enum nk_tree_type type, const char *title, int title_len, enum nk_collapse_states *state);

/**
 * # # nk_tree_state_image_push
 * Start a collapsible UI section with image and label header and external state management
 * ```c
 * nk_bool nk_tree_state_image_push(struct nk_context*, enum nk_tree_type, struct nk_image, const char *title, enum
 * nk_collapse_states *state);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after calling `nk_tree_xxx_push_xxx`
 * \param[in] img     | Image to display inside the header on the left of the label
 * \param[in] type    | Value from the nk_tree_type section to visually mark a tree node header as either a collapseable
 * UI section or tree node
 * \param[in] title   | Label printed in the tree header
 * \param[in] state   | Persistent state to update
 *
 * \returns `true(1)` if visible and fillable with widgets or `false(0)` otherwise
 */
NK_API nk_bool
nk_tree_state_image_push(
  struct nk_context *, enum nk_tree_type, struct nk_image, const char *title, enum nk_collapse_states *state);

/**
 * # # nk_tree_state_pop
 * Ends a collapsabale UI section
 * ```c
 * void nk_tree_state_pop(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after calling `nk_tree_xxx_push_xxx`
 */
NK_API void
nk_tree_state_pop(struct nk_context *);

#define nk_tree_element_push(ctx, type, title, state, sel) \
  nk_tree_element_push_hashed(ctx, type, title, state, sel, NK_FILE_LINE, nk_strlen(NK_FILE_LINE), __LINE__)
#define nk_tree_element_push_id(ctx, type, title, state, sel, id) \
  nk_tree_element_push_hashed(ctx, type, title, state, sel, NK_FILE_LINE, nk_strlen(NK_FILE_LINE), id)

NK_API nk_bool
nk_tree_element_push_hashed(struct nk_context *,
                            enum nk_tree_type,
                            const char             *title,
                            enum nk_collapse_states initial_state,
                            nk_bool                *selected,
                            const char             *hash,
                            int                     len,
                            int                     seed);
NK_API nk_bool
nk_tree_element_image_push_hashed(struct nk_context *,
                                  enum nk_tree_type,
                                  struct nk_image,
                                  const char             *title,
                                  enum nk_collapse_states initial_state,
                                  nk_bool                *selected,
                                  const char             *hash,
                                  int                     len,
                                  int                     seed);
NK_API void
nk_tree_element_pop(struct nk_context *);

/* =============================================================================
 *
 *                                  LIST VIEW
 *
 * ============================================================================= */
struct nk_list_view {
  /* public: */
  int                begin, end, count;
  /* private: */
  int                total_height;
  struct nk_context *ctx;
  nk_uint           *scroll_pointer;
  nk_uint            scroll_value;
  nk_uint           *prev_max_pointer;
  nk_uint            prev_max_value;
  nk_uint           *prev_flags_pointer;
};

NK_API nk_bool
nk_list_view_begin(
  struct nk_context *, struct nk_list_view *out, const char *id, nk_flags, int row_height, int row_count);
NK_API void
nk_list_view_end(struct nk_list_view *);

/* =============================================================================
 *
 *                                  WIDGET
 *
 * ============================================================================= */
enum nk_widget_layout_states {
  NK_WIDGET_INVALID, /**< The widget cannot be seen and is completely out of view */
  NK_WIDGET_VALID,   /**< The widget is completely inside the window and can be updated and drawn */
  NK_WIDGET_ROM,     /**< The widget is partially visible and cannot be updated */
  NK_WIDGET_DISABLED /**< The widget is manually disabled and acts like NK_WIDGET_ROM */
};

enum nk_widget_states {
  NK_WIDGET_STATE_MODIFIED = NK_FLAG(1),
  NK_WIDGET_STATE_INACTIVE = NK_FLAG(2),                                        /**!< widget is neither active nor hovered */
  NK_WIDGET_STATE_ENTERED  = NK_FLAG(3),                                        /**!< widget has been hovered on the current frame */
  NK_WIDGET_STATE_HOVER    = NK_FLAG(4),                                        /**!< widget is being hovered */
  NK_WIDGET_STATE_ACTIVED  = NK_FLAG(5),                                        /**!< widget is currently activated */
  NK_WIDGET_STATE_LEFT     = NK_FLAG(6),                                        /**!< widget is from this frame on not hovered anymore */
  NK_WIDGET_STATE_HOVERED  = NK_WIDGET_STATE_HOVER | NK_WIDGET_STATE_MODIFIED,  /**!< widget is being hovered */
  NK_WIDGET_STATE_ACTIVE   = NK_WIDGET_STATE_ACTIVED | NK_WIDGET_STATE_MODIFIED /**!< widget is currently activated */
};

NK_API enum nk_widget_layout_states
nk_widget(struct nk_rect *, const struct nk_context *);
NK_API enum nk_widget_layout_states
nk_widget_fitting(struct nk_rect *, const struct nk_context *, struct nk_vec2);
NK_API struct nk_rect
nk_widget_bounds(const struct nk_context *);
NK_API struct nk_vec2
nk_widget_position(const struct nk_context *);
NK_API struct nk_vec2
nk_widget_size(const struct nk_context *);
NK_API float
nk_widget_width(const struct nk_context *);
NK_API float
nk_widget_height(const struct nk_context *);
NK_API nk_bool
nk_widget_is_hovered(const struct nk_context *);
NK_API nk_bool
nk_widget_is_mouse_clicked(const struct nk_context *, enum nk_buttons);
NK_API nk_bool
nk_widget_has_mouse_click_down(const struct nk_context *, enum nk_buttons, nk_bool down);
NK_API void
nk_spacing(struct nk_context *, int cols);
NK_API void
nk_widget_disable_begin(struct nk_context *ctx);
NK_API void
nk_widget_disable_end(struct nk_context *ctx);

/* =============================================================================
 *
 *                                  TEXT
 *
 * ============================================================================= */
enum nk_text_align {
  NK_TEXT_ALIGN_LEFT     = 0x01,
  NK_TEXT_ALIGN_CENTERED = 0x02,
  NK_TEXT_ALIGN_RIGHT    = 0x04,
  NK_TEXT_ALIGN_TOP      = 0x08,
  NK_TEXT_ALIGN_MIDDLE   = 0x10,
  NK_TEXT_ALIGN_BOTTOM   = 0x20
};

enum nk_text_alignment {
  NK_TEXT_LEFT     = NK_TEXT_ALIGN_MIDDLE | NK_TEXT_ALIGN_LEFT,
  NK_TEXT_CENTERED = NK_TEXT_ALIGN_MIDDLE | NK_TEXT_ALIGN_CENTERED,
  NK_TEXT_RIGHT    = NK_TEXT_ALIGN_MIDDLE | NK_TEXT_ALIGN_RIGHT
};

NK_API void
nk_text(struct nk_context *, const char *, int, nk_flags);
NK_API void
nk_text_colored(struct nk_context *, const char *, int, nk_flags, struct nk_color);
NK_API void
nk_text_wrap(struct nk_context *, const char *, int);
NK_API void
nk_text_wrap_colored(struct nk_context *, const char *, int, struct nk_color);
NK_API void
nk_label(struct nk_context *, const char *, nk_flags align);
NK_API void
nk_label_colored(struct nk_context *, const char *, nk_flags align, struct nk_color);
NK_API void
nk_label_wrap(struct nk_context *, const char *);
NK_API void
nk_label_colored_wrap(struct nk_context *, const char *, struct nk_color);

struct nk_text_selection {
  int           anchor;
  int           cursor;
  unsigned char active;
  unsigned char dragging;
  unsigned char affinity;
  unsigned char anchor_affinity;
};

struct nk_text_selection_context {
  struct nk_text_selection selection;
  unsigned int             anchor_widget;
  unsigned int             cursor_widget;
  unsigned int             widget_index;
  unsigned int             widget_count;
  unsigned int             frame;
  unsigned int             keyboard_frame;
  nk_size                  copy_first;
  nk_size                  copy_last;
  int                      copy_length;
  struct nk_rect           copy_bounds;
};

enum nk_text_option_flags {
  NK_TEXT_OPTION_WRAP        = NK_FLAG(0),
  NK_TEXT_OPTION_SELECTABLE  = NK_FLAG(1),
  /* Starts a one-column dynamic row sized to all wrapped lines. */
  NK_TEXT_OPTION_AUTO_HEIGHT = NK_FLAG(2)
};

/* Set selection to NULL to use the current panel's selection context. */
struct nk_text_options {
  nk_flags                         alignment;
  nk_flags                         flags;
  struct nk_color                  color;
  struct nk_text_selection_context *selection;
};

NK_API nk_bool
nk_text_ex(struct nk_context *, const char *, int, const struct nk_text_options *);
/* selectable text that is not drawn (a row of a long list out of view): a selection over it and its copy still count it */
NK_API void
nk_text_hidden(struct nk_context *, const char *, int, const struct nk_text_options *, struct nk_rect bounds);

#ifndef NK_GRID_MAX_COLUMNS
#  define NK_GRID_MAX_COLUMNS 16
#endif

enum nk_grid_column_sizing {
  NK_GRID_COLUMN_FIXED,
  NK_GRID_COLUMN_CONTENT,
  NK_GRID_COLUMN_FLEX
};

struct nk_grid_column {
  enum nk_grid_column_sizing sizing;
  float                      width;
  float                      min_width;
  float                      max_width;
};

struct nk_grid_options {
  float   row_height;
  float   column_gap;
  float   padding_x;
  nk_uint generation; /* change this to discard widths collected for an older data set or configuration */
};

/* Content widths only grow from visible cells and are reused by later frames */
struct nk_grid_state {
  const struct nk_user_font *font;
  float                      font_size;
  nk_uint                    generation;
  int                        column_count;
  float                      content_widths[NK_GRID_MAX_COLUMNS];
};

struct nk_grid {
  struct nk_context           *ctx;
  struct nk_grid_state        *state;
  const struct nk_grid_column *columns;
  int                          column_count;
  float                        row_height;
  float                        column_gap;
  float                        padding_x;
  float                        available_width;
  float                        row_width;
  float                        widths[NK_GRID_MAX_COLUMNS];
  float                        offsets[NK_GRID_MAX_COLUMNS];
  nk_bool                      row_active;
  nk_bool                      row_visible;
};

NK_API void
nk_grid_state_reset(struct nk_grid_state *);
NK_API void
nk_grid_begin(struct nk_context *, struct nk_grid *, struct nk_grid_state *, const struct nk_grid_column *, int, const struct nk_grid_options *);
NK_API void
nk_grid_end(struct nk_grid *);
NK_API nk_bool
nk_grid_row_begin(struct nk_grid *);
NK_API void
nk_grid_row_end(struct nk_grid *);
NK_API void
nk_grid_push_row(struct nk_grid *);
NK_API struct nk_rect
nk_grid_cell_bounds(struct nk_grid *, int column, struct nk_vec2 intrinsic_size);
NK_API void
nk_grid_push(struct nk_grid *, int column, struct nk_vec2 intrinsic_size);
NK_API nk_bool
nk_grid_text(struct nk_grid *, int column, const char *, int, const struct nk_text_options *);

NK_API nk_bool
nk_text_selectable(struct nk_context *, const char *, int, nk_flags align);
NK_API nk_bool
nk_text_selectable_colored(struct nk_context *, const char *, int, nk_flags align, struct nk_color);
NK_API nk_bool
nk_text_selectable_ctx(struct nk_context *, const char *, int, nk_flags align, struct nk_text_selection_context *selection);
NK_API nk_bool
nk_text_selectable_colored_ctx(struct nk_context *, const char *, int, nk_flags align, struct nk_color, struct nk_text_selection_context *selection);
NK_API nk_bool
nk_text_selectable_wrap(struct nk_context *, const char *, int);
NK_API nk_bool
nk_text_selectable_wrap_colored(struct nk_context *, const char *, int, struct nk_color);
NK_API nk_bool
nk_text_selectable_wrap_ctx(struct nk_context *, const char *, int, struct nk_text_selection_context *selection);
NK_API nk_bool
nk_text_selectable_wrap_colored_ctx(struct nk_context *, const char *, int, struct nk_color, struct nk_text_selection_context *selection);

NK_API nk_bool
nk_label_selectable(struct nk_context *, const char *, nk_flags align);
NK_API nk_bool
nk_label_selectable_colored(struct nk_context *, const char *, nk_flags align, struct nk_color);
NK_API nk_bool
nk_label_selectable_ctx(struct nk_context *, const char *, nk_flags align, struct nk_text_selection_context *selection);
NK_API nk_bool
nk_label_selectable_colored_ctx(struct nk_context *, const char *, nk_flags align, struct nk_color, struct nk_text_selection_context *selection);
NK_API nk_bool
nk_label_selectable_wrap(struct nk_context *, const char *);
NK_API nk_bool
nk_label_selectable_colored_wrap(struct nk_context *, const char *, struct nk_color);
NK_API nk_bool
nk_label_selectable_wrap_ctx(struct nk_context *, const char *, struct nk_text_selection_context *selection);
NK_API nk_bool
nk_label_selectable_colored_wrap_ctx(struct nk_context *, const char *, struct nk_color, struct nk_text_selection_context *selection);

NK_API void
nk_image(struct nk_context *, struct nk_image);
NK_API void
nk_image_color(struct nk_context *, struct nk_image, struct nk_color);

#ifdef NK_INCLUDE_STANDARD_VARARGS
NK_API nk_bool
nk_textf_ex(struct nk_context *, const struct nk_text_options *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(3);
NK_API nk_bool
nk_textfv_ex(struct nk_context *, const struct nk_text_options *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(3);
NK_API nk_bool
nk_textf_selectable(struct nk_context *, nk_flags, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(3);
NK_API nk_bool
nk_textf_selectable_colored(struct nk_context *, nk_flags, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(4);
NK_API nk_bool
nk_textf_selectable_ctx(struct nk_context *, nk_flags, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(4);
NK_API nk_bool
nk_textf_selectable_colored_ctx(struct nk_context *, nk_flags, struct nk_color, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(5);
NK_API nk_bool
nk_textfv_selectable(struct nk_context *, nk_flags, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(3);
NK_API nk_bool
nk_textfv_selectable_colored(struct nk_context *, nk_flags, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(4);
NK_API nk_bool
nk_textfv_selectable_ctx(struct nk_context *, nk_flags, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(4);
NK_API nk_bool
nk_textfv_selectable_colored_ctx(struct nk_context *, nk_flags, struct nk_color, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(5);
NK_API nk_bool
nk_textf_selectable_wrap(struct nk_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(2);
NK_API nk_bool
nk_textf_selectable_wrap_colored(struct nk_context *, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(3);
NK_API nk_bool
nk_textf_selectable_wrap_ctx(struct nk_context *, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(3);
NK_API nk_bool
nk_textf_selectable_wrap_colored_ctx(struct nk_context *, struct nk_color, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(4);
NK_API nk_bool
nk_textfv_selectable_wrap(struct nk_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(2);
NK_API nk_bool
nk_textfv_selectable_wrap_colored(struct nk_context *, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(3);
NK_API nk_bool
nk_textfv_selectable_wrap_ctx(struct nk_context *, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(3);
NK_API nk_bool
nk_textfv_selectable_wrap_colored_ctx(struct nk_context *, struct nk_color, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(4);

NK_API void
nk_labelf(struct nk_context *, nk_flags, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(3);
NK_API void
nk_labelf_colored(struct nk_context *, nk_flags, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(4);
NK_API void
nk_labelf_wrap(struct nk_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(2);
NK_API void
nk_labelf_colored_wrap(struct nk_context *, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(3);
NK_API void
nk_labelfv(struct nk_context *, nk_flags, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(3);
NK_API void
nk_labelfv_colored(struct nk_context *, nk_flags, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(4);
NK_API void
nk_labelfv_wrap(struct nk_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(2);
NK_API void
nk_labelfv_colored_wrap(struct nk_context *, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(3);
NK_API nk_bool
nk_labelf_selectable(struct nk_context *, nk_flags, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(3);
NK_API nk_bool
nk_labelf_selectable_colored(struct nk_context *, nk_flags, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(4);
NK_API nk_bool
nk_labelf_selectable_ctx(struct nk_context *, nk_flags, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(4);
NK_API nk_bool
nk_labelf_selectable_colored_ctx(struct nk_context *, nk_flags, struct nk_color, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(5);
NK_API nk_bool
nk_labelfv_selectable(struct nk_context *, nk_flags, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(3);
NK_API nk_bool
nk_labelfv_selectable_colored(struct nk_context *, nk_flags, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(4);
NK_API nk_bool
nk_labelfv_selectable_ctx(struct nk_context *, nk_flags, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(4);
NK_API nk_bool
nk_labelfv_selectable_colored_ctx(struct nk_context *, nk_flags, struct nk_color, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(5);
NK_API nk_bool
nk_labelf_selectable_wrap(struct nk_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(2);
NK_API nk_bool
nk_labelf_selectable_colored_wrap(struct nk_context *, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(3);
NK_API nk_bool
nk_labelf_selectable_wrap_ctx(struct nk_context *, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(3);
NK_API nk_bool
nk_labelf_selectable_colored_wrap_ctx(struct nk_context *, struct nk_color, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(4);
NK_API nk_bool
nk_labelfv_selectable_wrap(struct nk_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(2);
NK_API nk_bool
nk_labelfv_selectable_colored_wrap(struct nk_context *, struct nk_color, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(3);
NK_API nk_bool
nk_labelfv_selectable_wrap_ctx(struct nk_context *, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(3);
NK_API nk_bool
nk_labelfv_selectable_colored_wrap_ctx(struct nk_context *, struct nk_color, struct nk_text_selection_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(4);

NK_API void
nk_value_bool(struct nk_context *, const char *prefix, int);
NK_API void
nk_value_int(struct nk_context *, const char *prefix, int);
NK_API void
nk_value_uint(struct nk_context *, const char *prefix, unsigned int);
NK_API void
nk_value_float(struct nk_context *, const char *prefix, float);
NK_API void
nk_value_color_byte(struct nk_context *, const char *prefix, struct nk_color);
NK_API void
nk_value_color_float(struct nk_context *, const char *prefix, struct nk_color);
NK_API void
nk_value_color_hex(struct nk_context *, const char *prefix, struct nk_color);
#endif

/* =============================================================================
 *
 *                                  BUTTON
 *
 * ============================================================================= */
NK_API nk_bool
nk_button_text(struct nk_context *, const char *title, int len);
NK_API nk_bool
nk_button_label(struct nk_context *, const char *title);
NK_API nk_bool
nk_button_color(struct nk_context *, struct nk_color);
NK_API nk_bool
nk_button_symbol(struct nk_context *, enum nk_symbol_type);
NK_API nk_bool
nk_button_image(struct nk_context *, struct nk_image img);
NK_API nk_bool
nk_button_symbol_label(struct nk_context *, enum nk_symbol_type, const char *, nk_flags text_alignment);
NK_API nk_bool
nk_button_symbol_text(struct nk_context *, enum nk_symbol_type, const char *, int, nk_flags alignment);
NK_API nk_bool
nk_button_image_label(struct nk_context *, struct nk_image img, const char *, nk_flags text_alignment);
NK_API nk_bool
nk_button_image_text(struct nk_context *, struct nk_image img, const char *, int, nk_flags alignment);
NK_API nk_bool
nk_button_text_styled(struct nk_context *, const struct nk_style_button *, const char *title, int len);
NK_API nk_bool
nk_button_label_styled(struct nk_context *, const struct nk_style_button *, const char *title);
NK_API nk_bool
nk_button_symbol_styled(struct nk_context *, const struct nk_style_button *, enum nk_symbol_type);
NK_API nk_bool
nk_button_image_styled(struct nk_context *, const struct nk_style_button *, struct nk_image img);
NK_API nk_bool
nk_button_symbol_text_styled(struct nk_context *, const struct nk_style_button *, enum nk_symbol_type, const char *, int, nk_flags alignment);
NK_API nk_bool
nk_button_symbol_label_styled(struct nk_context *ctx, const struct nk_style_button *style, enum nk_symbol_type symbol, const char *title, nk_flags align);
NK_API nk_bool
nk_button_image_label_styled(struct nk_context *, const struct nk_style_button *, struct nk_image img, const char *, nk_flags text_alignment);
NK_API nk_bool
nk_button_image_text_styled(struct nk_context *, const struct nk_style_button *, struct nk_image img, const char *, int, nk_flags alignment);
NK_API void
nk_button_set_behavior(struct nk_context *, enum nk_button_behavior);
NK_API nk_bool
nk_button_push_behavior(struct nk_context *, enum nk_button_behavior);
NK_API nk_bool
nk_button_pop_behavior(struct nk_context *);
/* =============================================================================
 *
 *                                  CHECKBOX
 *
 * ============================================================================= */
NK_API nk_bool
nk_check_label(struct nk_context *, const char *, nk_bool active);
NK_API nk_bool
nk_check_text(struct nk_context *, const char *, int, nk_bool active);
NK_API nk_bool
nk_check_text_align(struct nk_context *, const char *, int, nk_bool active, nk_flags widget_alignment, nk_flags text_alignment);
NK_API unsigned
nk_check_flags_label(struct nk_context *, const char *, unsigned int flags, unsigned int value);
NK_API unsigned
nk_check_flags_text(struct nk_context *, const char *, int, unsigned int flags, unsigned int value);
NK_API nk_bool
nk_checkbox_label(struct nk_context *, const char *, nk_bool *active);
NK_API nk_bool
nk_checkbox_label_align(struct nk_context *ctx, const char *label, nk_bool *active, nk_flags widget_alignment, nk_flags text_alignment);
NK_API nk_bool
nk_checkbox_text(struct nk_context *, const char *, int, nk_bool *active);
NK_API nk_bool
nk_checkbox_text_align(struct nk_context *ctx, const char *text, int len, nk_bool *active, nk_flags widget_alignment, nk_flags text_alignment);
NK_API nk_bool
nk_checkbox_flags_label(struct nk_context *, const char *, unsigned int *flags, unsigned int value);
NK_API nk_bool
nk_checkbox_flags_text(struct nk_context *, const char *, int, unsigned int *flags, unsigned int value);
/* =============================================================================
 *
 *                                  RADIO BUTTON
 *
 * ============================================================================= */
NK_API nk_bool
nk_radio_label(struct nk_context *, const char *, nk_bool *active);
NK_API nk_bool
nk_radio_label_align(struct nk_context *ctx, const char *label, nk_bool *active, nk_flags widget_alignment, nk_flags text_alignment);
NK_API nk_bool
nk_radio_text(struct nk_context *, const char *, int, nk_bool *active);
NK_API nk_bool
nk_radio_text_align(struct nk_context *ctx, const char *text, int len, nk_bool *active, nk_flags widget_alignment, nk_flags text_alignment);
NK_API nk_bool
nk_option_label(struct nk_context *, const char *, nk_bool active);
NK_API nk_bool
nk_option_label_align(struct nk_context *ctx, const char *label, nk_bool active, nk_flags widget_alignment, nk_flags text_alignment);
NK_API nk_bool
nk_option_text(struct nk_context *, const char *, int, nk_bool active);
NK_API nk_bool
nk_option_text_align(struct nk_context *ctx, const char *text, int len, nk_bool is_active, nk_flags widget_alignment, nk_flags text_alignment);
/* =============================================================================
 *
 *                                  SELECTABLE
 *
 * ============================================================================= */
NK_API nk_bool
nk_selectable_label(struct nk_context *, const char *, nk_flags align, nk_bool *value);
NK_API nk_bool
nk_selectable_text(struct nk_context *, const char *, int, nk_flags align, nk_bool *value);
NK_API nk_bool
nk_selectable_image_label(struct nk_context *, struct nk_image, const char *, nk_flags align, nk_bool *value);
NK_API nk_bool
nk_selectable_image_text(struct nk_context *, struct nk_image, const char *, int, nk_flags align, nk_bool *value);
NK_API nk_bool
nk_selectable_symbol_label(struct nk_context *, enum nk_symbol_type, const char *, nk_flags align, nk_bool *value);
NK_API nk_bool
nk_selectable_symbol_text(struct nk_context *, enum nk_symbol_type, const char *, int, nk_flags align, nk_bool *value);

NK_API nk_bool
nk_select_label(struct nk_context *, const char *, nk_flags align, nk_bool value);
NK_API nk_bool
nk_select_text(struct nk_context *, const char *, int, nk_flags align, nk_bool value);
NK_API nk_bool
nk_select_image_label(struct nk_context *, struct nk_image, const char *, nk_flags align, nk_bool value);
NK_API nk_bool
nk_select_image_text(struct nk_context *, struct nk_image, const char *, int, nk_flags align, nk_bool value);
NK_API nk_bool
nk_select_symbol_label(struct nk_context *, enum nk_symbol_type, const char *, nk_flags align, nk_bool value);
NK_API nk_bool
nk_select_symbol_text(struct nk_context *, enum nk_symbol_type, const char *, int, nk_flags align, nk_bool value);

/* =============================================================================
 *
 *                                  SLIDER
 *
 * ============================================================================= */
NK_API float
nk_slide_float(struct nk_context *, float min, float val, float max, float step);
NK_API int
nk_slide_int(struct nk_context *, int min, int val, int max, int step);
NK_API nk_bool
nk_slider_float(struct nk_context *, float min, float *val, float max, float step);
NK_API nk_bool
nk_slider_int(struct nk_context *, int min, int *val, int max, int step);

/* =============================================================================
 *
 *                                   KNOB
 *
 * ============================================================================= */
NK_API nk_bool
nk_knob_float(struct nk_context *,
              float           min,
              float          *val,
              float           max,
              float           step,
              enum nk_heading zero_direction,
              float           dead_zone_degrees);
NK_API nk_bool
nk_knob_int(
  struct nk_context *, int min, int *val, int max, int step, enum nk_heading zero_direction, float dead_zone_degrees);

/* =============================================================================
 *
 *                                  PROGRESSBAR
 *
 * ============================================================================= */
NK_API nk_bool
nk_progress(struct nk_context *, nk_size *cur, nk_size max, nk_bool modifyable);
NK_API nk_size
nk_prog(struct nk_context *, nk_size cur, nk_size max, nk_bool modifyable);

/* =============================================================================
 *
 *                                  COLOR PICKER
 *
 * ============================================================================= */
NK_API struct nk_colorf
nk_color_picker(struct nk_context *, struct nk_colorf, enum nk_color_format);
NK_API nk_bool
nk_color_pick(struct nk_context *, struct nk_colorf *, enum nk_color_format);
/* =============================================================================
 *
 *                                  PROPERTIES
 *
 * =============================================================================*/
/**
 * \page Properties
 * Properties are the main value modification widgets in Nuklear. Changing a value
 * can be achieved by dragging, adding/removing incremental steps on button click
 * or by directly typing a number.
 *
 * # Usage
 * Each property requires a unique name for identification that is also used for
 * displaying a label. If you want to use the same name multiple times make sure
 * add a '#' before your name. The '#' will not be shown but will generate a
 * unique ID. Each property also takes in a minimum and maximum value. If you want
 * to make use of the complete number range of a type just use the provided
 * type limits from `limits.h`. For example `INT_MIN` and `INT_MAX` for
 * `nk_property_int` and `nk_propertyi`. In additional each property takes in
 * a increment value that will be added or subtracted if either the increment
 * decrement button is clicked. Finally there is a value for increment per pixel
 * dragged that is added or subtracted from the value.
 *
 * ```c
 * int value = 0;
 * struct nk_context ctx;
 * nk_init_xxx(&ctx, ...);
 * while (1) {
 *     // Input
 *     Event evt;
 *     nk_input_begin(&ctx);
 *     while (GetEvent(&evt)) {
 *         if (evt.type == MOUSE_MOVE)
 *             nk_input_motion(&ctx, evt.motion.x, evt.motion.y);
 *         else if (evt.type == [...]) {
 *             nk_input_xxx(...);
 *         }
 *     }
 *     nk_input_end(&ctx);
 *     //
 *     // Window
 *     if (nk_begin_xxx(...) {
 *         // Property
 *         nk_layout_row_dynamic(...);
 *         nk_property_int(ctx, "ID", INT_MIN, &value, INT_MAX, 1, 1);
 *     }
 *     nk_end(ctx);
 *     //
 *     // Draw
 *     const struct nk_command *cmd = 0;
 *     nk_foreach(cmd, &ctx) {
 *     switch (cmd->type) {
 *     case NK_COMMAND_LINE:
 *         your_draw_line_function(...)
 *         break;
 *     case NK_COMMAND_RECT
 *         your_draw_rect_function(...)
 *         break;
 *     case ...:
 *         // [...]
 *     }
 *     nk_clear(&ctx);
 * }
 * nk_free(&ctx);
 * ```
 *
 * # Reference
 * Function            | Description
 * --------------------|-------------------------------------------
 * \ref nk_property_int     | Integer property directly modifying a passed in value
 * \ref nk_property_float   | Float property directly modifying a passed in value
 * \ref nk_property_double  | Double property directly modifying a passed in value
 * \ref nk_propertyi        | Integer property returning the modified int value
 * \ref nk_propertyf        | Float property returning the modified float value
 * \ref nk_propertyd        | Double property returning the modified double value
 *

 * # # nk_property_int
 * Integer property directly modifying a passed in value
 * !!! \warning
 *     To generate a unique property ID using the same label make sure to insert
 *     a `#` at the beginning. It will not be shown but guarantees correct behavior.
 *
 * ```c
 * nk_bool nk_property_int(struct nk_context *ctx, const char *name, int min, int *val, int max, int step, float
 inc_per_pixel);
 * ```
 *
 * Parameter           | Description
 * --------------------|-----------------------------------------------------------
 * \param[in] ctx             | Must point to an previously initialized `nk_context` struct after calling a layouting
 function
 * \param[in] name            | String used both as a label as well as a unique identifier
 * \param[in] min             | Minimum value not allowed to be underflown
 * \param[in] val             | Integer pointer to be modified
 * \param[in] max             | Maximum value not allowed to be overflown
 * \param[in] step            | Increment added and subtracted on increment and decrement button
 * \param[in] inc_per_pixel   | Value per pixel added or subtracted on dragging
 *
 * \returns `true(1)` if the value changed
 */
NK_API nk_bool
nk_property_int(struct nk_context *, const char *name, int min, int *val, int max, int step, float inc_per_pixel);

/**
 * # # nk_property_float
 * Float property directly modifying a passed in value
 * !!! \warning
 *     To generate a unique property ID using the same label make sure to insert
 *     a `#` at the beginning. It will not be shown but guarantees correct behavior.
 *
 * ```c
 * nk_bool nk_property_float(struct nk_context *ctx, const char *name, float min, float *val, float max, float step,
 * float inc_per_pixel);
 * ```
 *
 * Parameter           | Description
 * --------------------|-----------------------------------------------------------
 * \param[in] ctx             | Must point to an previously initialized `nk_context` struct after calling a layouting
 * function
 * \param[in] name            | String used both as a label as well as a unique identifier
 * \param[in] min             | Minimum value not allowed to be underflown
 * \param[in] val             | Float pointer to be modified
 * \param[in] max             | Maximum value not allowed to be overflown
 * \param[in] step            | Increment added and subtracted on increment and decrement button
 * \param[in] inc_per_pixel   | Value per pixel added or subtracted on dragging
 *
 * \returns `true(1)` if the value changed
 */
NK_API nk_bool
nk_property_float(
  struct nk_context *, const char *name, float min, float *val, float max, float step, float inc_per_pixel);

/**
 * # # nk_property_double
 * Double property directly modifying a passed in value
 * !!! \warning
 *     To generate a unique property ID using the same label make sure to insert
 *     a `#` at the beginning. It will not be shown but guarantees correct behavior.
 *
 * ```c
 * nk_bool nk_property_double(struct nk_context *ctx, const char *name, double min, double *val, double max, double
 * step, double inc_per_pixel);
 * ```
 *
 * Parameter           | Description
 * --------------------|-----------------------------------------------------------
 * \param[in] ctx             | Must point to an previously initialized `nk_context` struct after calling a layouting
 * function
 * \param[in] name            | String used both as a label as well as a unique identifier
 * \param[in] min             | Minimum value not allowed to be underflown
 * \param[in] val             | Double pointer to be modified
 * \param[in] max             | Maximum value not allowed to be overflown
 * \param[in] step            | Increment added and subtracted on increment and decrement button
 * \param[in] inc_per_pixel   | Value per pixel added or subtracted on dragging
 *
 * \returns `true(1)` if the value changed
 */
NK_API nk_bool
nk_property_double(
  struct nk_context *, const char *name, double min, double *val, double max, double step, float inc_per_pixel);

/**
 * # # nk_propertyi
 * Integer property modifying a passed in value and returning the new value
 * !!! \warning
 *     To generate a unique property ID using the same label make sure to insert
 *     a `#` at the beginning. It will not be shown but guarantees correct behavior.
 *
 * ```c
 * int nk_propertyi(struct nk_context *ctx, const char *name, int min, int val, int max, int step, float inc_per_pixel);
 * ```
 *
 * \param[in] ctx              Must point to an previously initialized `nk_context` struct after calling a layouting
 * function
 * \param[in] name             String used both as a label as well as a unique identifier
 * \param[in] min              Minimum value not allowed to be underflown
 * \param[in] val              Current integer value to be modified and returned
 * \param[in] max              Maximum value not allowed to be overflown
 * \param[in] step             Increment added and subtracted on increment and decrement button
 * \param[in] inc_per_pixel    Value per pixel added or subtracted on dragging
 *
 * \returns the new modified integer value
 */
NK_API int
nk_propertyi(struct nk_context *, const char *name, int min, int val, int max, int step, float inc_per_pixel);

/**
 * # # nk_propertyf
 * Float property modifying a passed in value and returning the new value
 * !!! \warning
 *     To generate a unique property ID using the same label make sure to insert
 *     a `#` at the beginning. It will not be shown but guarantees correct behavior.
 *
 * ```c
 * float nk_propertyf(struct nk_context *ctx, const char *name, float min, float val, float max, float step, float
 * inc_per_pixel);
 * ```
 *
 * \param[in] ctx              Must point to an previously initialized `nk_context` struct after calling a layouting
 * function
 * \param[in] name             String used both as a label as well as a unique identifier
 * \param[in] min              Minimum value not allowed to be underflown
 * \param[in] val              Current float value to be modified and returned
 * \param[in] max              Maximum value not allowed to be overflown
 * \param[in] step             Increment added and subtracted on increment and decrement button
 * \param[in] inc_per_pixel    Value per pixel added or subtracted on dragging
 *
 * \returns the new modified float value
 */
NK_API float
nk_propertyf(struct nk_context *, const char *name, float min, float val, float max, float step, float inc_per_pixel);

/**
 * # # nk_propertyd
 * Float property modifying a passed in value and returning the new value
 * !!! \warning
 *     To generate a unique property ID using the same label make sure to insert
 *     a `#` at the beginning. It will not be shown but guarantees correct behavior.
 *
 * ```c
 * float nk_propertyd(struct nk_context *ctx, const char *name, double min, double val, double max, double step, double
 * inc_per_pixel);
 * ```
 *
 * \param[in] ctx              Must point to an previously initialized `nk_context` struct after calling a layouting
 * function
 * \param[in] name             String used both as a label as well as a unique identifier
 * \param[in] min              Minimum value not allowed to be underflown
 * \param[in] val              Current double value to be modified and returned
 * \param[in] max              Maximum value not allowed to be overflown
 * \param[in] step             Increment added and subtracted on increment and decrement button
 * \param[in] inc_per_pixel    Value per pixel added or subtracted on dragging
 *
 * \returns the new modified double value
 */
NK_API double
nk_propertyd(
  struct nk_context *, const char *name, double min, double val, double max, double step, float inc_per_pixel);

/* =============================================================================
 *
 *                                  TEXT EDIT
 *
 * ============================================================================= */
enum nk_edit_flags {
  NK_EDIT_DEFAULT              = 0,
  NK_EDIT_READ_ONLY            = NK_FLAG(0),
  NK_EDIT_AUTO_SELECT          = NK_FLAG(1),
  NK_EDIT_SIG_ENTER            = NK_FLAG(2),
  NK_EDIT_ALLOW_TAB            = NK_FLAG(3),
  NK_EDIT_NO_CURSOR            = NK_FLAG(4),
  NK_EDIT_SELECTABLE           = NK_FLAG(5),
  NK_EDIT_CLIPBOARD            = NK_FLAG(6),
  NK_EDIT_CTRL_ENTER_NEWLINE   = NK_FLAG(7),
  NK_EDIT_NO_HORIZONTAL_SCROLL = NK_FLAG(8),
  NK_EDIT_ALWAYS_INSERT_MODE   = NK_FLAG(9),
  NK_EDIT_MULTILINE            = NK_FLAG(10),
  NK_EDIT_GOTO_END_ON_ACTIVATE = NK_FLAG(11)
};

enum nk_edit_types {
  NK_EDIT_SIMPLE = NK_EDIT_ALWAYS_INSERT_MODE,
  NK_EDIT_FIELD  = NK_EDIT_ALWAYS_INSERT_MODE | NK_EDIT_SELECTABLE | NK_EDIT_CLIPBOARD,
  NK_EDIT_BOX    = NK_EDIT_ALWAYS_INSERT_MODE | NK_EDIT_SELECTABLE | NK_EDIT_MULTILINE | NK_EDIT_ALLOW_TAB | NK_EDIT_CLIPBOARD,
  NK_EDIT_EDITOR = NK_EDIT_SELECTABLE | NK_EDIT_MULTILINE | NK_EDIT_ALLOW_TAB | NK_EDIT_CLIPBOARD
};

enum nk_edit_events {
  NK_EDIT_ACTIVE      = NK_FLAG(0), /**!< edit widget is currently being modified */
  NK_EDIT_INACTIVE    = NK_FLAG(1), /**!< edit widget is not active and is not being modified */
  NK_EDIT_ACTIVATED   = NK_FLAG(2), /**!< edit widget went from state inactive to state active */
  NK_EDIT_DEACTIVATED = NK_FLAG(3), /**!< edit widget went from state active to state inactive */
  NK_EDIT_COMMITED    = NK_FLAG(4)  /**!< edit widget has received an enter and lost focus */
};

NK_API nk_flags
nk_edit_string(struct nk_context *, nk_flags, char *buffer, int *len, int max, nk_plugin_filter);
NK_API nk_flags
nk_edit_string_zero_terminated(struct nk_context *, nk_flags, char *buffer, int max, nk_plugin_filter);
NK_API nk_flags
nk_edit_buffer(struct nk_context *, nk_flags, struct nk_text_edit *, nk_plugin_filter);
NK_API void
nk_edit_focus(struct nk_context *, nk_flags flags);
NK_API void
nk_edit_unfocus(struct nk_context *);
/* =============================================================================
 *
 *                                  CHART
 *
 * ============================================================================= */
NK_API nk_bool
nk_chart_begin(struct nk_context *, enum nk_chart_type, int num, float min, float max);
NK_API nk_bool
nk_chart_begin_colored(
  struct nk_context *, enum nk_chart_type, struct nk_color, struct nk_color active, int num, float min, float max);
NK_API void
nk_chart_add_slot(struct nk_context *ctx, const enum nk_chart_type, int count, float min_value, float max_value);
NK_API void
nk_chart_add_slot_colored(struct nk_context *ctx,
                          const enum nk_chart_type,
                          struct nk_color,
                          struct nk_color active,
                          int             count,
                          float           min_value,
                          float           max_value);
NK_API nk_flags
nk_chart_push(struct nk_context *, float);
NK_API nk_flags
nk_chart_push_slot(struct nk_context *, float, int);
NK_API void
nk_chart_end(struct nk_context *);
NK_API void
nk_plot(struct nk_context *, enum nk_chart_type, const float *values, int count, int offset);
NK_API void
nk_plot_function(struct nk_context *,
                 enum nk_chart_type,
                 void *userdata,
                 float (*value_getter)(void *user, int index),
                 int count,
                 int offset);
/* =============================================================================
 *
 *                                  POPUP
 *
 * ============================================================================= */
NK_API nk_bool
nk_popup_begin(struct nk_context *, enum nk_popup_type, const char *, nk_flags, struct nk_rect bounds);
NK_API void
nk_popup_close(struct nk_context *);
NK_API void
nk_popup_end(struct nk_context *);
NK_API void
nk_popup_get_scroll(const struct nk_context *, nk_uint *offset_x, nk_uint *offset_y);
NK_API void
nk_popup_set_scroll(struct nk_context *, nk_uint offset_x, nk_uint offset_y);
/* =============================================================================
 *
 *                                  COMBOBOX
 *
 * ============================================================================= */
NK_API int
nk_combo(struct nk_context *, const char *const *items, int count, int selected, int item_height, struct nk_vec2 size);
NK_API int
nk_combo_separator(struct nk_context *,
                   const char    *items_separated_by_separator,
                   int            separator,
                   int            selected,
                   int            count,
                   int            item_height,
                   struct nk_vec2 size);
NK_API int
nk_combo_string(struct nk_context *,
                const char    *items_separated_by_zeros,
                int            selected,
                int            count,
                int            item_height,
                struct nk_vec2 size);
NK_API int
nk_combo_callback(struct nk_context *,
                  void (*item_getter)(void *, int, const char **),
                  void          *userdata,
                  int            selected,
                  int            count,
                  int            item_height,
                  struct nk_vec2 size);
NK_API nk_bool
nk_combobox(
  struct nk_context *, const char *const *items, int count, int *selected, int item_height, struct nk_vec2 size);
NK_API nk_bool
nk_combobox_string(struct nk_context *,
                   const char    *items_separated_by_zeros,
                   int           *selected,
                   int            count,
                   int            item_height,
                   struct nk_vec2 size);
NK_API nk_bool
nk_combobox_separator(struct nk_context *,
                      const char    *items_separated_by_separator,
                      int            separator,
                      int           *selected,
                      int            count,
                      int            item_height,
                      struct nk_vec2 size);
NK_API nk_bool
nk_combobox_callback(struct nk_context *,
                     void (*item_getter)(void *, int, const char **),
                     void *,
                     int           *selected,
                     int            count,
                     int            item_height,
                     struct nk_vec2 size);
/* =============================================================================
 *
 *                                  ABSTRACT COMBOBOX
 *
 * ============================================================================= */
NK_API nk_bool
nk_combo_begin_text(struct nk_context *, const char *selected, int, struct nk_vec2 size);
NK_API nk_bool
nk_combo_begin_label(struct nk_context *, const char *selected, struct nk_vec2 size);
NK_API nk_bool
nk_combo_begin_color(struct nk_context *, struct nk_color color, struct nk_vec2 size);
NK_API nk_bool
nk_combo_begin_symbol(struct nk_context *, enum nk_symbol_type, struct nk_vec2 size);
NK_API nk_bool
nk_combo_begin_symbol_label(struct nk_context *, const char *selected, enum nk_symbol_type, struct nk_vec2 size);
NK_API nk_bool
nk_combo_begin_symbol_text(struct nk_context *, const char *selected, int, enum nk_symbol_type, struct nk_vec2 size);
NK_API nk_bool
nk_combo_begin_image(struct nk_context *, struct nk_image img, struct nk_vec2 size);
NK_API nk_bool
nk_combo_begin_image_label(struct nk_context *, const char *selected, struct nk_image, struct nk_vec2 size);
NK_API nk_bool
nk_combo_begin_image_text(struct nk_context *, const char *selected, int, struct nk_image, struct nk_vec2 size);
NK_API nk_bool
nk_combo_item_label(struct nk_context *, const char *, nk_flags alignment);
NK_API nk_bool
nk_combo_item_text(struct nk_context *, const char *, int, nk_flags alignment);
NK_API nk_bool
nk_combo_item_image_label(struct nk_context *, struct nk_image, const char *, nk_flags alignment);
NK_API nk_bool
nk_combo_item_image_text(struct nk_context *, struct nk_image, const char *, int, nk_flags alignment);
NK_API nk_bool
nk_combo_item_symbol_label(struct nk_context *, enum nk_symbol_type, const char *, nk_flags alignment);
NK_API nk_bool
nk_combo_item_symbol_text(struct nk_context *, enum nk_symbol_type, const char *, int, nk_flags alignment);
NK_API void
nk_combo_close(struct nk_context *);
NK_API void
nk_combo_end(struct nk_context *);
/* =============================================================================
 *
 *                                  CONTEXTUAL
 *
 * ============================================================================= */
NK_API nk_bool
nk_contextual_begin(struct nk_context *, nk_flags, struct nk_vec2, struct nk_rect trigger_bounds);
NK_API nk_bool
nk_contextual_item_text(struct nk_context *, const char *, int, nk_flags align);
NK_API nk_bool
nk_contextual_item_label(struct nk_context *, const char *, nk_flags align);
NK_API nk_bool
nk_contextual_item_image_label(struct nk_context *, struct nk_image, const char *, nk_flags alignment);
NK_API nk_bool
nk_contextual_item_image_text(struct nk_context *, struct nk_image, const char *, int len, nk_flags alignment);
NK_API nk_bool
nk_contextual_item_symbol_label(struct nk_context *, enum nk_symbol_type, const char *, nk_flags alignment);
NK_API nk_bool
nk_contextual_item_symbol_text(struct nk_context *, enum nk_symbol_type, const char *, int, nk_flags alignment);
NK_API void
nk_contextual_close(struct nk_context *);
NK_API void
nk_contextual_end(struct nk_context *);
/* =============================================================================
 *
 *                                  TOOLTIP
 *
 * ============================================================================= */
NK_API void
nk_tooltip(struct nk_context *, const char *);
NK_API void
nk_tooltip_offset(struct nk_context *ctx, const char *text, enum nk_tooltip_pos position, struct nk_vec2 offset);
NK_API void
nk_tooltip_text(struct nk_context *, const char *, int);
NK_API void
nk_tooltip_text_offset(
  struct nk_context *ctx, const char *text, int len, enum nk_tooltip_pos position, struct nk_vec2 offset);

#ifdef NK_INCLUDE_STANDARD_VARARGS
NK_API void
nk_tooltipf(struct nk_context *, NK_PRINTF_FORMAT_STRING const char *, ...) NK_PRINTF_VARARG_FUNC(2);
NK_API void
nk_tooltipfv(struct nk_context *, NK_PRINTF_FORMAT_STRING const char *, va_list) NK_PRINTF_VALIST_FUNC(2);
NK_API void
nk_tooltipf_offset(struct nk_context *, enum nk_tooltip_pos, struct nk_vec2, NK_PRINTF_FORMAT_STRING const char *, ...)
  NK_PRINTF_VARARG_FUNC(4);
NK_API void
nk_tooltipfv_offset(
  struct nk_context *, enum nk_tooltip_pos, struct nk_vec2, NK_PRINTF_FORMAT_STRING const char *, va_list)
  NK_PRINTF_VALIST_FUNC(4);
#endif

NK_API nk_bool
nk_tooltip_begin(struct nk_context *, float width);
NK_API nk_bool
nk_tooltip_begin_offset(struct nk_context *, float, enum nk_tooltip_pos, struct nk_vec2);
NK_API void
nk_tooltip_end(struct nk_context *);
/* =============================================================================
 *
 *                                  MENU
 *
 * ============================================================================= */
NK_API void
nk_menubar_begin(struct nk_context *);
NK_API void
nk_menubar_end(struct nk_context *);
NK_API nk_bool
nk_menu_begin_text(struct nk_context *, const char *title, int title_len, nk_flags align, struct nk_vec2 size);
NK_API nk_bool
nk_menu_begin_label(struct nk_context *, const char *, nk_flags align, struct nk_vec2 size);
NK_API nk_bool
nk_menu_begin_image(struct nk_context *, const char *, struct nk_image, struct nk_vec2 size);
NK_API nk_bool
nk_menu_begin_image_text(struct nk_context *, const char *, int, nk_flags align, struct nk_image, struct nk_vec2 size);
NK_API nk_bool
nk_menu_begin_image_label(struct nk_context *, const char *, nk_flags align, struct nk_image, struct nk_vec2 size);
NK_API nk_bool
nk_menu_begin_symbol(struct nk_context *, const char *, enum nk_symbol_type, struct nk_vec2 size);
NK_API nk_bool
nk_menu_begin_symbol_text(
  struct nk_context *, const char *, int, nk_flags align, enum nk_symbol_type, struct nk_vec2 size);
NK_API nk_bool
nk_menu_begin_symbol_label(struct nk_context *, const char *, nk_flags align, enum nk_symbol_type, struct nk_vec2 size);
NK_API nk_bool
nk_menu_item_text(struct nk_context *, const char *, int, nk_flags align);
NK_API nk_bool
nk_menu_item_label(struct nk_context *, const char *, nk_flags alignment);
NK_API nk_bool
nk_menu_item_image_label(struct nk_context *, struct nk_image, const char *, nk_flags alignment);
NK_API nk_bool
nk_menu_item_image_text(struct nk_context *, struct nk_image, const char *, int len, nk_flags alignment);
NK_API nk_bool
nk_menu_item_symbol_text(struct nk_context *, enum nk_symbol_type, const char *, int, nk_flags alignment);
NK_API nk_bool
nk_menu_item_symbol_label(struct nk_context *, enum nk_symbol_type, const char *, nk_flags alignment);
NK_API void
nk_menu_close(struct nk_context *);
NK_API void
nk_menu_end(struct nk_context *);
/* =============================================================================
 *
 *                                  STYLE
 *
 * ============================================================================= */

#define NK_WIDGET_DISABLED_FACTOR 0.5f

enum nk_style_colors {
  NK_COLOR_TEXT,
  NK_COLOR_WINDOW,
  NK_COLOR_HEADER,
  NK_COLOR_BORDER,
  NK_COLOR_BUTTON,
  NK_COLOR_BUTTON_HOVER,
  NK_COLOR_BUTTON_ACTIVE,
  NK_COLOR_TOGGLE,
  NK_COLOR_TOGGLE_HOVER,
  NK_COLOR_TOGGLE_CURSOR,
  NK_COLOR_SELECT,
  NK_COLOR_SELECT_ACTIVE,
  NK_COLOR_SLIDER,
  NK_COLOR_SLIDER_CURSOR,
  NK_COLOR_SLIDER_CURSOR_HOVER,
  NK_COLOR_SLIDER_CURSOR_ACTIVE,
  NK_COLOR_PROPERTY,
  NK_COLOR_EDIT,
  NK_COLOR_EDIT_CURSOR,
  NK_COLOR_COMBO,
  NK_COLOR_CHART,
  NK_COLOR_CHART_COLOR,
  NK_COLOR_CHART_COLOR_HIGHLIGHT,
  NK_COLOR_SCROLLBAR,
  NK_COLOR_SCROLLBAR_CURSOR,
  NK_COLOR_SCROLLBAR_CURSOR_HOVER,
  NK_COLOR_SCROLLBAR_CURSOR_ACTIVE,
  NK_COLOR_TAB_HEADER,
  NK_COLOR_KNOB,
  NK_COLOR_KNOB_CURSOR,
  NK_COLOR_KNOB_CURSOR_HOVER,
  NK_COLOR_KNOB_CURSOR_ACTIVE,
  NK_COLOR_COUNT
};

enum nk_style_cursor {
  NK_CURSOR_ARROW,
  NK_CURSOR_TEXT,
  NK_CURSOR_MOVE,
  NK_CURSOR_RESIZE_VERTICAL,
  NK_CURSOR_RESIZE_HORIZONTAL,
  NK_CURSOR_RESIZE_TOP_LEFT_DOWN_RIGHT,
  NK_CURSOR_RESIZE_TOP_RIGHT_DOWN_LEFT,
  NK_CURSOR_COUNT
};

NK_API const struct nk_color nk_default_color_style[NK_COLOR_COUNT];
NK_API const char           *nk_color_names[NK_COLOR_COUNT];

NK_API void
nk_style_default(struct nk_context *);
NK_API void
nk_style_from_table(struct nk_context *, const struct nk_color *);
NK_API void
nk_style_load_cursor(struct nk_context *, enum nk_style_cursor, const struct nk_cursor *);
NK_API void
nk_style_load_all_cursors(struct nk_context *, const struct nk_cursor *);
NK_API const char *nk_style_get_color_by_name(enum nk_style_colors);

/** Built-in color schemes (nk_style_default is NK_THEME_DARK_TEAL). */
enum nk_style_theme {
  NK_THEME_DARK_TEAL,
  NK_THEME_DARK_BLUE,
  NK_THEME_LIGHT,
  NK_THEME_COUNT
};

/** The color table of a theme, for nk_style_from_table. */
NK_API const struct nk_color *
nk_style_theme_table(enum nk_style_theme theme);
NK_API void
nk_style_from_theme(struct nk_context *, enum nk_style_theme theme);
/** Sets the default face and resets font_size to font->height. */
NK_API void
nk_style_set_font(struct nk_context *, const struct nk_user_font *);
NK_API void
nk_style_set_font_size(struct nk_context *, float);
NK_API nk_bool
nk_style_set_cursor(struct nk_context *, enum nk_style_cursor);
NK_API void
nk_style_show_cursor(struct nk_context *);
NK_API void
nk_style_hide_cursor(struct nk_context *);

/** Temporarily switches faces without changing font_size. */
NK_API nk_bool
nk_style_push_font(struct nk_context *, const struct nk_user_font *);
NK_API nk_bool
nk_style_push_font_size(struct nk_context *, float);
NK_API nk_bool
nk_style_push_float(struct nk_context *, float *, float);
NK_API nk_bool
nk_style_push_vec2(struct nk_context *, struct nk_vec2 *, struct nk_vec2);
NK_API nk_bool
nk_style_push_style_item(struct nk_context *, struct nk_style_item *, struct nk_style_item);
NK_API nk_bool
nk_style_push_flags(struct nk_context *, nk_flags *, nk_flags);
NK_API nk_bool
nk_style_push_color(struct nk_context *, struct nk_color *, struct nk_color);

NK_API nk_bool
nk_style_pop_font(struct nk_context *);
NK_API nk_bool
nk_style_pop_font_size(struct nk_context *);
NK_API nk_bool
nk_style_pop_float(struct nk_context *);
NK_API nk_bool
nk_style_pop_vec2(struct nk_context *);
NK_API nk_bool
nk_style_pop_style_item(struct nk_context *);
NK_API nk_bool
nk_style_pop_flags(struct nk_context *);
NK_API nk_bool
nk_style_pop_color(struct nk_context *);
/* =============================================================================
 *
 *                                  COLOR
 *
 * ============================================================================= */
NK_API struct nk_color
nk_rgb(int r, int g, int b);
NK_API struct nk_color
nk_rgb_iv(const int *rgb);
NK_API struct nk_color
nk_rgb_bv(const nk_byte *rgb);
NK_API struct nk_color
nk_rgb_f(float r, float g, float b);
NK_API struct nk_color
nk_rgb_fv(const float *rgb);
NK_API struct nk_color
nk_rgb_cf(struct nk_colorf c);
NK_API struct nk_color
nk_rgb_hex(const char *rgb);
NK_API struct nk_color
nk_rgb_factor(struct nk_color col, float factor);

NK_API struct nk_color
nk_rgba(int r, int g, int b, int a);
NK_API struct nk_color
nk_rgba_u32(nk_uint v);
NK_API struct nk_color
nk_rgba_iv(const int *rgba);
NK_API struct nk_color
nk_rgba_bv(const nk_byte *rgba);
NK_API struct nk_color
nk_rgba_f(float r, float g, float b, float a);
NK_API struct nk_color
nk_rgba_fv(const float *rgba);
NK_API struct nk_color
nk_rgba_cf(struct nk_colorf c);
NK_API struct nk_color
nk_rgba_hex(const char *rgb);

NK_API struct nk_colorf
nk_hsva_colorf(float h, float s, float v, float a);
NK_API struct nk_colorf
nk_hsva_colorfv(const float *c);
NK_API void
nk_colorf_hsva_f(float *out_h, float *out_s, float *out_v, float *out_a, struct nk_colorf in);
NK_API void
nk_colorf_hsva_fv(float *hsva, struct nk_colorf in);

NK_API struct nk_color
nk_hsv(int h, int s, int v);
NK_API struct nk_color
nk_hsv_iv(const int *hsv);
NK_API struct nk_color
nk_hsv_bv(const nk_byte *hsv);
NK_API struct nk_color
nk_hsv_f(float h, float s, float v);
NK_API struct nk_color
nk_hsv_fv(const float *hsv);

NK_API struct nk_color
nk_hsva(int h, int s, int v, int a);
NK_API struct nk_color
nk_hsva_iv(const int *hsva);
NK_API struct nk_color
nk_hsva_bv(const nk_byte *hsva);
NK_API struct nk_color
nk_hsva_f(float h, float s, float v, float a);
NK_API struct nk_color
nk_hsva_fv(const float *hsva);

/* color (conversion nuklear --> user) */
NK_API void
nk_color_f(float *r, float *g, float *b, float *a, struct nk_color);
NK_API void
nk_color_fv(float *rgba_out, struct nk_color);
NK_API struct nk_colorf nk_color_cf(struct nk_color);
NK_API void
nk_color_d(double *r, double *g, double *b, double *a, struct nk_color);
NK_API void
nk_color_dv(double *rgba_out, struct nk_color);

NK_API nk_uint nk_color_u32(struct nk_color);
NK_API void
nk_color_hex_rgba(char *output, struct nk_color);
NK_API void
nk_color_hex_rgb(char *output, struct nk_color);

NK_API void
nk_color_hsv_i(int *out_h, int *out_s, int *out_v, struct nk_color);
NK_API void
nk_color_hsv_b(nk_byte *out_h, nk_byte *out_s, nk_byte *out_v, struct nk_color);
NK_API void
nk_color_hsv_iv(int *hsv_out, struct nk_color);
NK_API void
nk_color_hsv_bv(nk_byte *hsv_out, struct nk_color);
NK_API void
nk_color_hsv_f(float *out_h, float *out_s, float *out_v, struct nk_color);
NK_API void
nk_color_hsv_fv(float *hsv_out, struct nk_color);

NK_API void
nk_color_hsva_i(int *h, int *s, int *v, int *a, struct nk_color);
NK_API void
nk_color_hsva_b(nk_byte *h, nk_byte *s, nk_byte *v, nk_byte *a, struct nk_color);
NK_API void
nk_color_hsva_iv(int *hsva_out, struct nk_color);
NK_API void
nk_color_hsva_bv(nk_byte *hsva_out, struct nk_color);
NK_API void
nk_color_hsva_f(float *out_h, float *out_s, float *out_v, float *out_a, struct nk_color);
NK_API void
nk_color_hsva_fv(float *hsva_out, struct nk_color);
/* =============================================================================
 *
 *                                  IMAGE
 *
 * ============================================================================= */
NK_API nk_handle
nk_handle_ptr(void *);
NK_API nk_handle
nk_handle_id(int);
NK_API struct nk_image nk_image_handle(nk_handle);
NK_API struct nk_image
nk_image_ptr(void *);
NK_API struct nk_image
nk_image_id(int);
NK_API nk_bool
nk_image_is_subimage(const struct nk_image *img);
NK_API struct nk_image
nk_subimage_ptr(void *, nk_ushort w, nk_ushort h, struct nk_rect sub_region);
NK_API struct nk_image
nk_subimage_id(int, nk_ushort w, nk_ushort h, struct nk_rect sub_region);
NK_API struct nk_image
nk_subimage_handle(nk_handle, nk_ushort w, nk_ushort h, struct nk_rect sub_region);
/* =============================================================================
 *
 *                                  9-SLICE
 *
 * ============================================================================= */
NK_API struct nk_nine_slice
nk_nine_slice_handle(nk_handle, nk_ushort l, nk_ushort t, nk_ushort r, nk_ushort b);
NK_API struct nk_nine_slice
nk_nine_slice_ptr(void *, nk_ushort l, nk_ushort t, nk_ushort r, nk_ushort b);
NK_API struct nk_nine_slice
nk_nine_slice_id(int, nk_ushort l, nk_ushort t, nk_ushort r, nk_ushort b);
NK_API int
nk_nine_slice_is_sub9slice(const struct nk_nine_slice *img);
NK_API struct nk_nine_slice
nk_sub9slice_ptr(
  void *, nk_ushort w, nk_ushort h, struct nk_rect sub_region, nk_ushort l, nk_ushort t, nk_ushort r, nk_ushort b);
NK_API struct nk_nine_slice
nk_sub9slice_id(
  int, nk_ushort w, nk_ushort h, struct nk_rect sub_region, nk_ushort l, nk_ushort t, nk_ushort r, nk_ushort b);
NK_API struct nk_nine_slice
nk_sub9slice_handle(
  nk_handle, nk_ushort w, nk_ushort h, struct nk_rect sub_region, nk_ushort l, nk_ushort t, nk_ushort r, nk_ushort b);
/* =============================================================================
 *
 *                                  MATH
 *
 * ============================================================================= */
NK_API nk_hash
nk_murmur_hash(const void *key, int len, nk_hash seed);
NK_API void
nk_triangle_from_direction(struct nk_vec2 *result, struct nk_rect r, float pad_x, float pad_y, enum nk_heading);

NK_API struct nk_vec2
nk_vec2(float x, float y);
NK_API struct nk_vec2
nk_vec2i(int x, int y);
NK_API struct nk_vec2
nk_vec2v(const float *xy);
NK_API struct nk_vec2
nk_vec2iv(const int *xy);

NK_API struct nk_rect
nk_get_null_rect(void);
NK_API struct nk_rect
nk_rect(float x, float y, float w, float h);
NK_API struct nk_rect
nk_recti(int x, int y, int w, int h);
NK_API struct nk_rect
nk_recta(struct nk_vec2 pos, struct nk_vec2 size);
NK_API struct nk_rect
nk_rectv(const float *xywh);
NK_API struct nk_rect
nk_rectiv(const int *xywh);
NK_API struct nk_vec2 nk_rect_pos(struct nk_rect);
NK_API struct nk_vec2 nk_rect_size(struct nk_rect);
/* =============================================================================
 *
 *                                  STRING
 *
 * ============================================================================= */
NK_API int
nk_strlen(const char *str);
NK_API int
nk_stricmp(const char *s1, const char *s2);
NK_API int
nk_stricmpn(const char *s1, const char *s2, int n);
NK_API int
nk_strtoi(const char *str, char **endptr);
NK_API float
nk_strtof(const char *str, char **endptr);

#ifndef NK_STRTOD
#  define NK_STRTOD nk_strtod
#  define NK_STRTOD_NEEDED

NK_API double
nk_strtod(const char *str, char **endptr);
#endif

/* =============================================================================
 *
 *                                  UTF-8
 *
 * ============================================================================= */
NK_API int
nk_utf_decode(const char *, nk_rune *, int);
NK_API int
nk_utf_encode(nk_rune, char *, int);
NK_API int
nk_utf_len(const char *, int byte_len);
NK_API const char *
nk_utf_at(const char *buffer, int length, int index, nk_rune *unicode, int *len);
/* ===============================================================
 *
 *                          FONT
 *
 * ===============================================================*/
/**
 * \page Font
 *
 * Text measurement and drawing always go through the configured shaping backend.
 * A font identifies one face and provides glyph images by font-specific glyph ID.
 * `height` is the face's default UI size; `nk_style_push_font_size` can override it.
 *
 * The optional glyph atlas (NK_INCLUDE_GLYPH_ATLAS) renders glyphs on demand with stb_truetype.
 * Shaping is independent of it, so another rasterizer may implement query_glyph instead.
 */
struct nk_user_font_glyph;
typedef nk_uint nk_glyph_id;
typedef void (*nk_query_font_glyph_id_f)(
  nk_handle handle, float font_height, struct nk_user_font_glyph *glyph, nk_glyph_id glyph_id);

#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
struct nk_user_font_glyph {
  struct nk_vec2 uv[2];         /**!< texture coordinates */
  struct nk_vec2 offset;        /**!< bitmap top-left relative to the glyph origin and shared text baseline */
  float          width, height; /**!< size of the glyph  */
  float          xadvance;      /**!< offset to the next glyph */
};
#endif

struct nk_user_font {
  nk_handle userdata; /**!< user provided font handle */
  float     height;   /**!< default font size */
#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
  nk_query_font_glyph_id_f query_glyph; /**!< glyph-id callback used by shaped text */
  nk_handle                texture;     /**!< texture handle to the used font atlas or texture */
#endif
};

/**
 * Backend-neutral output of a text shaping operation.
 *
 * Source offsets are byte offsets into the original UTF-8 string.
 * Clusters are stored in logical source order.
 * Runs and the glyphs inside each run are stored in *visual order*.
 * All metrics are normalized to pixels at the requested font height before they enter this representation.
 *
 * These structures are non-owning views.
 * The producer of an nk_text_shape must keep the source and all arrays alive while the shape is consumed.
 * Nuklear will copy them when persistent ownership is required (for example, by a text cache).
 */
enum nk_text_direction {
  NK_TEXT_DIRECTION_INVALID = 0,
  NK_TEXT_DIRECTION_LTR,
  NK_TEXT_DIRECTION_RTL,
  NK_TEXT_DIRECTION_TTB,
  NK_TEXT_DIRECTION_BTT
};

enum nk_text_boundary_flags {
  NK_TEXT_BOUNDARY_NONE       = 0,
  NK_TEXT_BOUNDARY_GRAPHEME   = NK_FLAG(0),
  NK_TEXT_BOUNDARY_WORD       = NK_FLAG(1),
  NK_TEXT_BOUNDARY_LINE_SOFT  = NK_FLAG(2),
  NK_TEXT_BOUNDARY_LINE_HARD  = NK_FLAG(3),
  NK_TEXT_BOUNDARY_PARAGRAPH  = NK_FLAG(4)
};

struct nk_text_glyph {
  nk_glyph_id id;          /**!< font-specific glyph identifier (not a unicode codepoint!!) */
  int         cluster_idx; /**!< index into nk_text_shape.clusters */
  float       offset_x;    /**!< drawing offset from the current pen position (in pixels) */
  float       offset_y;
  float       advance_x;   /**!< pen position after drawing this glyph (in pixels) */
  float       advance_y;
};

struct nk_text_boundary {
  int      source_offset; /**!< UTF-8 byte offset at which this boundary occurs */
  nk_flags flags;         /**!< nk_text_boundary_flags present at this offset */
};

struct nk_text_cluster {
  int source_begin; /**!< inclusive UTF-8 byte offset */
  int source_end;   /**!< exclusive UTF-8 byte offset */
  int glyph_begin;  /**!< first associated glyph in the visual glyph array */
  int glyph_count;  /**!< associated glyph count (may be zero for controls) */
};

struct nk_text_run {
  const struct nk_user_font *font; /**!< font selected for this run */
  int                        source_begin;
  int                        source_end;
  int                        glyph_begin;
  int                        glyph_count;
  enum nk_text_direction     direction;
  unsigned int               bidi_level;
};

struct nk_text_shape {
  char                    *source;
  int                      source_len;
  struct nk_text_boundary *boundaries;
  int                      num_boundaries;
  struct nk_text_cluster  *clusters;
  int                      num_clusters;
  struct nk_text_run      *runs;
  int                      num_runs;
  struct nk_text_glyph    *glyphs;
  int                      num_glyphs;
  float                    baseline; /**!< shared glyph baseline measured from the top of the line */
  struct nk_vec2           advance;
};

enum nk_text_affinity {
  NK_TEXT_AFFINITY_LEADING,
  NK_TEXT_AFFINITY_TRAILING
};

struct nk_text_cursor {
  int                   source_offset;
  float                 x;
  enum nk_text_affinity affinity;
};

struct nk_text_selection_span {
  float x;
  float width;
};

struct nk_text_selection_iterator {
  const struct nk_text_shape *shape;
  int                         source_begin;
  int                         source_end;
  int                         run_idx;
  int                         glyph_idx;
  float                       pen_x;
  float                       pending_x;
  float                       pending_width;
  nk_bool                     has_pending;
};

struct nk_text_wrap_line {
  int      source_begin;
  int      source_end;
  float    width;
  nk_flags break_flags;
};

struct nk_text_wrap_iterator {
  const struct nk_text_shape *shape;
  float                       max_width;
  int                         source_offset;
  int                         cluster_idx;
  int                         boundary_idx;
};

#define NK_TEXT_TAG(A, B, C, D)    \
  (((nk_uint)(nk_byte)(A) << 24) | \
   ((nk_uint)(nk_byte)(B) << 16) | \
   ((nk_uint)(nk_byte)(C) <<  8) | \
   ((nk_uint)(nk_byte)(D) <<  0))

struct nk_text_feature {
  nk_uint tag;   /**!< OpenType-style tag (created with NK_TEXT_TAG) */
  int     value; /**!< feature value (zero disables the feature) */
};

struct nk_text_request {
  const char                   *source;
  int                           source_len;
  const struct nk_user_font    *font;        /**!< preferred font; a backend may select fallback fonts */
  float                         font_height; /**!< requested output size in pixels */
  enum nk_text_direction        direction;   /**!< INVALID requests automatic direction detection */
  nk_uint                       script_tag;  /**!< zero requests automatic script detection */
  const char                   *lang;        /**!< optional BCP-47 tag; it need not be NUL-terminated */
  int                           lang_len;
  const struct nk_text_feature *features;
  int                           num_features;
};

/**
 * Optional append-only storage used by shaping backends while their output size is unknown.
 * A list stores one fixed-size item type. The caller chooses the buffer that owns its chunks
 * and may flatten the list into the same or a different buffer.
 */
#ifndef NK_TEXT_CHUNK_DATA_SIZE
#define NK_TEXT_CHUNK_DATA_SIZE 512
#endif

#ifndef NK_TEXT_CACHE_BUCKET_COUNT
#define NK_TEXT_CACHE_BUCKET_COUNT 1024
#endif

struct nk_text_chunk {
  struct nk_text_chunk *next;
  nk_size               used;
  nk_byte               data[NK_TEXT_CHUNK_DATA_SIZE];
};

struct nk_text_chunk_list {
  struct nk_text_chunk *first;
  struct nk_text_chunk *last;
  nk_size               item_size;
  nk_uint               count;
};

NK_API void
nk_text_chunk_list_init(struct nk_text_chunk_list *list, nk_size item_size);
NK_API nk_bool
nk_text_chunk_list_push(struct nk_text_chunk_list *list, struct nk_buffer *buffer, const void *item);
NK_API void *
nk_text_chunk_list_flatten(const struct nk_text_chunk_list *list, struct nk_buffer *buffer, nk_size alignment);

/** Builds a shape using the supplied cache buffer. */
typedef struct nk_text_shape *(*nk_text_shape_build_f)(nk_handle userdata, struct nk_buffer *cache, const struct nk_text_request *request);

struct nk_text_backend {
  nk_handle             userdata;
  nk_text_shape_build_f build;
  struct nk_buffer     *temporary; /**!< caller-owned output buffer used when a shape cannot be cached */
};

/** Reserves the cache from the end of an unused context created by nk_init_fixed. */
NK_API nk_bool
nk_text_memory_init_fixed(struct nk_context *ctx, nk_size cache_size);

/** Caller memory for the text cache; it never grows or frees. About 3 KB per short label. */
NK_API nk_bool
nk_text_memory_init(struct nk_context *ctx, void *memory, nk_size size);

/** Invalidates all cached text measurements and shapes, then reuses their memory. */
NK_API void
nk_text_memory_clear(struct nk_context *ctx);

/** Copies the backend descriptor into the context and invalidates its text cache. */
NK_API void
nk_text_backend_set(struct nk_context *ctx, const struct nk_text_backend *backend);

/** A cached shape stays valid until nk_clear; without room, until the next shaping call. */
NK_API struct nk_text_shape *
nk_text_shape_build(struct nk_context *ctx, const struct nk_text_request *request);
NK_API float
nk_text_shape_width(const struct nk_text_shape *shape, int source_begin, int source_end);
NK_API int
nk_text_shape_boundary_previous(const struct nk_text_shape *shape, int source_offset, nk_flags flags);
NK_API int
nk_text_shape_boundary_next(const struct nk_text_shape *shape, int source_offset, nk_flags flags);
NK_API struct nk_text_cursor
nk_text_shape_cursor_at(const struct nk_text_shape *shape, int source_offset, enum nk_text_affinity affinity);
NK_API struct nk_text_cursor
nk_text_shape_hit_test(const struct nk_text_shape *shape, float x);
NK_API struct nk_text_cursor
nk_text_shape_cursor_move(const struct nk_text_shape *shape, struct nk_text_cursor cursor, int direction);
NK_API void
nk_text_selection_iterator_begin(struct nk_text_selection_iterator *iterator, const struct nk_text_shape *shape, int source_begin, int source_end);
NK_API nk_bool
nk_text_selection_iterator_next(struct nk_text_selection_iterator *iterator, struct nk_text_selection_span *span);
NK_API void
nk_text_wrap_iterator_begin(struct nk_text_wrap_iterator *iterator, const struct nk_text_shape *shape, float max_width);
NK_API nk_bool
nk_text_wrap_iterator_next(struct nk_text_wrap_iterator *iterator, struct nk_text_wrap_line *line);
/** Returns a cached width, storing only the request key and width until a full shape is needed. */
NK_API float
nk_text_width(struct nk_context *ctx, const struct nk_user_font *font, float height, const char *text, int len);


/* ==============================================================
 *
 *                          MEMORY BUFFER
 *
 * ===============================================================*/
/**
 * \page Memory Buffer
 * A basic (double)-buffer with linear allocation and resetting as only
 * freeing policy. The buffer's main purpose is to control all memory management
 * inside the GUI toolkit and still leave memory control as much as possible in
 * the hand of the user while also making sure the library is easy to use if
 * not as much control is needed.
 * In general all memory inside this library can be provided from the user in
 * three different ways.
 *
 * The first way and the one providing most control is by just passing a fixed
 * size memory block. In this case all control lies in the hand of the user
 * since he can exactly control where the memory comes from and how much memory
 * the library should consume. Of course using the fixed size API removes the
 * ability to automatically resize a buffer if not enough memory is provided so
 * you have to take over the resizing. While being a fixed sized buffer sounds
 * quite limiting, it is very effective in this library since the actual memory
 * consumption is quite stable and has a fixed upper bound for a lot of cases.
 *
 * If you don't want to think about how much memory the library should allocate
 * at all time or have a very dynamic UI with unpredictable memory consumption
 * habits but still want control over memory allocation you can use the dynamic
 * allocator based API. The allocator consists of two callbacks for allocating
 * and freeing memory and optional userdata so you can plugin your own allocator.
 *
 * The final and easiest way can be used by defining
 * NK_INCLUDE_DEFAULT_ALLOCATOR which uses the standard library memory
 * allocation functions malloc and free and takes over complete control over
 * memory in this library.
 */

struct nk_memory_status {
  void        *memory;
  unsigned int type;
  nk_size      size;
  nk_size      allocated;
  nk_size      needed;
  nk_size      calls;
};

enum nk_allocation_type { NK_BUFFER_FIXED, NK_BUFFER_DYNAMIC };

enum nk_buffer_allocation_type { NK_BUFFER_FRONT, NK_BUFFER_BACK, NK_BUFFER_MAX };

struct nk_buffer_marker {
  nk_bool active;
  nk_size offset;
};

struct nk_memory {
  void   *ptr;
  nk_size size;
};

struct nk_buffer {
  struct nk_buffer_marker marker[NK_BUFFER_MAX]; /**!< buffer marker to free a buffer to a certain offset */
  struct nk_allocator     pool;                  /**!< allocator callback for dynamic buffers */
  enum nk_allocation_type type;                  /**!< memory management type */
  struct nk_memory        memory;                /**!< memory and size of the current memory block */
  float                   grow_factor;           /**!< growing factor for dynamic memory management */
  nk_size                 allocated;             /**!< total amount of memory allocated */
  nk_size                 needed;                /**!< totally consumed memory given that enough memory is present */
  nk_size                 calls;                 /**!< number of allocation calls */
  nk_size                 size;                  /**!< current size of the buffer */
};

#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
NK_API void
nk_buffer_init_default(struct nk_buffer *);
#endif

NK_API void
nk_buffer_init(struct nk_buffer *, const struct nk_allocator *, nk_size size);
NK_API void
nk_buffer_init_fixed(struct nk_buffer *, void *memory, nk_size size);
NK_API void
nk_buffer_info(struct nk_memory_status *, const struct nk_buffer *);
NK_API void
nk_buffer_push(
  struct nk_buffer *, enum nk_buffer_allocation_type type, const void *memory, nk_size size, nk_size align);
NK_API void
nk_buffer_mark(struct nk_buffer *, enum nk_buffer_allocation_type type);
NK_API void
nk_buffer_reset(struct nk_buffer *, enum nk_buffer_allocation_type type);
NK_API void
nk_buffer_clear(struct nk_buffer *);
NK_API void
nk_buffer_free(struct nk_buffer *);
NK_API void *
nk_buffer_memory(struct nk_buffer *);
NK_API const void *
nk_buffer_memory_const(const struct nk_buffer *);
NK_API nk_size
nk_buffer_total(const struct nk_buffer *);

#ifdef NK_INCLUDE_GLYPH_ATLAS
/**
 * \page Glyph atlas
 * Fonts render glyphs on first use into one RGBA texture shared by all fonts. Glyphs are never
 * evicted: a glyph that does not fit is drawn empty.
 *
 *   nk_size size = nk_glyph_atlas_memory_size(1024, 1024, 4096);
 *   nk_glyph_atlas_init(&atlas, malloc(size), size, 1024, 1024, 4096);
 *   nk_glyph_atlas_set_texture(&atlas, nk_handle_id(texture));
 *   nk_font_init(&font, &atlas, ttf, ttf_size, 0, 16.0f);
 *   nk_style_set_font(ctx, &font.handle);
 *   ... per frame, after nk_convert:
 *   if (nk_glyph_atlas_dirty(&atlas, &x, &y, &w, &h)) upload(atlas.pixels, atlas.width, x, y, w, h);
 *   nk_glyph_atlas_clean(&atlas);
 */
struct nk_glyph_atlas_slot;
struct nk_font;

#  define NK_GLYPH_ATLAS_MAX_FONTS 16

struct nk_glyph_atlas {
  nk_handle                   texture; /**!< set with nk_glyph_atlas_set_texture */
  int                         width;
  int                         height;
  nk_byte                    *pixels; /**!< RGBA32 copy of the texture */
  struct nk_draw_null_texture null;   /**!< for nk_convert_config.tex_null */

  /* private */
  struct nk_buffer            memory;
  struct nk_allocator         scratch_alloc;
  nk_byte                    *scratch;
  nk_size                     scratch_size;
  nk_size                     scratch_used;
  struct nk_glyph_atlas_slot *slots;
  int                         slot_capacity; /**!< power of two */
  int                         slot_count;
  int                         max_glyphs;
  int                         pack_x, pack_y, pack_row_height;
  int                         dirty_x0, dirty_y0, dirty_x1, dirty_y1;
  nk_bool                     full;
  struct nk_font             *fonts[NK_GLYPH_ATLAS_MAX_FONTS];
  int                         font_count;
};

struct nk_font {
  struct nk_user_font    handle; /**!< for nk_style_set_font */
  struct nk_glyph_atlas *atlas;
  const void            *ttf; /**!< owned by the caller, kept while used */
  nk_size                ttf_size;
  void                  *info; /**!< private */
};

/** Bytes nk_glyph_atlas_init needs. */
NK_API nk_size
nk_glyph_atlas_memory_size(int width, int height, int max_glyphs);
/** Uses caller memory, kept while the atlas is used. */
NK_API nk_bool
nk_glyph_atlas_init(struct nk_glyph_atlas *, void *memory, nk_size size, int width, int height, int max_glyphs);
/** The texture the pixels are uploaded to. */
NK_API void
nk_glyph_atlas_set_texture(struct nk_glyph_atlas *, nk_handle texture);
/** True when pixels changed since nk_glyph_atlas_clean. */
NK_API nk_bool
nk_glyph_atlas_dirty(const struct nk_glyph_atlas *, int *x, int *y, int *w, int *h);
NK_API void
nk_glyph_atlas_clean(struct nk_glyph_atlas *);
/** A face of a TTF/OTF file; the font must not move afterwards. */
NK_API nk_bool
nk_font_init(struct nk_font *, struct nk_glyph_atlas *, const void *ttf, nk_size ttf_size, int face_index, float height);
#endif

/* ==============================================================
 *
 *                          STRING
 *
 * ===============================================================*/
/**  Basic string buffer which is only used in context with the text editor
 *  to manage and manipulate dynamic or fixed size string content. This is _NOT_
 *  the default string handling method. The only instance you should have any contact
 *  with this API is if you interact with an `nk_text_edit` object inside one of the
 *  copy and paste functions and even there only for more advanced cases. */
struct nk_str {
  struct nk_buffer buffer;
  int              len; /**!< in codepoints/runes/glyphs */
};

#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
NK_API void
nk_str_init_default(struct nk_str *);
#endif

NK_API void
nk_str_init(struct nk_str *, const struct nk_allocator *, nk_size size);
NK_API void
nk_str_init_fixed(struct nk_str *, void *memory, nk_size size);
NK_API void
nk_str_clear(struct nk_str *);
NK_API void
nk_str_free(struct nk_str *);

NK_API int
nk_str_append_text_char(struct nk_str *, const char *, int);
NK_API int
nk_str_append_str_char(struct nk_str *, const char *);
NK_API int
nk_str_append_text_utf8(struct nk_str *, const char *, int);
NK_API int
nk_str_append_str_utf8(struct nk_str *, const char *);
NK_API int
nk_str_append_text_runes(struct nk_str *, const nk_rune *, int);
NK_API int
nk_str_append_str_runes(struct nk_str *, const nk_rune *);

NK_API int
nk_str_insert_at_char(struct nk_str *, int pos, const char *, int);
NK_API int
nk_str_insert_at_rune(struct nk_str *, int pos, const char *, int);

NK_API int
nk_str_insert_text_char(struct nk_str *, int pos, const char *, int);
NK_API int
nk_str_insert_str_char(struct nk_str *, int pos, const char *);
NK_API int
nk_str_insert_text_utf8(struct nk_str *, int pos, const char *, int);
NK_API int
nk_str_insert_str_utf8(struct nk_str *, int pos, const char *);
NK_API int
nk_str_insert_text_runes(struct nk_str *, int pos, const nk_rune *, int);
NK_API int
nk_str_insert_str_runes(struct nk_str *, int pos, const nk_rune *);

NK_API void
nk_str_remove_chars(struct nk_str *, int len);
NK_API void
nk_str_remove_runes(struct nk_str *str, int len);
NK_API void
nk_str_delete_chars(struct nk_str *, int pos, int len);
NK_API void
nk_str_delete_runes(struct nk_str *, int pos, int len);

NK_API char *
nk_str_at_char(struct nk_str *, int pos);
NK_API char *
nk_str_at_rune(struct nk_str *, int pos, nk_rune *unicode, int *len);
NK_API nk_rune
nk_str_rune_at(const struct nk_str *, int pos);
NK_API const char *
nk_str_at_char_const(const struct nk_str *, int pos);
NK_API const char *
nk_str_at_const(const struct nk_str *, int pos, nk_rune *unicode, int *len);

NK_API char *
nk_str_get(struct nk_str *);
NK_API const char *
nk_str_get_const(const struct nk_str *);
NK_API int
nk_str_len(const struct nk_str *);
NK_API int
nk_str_len_char(const struct nk_str *);

/* ===============================================================
 *
 *                      TEXT EDITOR
 *
 * ===============================================================*/
/**
 * \page Text Editor
 * Editing text in this library is handled by either `nk_edit_string` or
 * `nk_edit_buffer`. But like almost everything in this library there are multiple
 * ways of doing it and a balance between control and ease of use with memory
 * as well as functionality controlled by flags.
 *
 * This library generally allows three different levels of memory control:
 * First of is the most basic way of just providing a simple char array with
 * string length. This method is probably the easiest way of handling simple
 * user text input. Main upside is complete control over memory while the biggest
 * downside in comparison with the other two approaches is missing undo/redo.
 *
 * For UIs that require undo/redo the second way was created. It is based on
 * a fixed size nk_text_edit struct, which has an internal undo/redo stack.
 * This is mainly useful if you want something more like a text editor but don't want
 * to have a dynamically growing buffer.
 *
 * The final way is using a dynamically growing nk_text_edit struct, which
 * has both a default version if you don't care where memory comes from and an
 * allocator version if you do. While the text editor is quite powerful for its
 * complexity I would not recommend editing gigabytes of data with it.
 * It is rather designed for uses cases which make sense for a GUI library not for
 * an full blown text editor.
 */

#ifndef NK_TEXTEDIT_UNDOSTATECOUNT
#  define NK_TEXTEDIT_UNDOSTATECOUNT 99
#endif

#ifndef NK_TEXTEDIT_UNDOCHARCOUNT
#  define NK_TEXTEDIT_UNDOCHARCOUNT 999
#endif

struct nk_text_edit;

struct nk_clipboard {
  nk_handle       userdata;
  nk_plugin_paste paste;
  nk_plugin_copy  copy;
};

struct nk_text_undo_record {
  int   where;
  short insert_length;
  short delete_length;
  short char_storage;
};

struct nk_text_undo_state {
  struct nk_text_undo_record undo_rec[NK_TEXTEDIT_UNDOSTATECOUNT];
  nk_rune                    undo_char[NK_TEXTEDIT_UNDOCHARCOUNT];
  short                      undo_point;
  short                      redo_point;
  short                      undo_char_point;
  short                      redo_char_point;
};

enum nk_text_edit_type {
  NK_TEXT_EDIT_SINGLE_LINE,
  NK_TEXT_EDIT_MULTI_LINE,
};

enum nk_text_edit_mode {
  NK_TEXT_EDIT_MODE_VIEW,
  NK_TEXT_EDIT_MODE_INSERT,
  NK_TEXT_EDIT_MODE_REPLACE,
};

struct nk_text_edit {
  struct nk_context   *context;
  struct nk_clipboard clip;
  struct nk_str       string;
  nk_plugin_filter    filter;
  struct nk_vec2      scrollbar;
  struct nk_vec2      scrollbar_prev_max;
  nk_uint             scrollbar_flags;

  int                       cursor;
  int                       select_start;
  int                       select_end;
  unsigned char             mode;
  unsigned char             cursor_at_end_of_line;
  unsigned char             initialized;
  unsigned char             has_preferred_x;
  unsigned char             single_line;
  unsigned char             active;
  unsigned char             cursor_affinity;
  unsigned char             select_start_affinity;
  float                     preferred_x;
  struct nk_text_undo_state undo;
};

/** filter function */
NK_API nk_bool
nk_filter_default(const struct nk_text_edit *, nk_rune unicode);
NK_API nk_bool
nk_filter_ascii(const struct nk_text_edit *, nk_rune unicode);
NK_API nk_bool
nk_filter_float(const struct nk_text_edit *, nk_rune unicode);
NK_API nk_bool
nk_filter_decimal(const struct nk_text_edit *, nk_rune unicode);
NK_API nk_bool
nk_filter_hex(const struct nk_text_edit *, nk_rune unicode);
NK_API nk_bool
nk_filter_oct(const struct nk_text_edit *, nk_rune unicode);
NK_API nk_bool
nk_filter_binary(const struct nk_text_edit *, nk_rune unicode);

/** text editor */
#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
NK_API void
nk_textedit_init_default(struct nk_text_edit *);
#endif

NK_API void
nk_textedit_init(struct nk_text_edit *, const struct nk_allocator *, nk_size size);
NK_API void
nk_textedit_init_fixed(struct nk_text_edit *, void *memory, nk_size size);
NK_API void
nk_textedit_free(struct nk_text_edit *);
NK_API void
nk_textedit_text(struct nk_text_edit *, const char *, int total_len);
NK_API void
nk_textedit_delete(struct nk_text_edit *, int where, int len);
NK_API void
nk_textedit_delete_selection(struct nk_text_edit *);
NK_API void
nk_textedit_select_all(struct nk_text_edit *);
NK_API nk_bool
nk_textedit_cut(struct nk_text_edit *);
NK_API nk_bool
nk_textedit_paste(struct nk_text_edit *, char const *, int len);
NK_API void
nk_textedit_undo(struct nk_text_edit *);
NK_API void
nk_textedit_redo(struct nk_text_edit *);

/* ===============================================================
 *
 *                          DRAWING
 *
 * ===============================================================*/
/**
 * \page Drawing
 * This library was designed to be render backend agnostic so it does
 * not draw anything to screen. Instead all drawn shapes, widgets
 * are made of, are buffered into memory and make up a command queue.
 * Each frame therefore fills the command buffer with draw commands
 * that then need to be executed by the user and his own render backend.
 * After that the command buffer needs to be cleared and a new frame can be
 * started. It is probably important to note that the command buffer is the main
 * drawing API and the optional vertex buffer API only takes this format and
 * converts it into a hardware accessible format.
 *
 * To use the command queue to draw your own widgets you can access the
 * command buffer of each window by calling `nk_window_get_canvas` after
 * previously having called `nk_begin`:
 *
 * ```c
 *     void draw_red_rectangle_widget(struct nk_context *ctx)
 *     {
 *         struct nk_command_buffer *canvas;
 *         struct nk_input *input = &ctx->input;
 *         canvas = nk_window_get_canvas(ctx);
 *
 *         struct nk_rect space;
 *         enum nk_widget_layout_states state;
 *         state = nk_widget(&space, ctx);
 *         if (!state) return;
 *
 *         if (state != NK_WIDGET_ROM)
 *             update_your_widget_by_user_input(...);
 *         nk_fill_rect(canvas, space, 0, nk_rgb(255,0,0));
 *     }
 *
 *     if (nk_begin(...)) {
 *         nk_layout_row_dynamic(ctx, 25, 1);
 *         draw_red_rectangle_widget(ctx);
 *     }
 *     nk_end(..)
 *
 * ```
 * Important to know if you want to create your own widgets is the `nk_widget`
 * call. It allocates space on the panel reserved for this widget to be used,
 * but also returns the state of the widget space. If your widget is not seen and does
 * not have to be updated it is '0' and you can just return. If it only has
 * to be drawn the state will be `NK_WIDGET_ROM` otherwise you can do both
 * update and draw your widget. The reason for separating is to only draw and
 * update what is actually necessary which is crucial for performance.
 */

enum nk_command_type {
  NK_COMMAND_NOP,
  NK_COMMAND_SCISSOR,
  NK_COMMAND_LINE,
  NK_COMMAND_CURVE,
  NK_COMMAND_RECT,
  NK_COMMAND_RECT_FILLED,
  NK_COMMAND_RECT_MULTI_COLOR,
  NK_COMMAND_CIRCLE,
  NK_COMMAND_CIRCLE_FILLED,
  NK_COMMAND_ARC,
  NK_COMMAND_ARC_FILLED,
  NK_COMMAND_TRIANGLE,
  NK_COMMAND_TRIANGLE_FILLED,
  NK_COMMAND_POLYGON,
  NK_COMMAND_POLYGON_FILLED,
  NK_COMMAND_POLYLINE,
  NK_COMMAND_TEXT,
  NK_COMMAND_IMAGE,
  NK_COMMAND_CUSTOM
};

/** command base and header of every command inside the buffer */
struct nk_command {
  enum nk_command_type type;
  nk_size              next;
#ifdef NK_INCLUDE_COMMAND_USERDATA
  nk_handle userdata;
#endif
};

struct nk_command_scissor {
  struct nk_command header;
  short             x, y;
  unsigned short    w, h;
};

struct nk_command_line {
  struct nk_command header;
  unsigned short    line_thickness;
  struct nk_vec2i   begin;
  struct nk_vec2i   end;
  struct nk_color   color;
};

struct nk_command_curve {
  struct nk_command header;
  unsigned short    line_thickness;
  struct nk_vec2i   begin;
  struct nk_vec2i   end;
  struct nk_vec2i   ctrl[2];
  struct nk_color   color;
};

struct nk_command_rect {
  struct nk_command header;
  unsigned short    rounding;
  unsigned short    line_thickness;
  short             x, y;
  unsigned short    w, h;
  struct nk_color   color;
};

struct nk_command_rect_filled {
  struct nk_command header;
  unsigned short    rounding;
  short             x, y;
  unsigned short    w, h;
  struct nk_color   color;
};

struct nk_command_rect_multi_color {
  struct nk_command header;
  short             x, y;
  unsigned short    w, h;
  struct nk_color   left;
  struct nk_color   top;
  struct nk_color   bottom;
  struct nk_color   right;
};

struct nk_command_triangle {
  struct nk_command header;
  unsigned short    line_thickness;
  struct nk_vec2i   a;
  struct nk_vec2i   b;
  struct nk_vec2i   c;
  struct nk_color   color;
};

struct nk_command_triangle_filled {
  struct nk_command header;
  struct nk_vec2i   a;
  struct nk_vec2i   b;
  struct nk_vec2i   c;
  struct nk_color   color;
};

struct nk_command_circle {
  struct nk_command header;
  short             x, y;
  unsigned short    line_thickness;
  unsigned short    w, h;
  struct nk_color   color;
};

struct nk_command_circle_filled {
  struct nk_command header;
  short             x, y;
  unsigned short    w, h;
  struct nk_color   color;
};

struct nk_command_arc {
  struct nk_command header;
  short             cx, cy;
  unsigned short    r;
  unsigned short    line_thickness;
  float             a[2];
  struct nk_color   color;
};

struct nk_command_arc_filled {
  struct nk_command header;
  short             cx, cy;
  unsigned short    r;
  float             a[2];
  struct nk_color   color;
};

struct nk_command_polygon {
  struct nk_command header;
  struct nk_color   color;
  unsigned short    line_thickness;
  unsigned short    point_count;
  struct nk_vec2i   points[1];
};

struct nk_command_polygon_filled {
  struct nk_command header;
  struct nk_color   color;
  unsigned short    point_count;
  struct nk_vec2i   points[1];
};

struct nk_command_polyline {
  struct nk_command header;
  struct nk_color   color;
  unsigned short    line_thickness;
  unsigned short    point_count;
  struct nk_vec2i   points[1];
};

struct nk_command_image {
  struct nk_command header;
  short             x, y;
  unsigned short    w, h;
  struct nk_image   img;
  struct nk_color   col;
};

typedef void (*nk_command_custom_callback)(
  void *canvas, short x, short y, unsigned short w, unsigned short h, nk_handle callback_data);

struct nk_command_custom {
  struct nk_command          header;
  short                      x, y;
  unsigned short             w, h;
  nk_handle                  callback_data;
  nk_command_custom_callback callback;
};

struct nk_command_text {
  struct nk_command          header;
  const struct nk_user_font *font;
  struct nk_color            background;
  struct nk_color            foreground;
  short                      x, y;
  unsigned short             w, h;
  float                      height;
  int                        length;
  char                       string[2];
};

enum nk_command_clipping { NK_CLIPPING_OFF = nk_false, NK_CLIPPING_ON = nk_true };

struct nk_command_buffer {
  struct nk_context *context;
  struct nk_buffer  *base;
  struct nk_rect     clip;
  int                use_clipping;
  nk_handle          userdata;
  nk_size            begin, end, last;
};

/** shape outlines */
NK_API void
nk_stroke_line(
  struct nk_command_buffer *b, float x0, float y0, float x1, float y1, float line_thickness, struct nk_color);
NK_API void
nk_stroke_curve(struct nk_command_buffer *,
                float,
                float,
                float,
                float,
                float,
                float,
                float,
                float,
                float line_thickness,
                struct nk_color);
NK_API void
nk_stroke_rect(struct nk_command_buffer *, struct nk_rect, float rounding, float line_thickness, struct nk_color);
NK_API void
nk_stroke_circle(struct nk_command_buffer *, struct nk_rect, float line_thickness, struct nk_color);
NK_API void
nk_stroke_arc(struct nk_command_buffer *,
              float cx,
              float cy,
              float radius,
              float a_min,
              float a_max,
              float line_thickness,
              struct nk_color);
NK_API void
nk_stroke_triangle(
  struct nk_command_buffer *, float, float, float, float, float, float, float line_thichness, struct nk_color);
NK_API void
nk_stroke_polyline(
  struct nk_command_buffer *, const float *points, int point_count, float line_thickness, struct nk_color col);
NK_API void
nk_stroke_polygon(
  struct nk_command_buffer *, const float *points, int point_count, float line_thickness, struct nk_color);

/** filled shades */
NK_API void
nk_fill_rect(struct nk_command_buffer *, struct nk_rect, float rounding, struct nk_color);
NK_API void
nk_fill_rect_multi_color(struct nk_command_buffer *,
                         struct nk_rect,
                         struct nk_color left,
                         struct nk_color top,
                         struct nk_color right,
                         struct nk_color bottom);
NK_API void
nk_fill_circle(struct nk_command_buffer *, struct nk_rect, struct nk_color);
NK_API void
nk_fill_arc(struct nk_command_buffer *, float cx, float cy, float radius, float a_min, float a_max, struct nk_color);
NK_API void
nk_fill_triangle(
  struct nk_command_buffer *, float x0, float y0, float x1, float y1, float x2, float y2, struct nk_color);
NK_API void
nk_fill_polygon(struct nk_command_buffer *, const float *points, int point_count, struct nk_color);

/** misc */
NK_API void
nk_draw_image(struct nk_command_buffer *, struct nk_rect, const struct nk_image *, struct nk_color);
NK_API void
nk_draw_nine_slice(struct nk_command_buffer *, struct nk_rect, const struct nk_nine_slice *, struct nk_color);
NK_API void
nk_draw_text(struct nk_command_buffer *,
             struct nk_rect,
             const char *text,
             int         len,
             const struct nk_user_font *,
             struct nk_color,
             struct nk_color);
NK_API void
nk_push_scissor(struct nk_command_buffer *, struct nk_rect);
NK_API void
nk_push_custom(struct nk_command_buffer *, struct nk_rect, nk_command_custom_callback, nk_handle usr);

/* ===============================================================
 *
 *                          INPUT
 *
 * ===============================================================*/
struct nk_mouse_button {
  nk_bool        down;
  unsigned int   clicked;
  struct nk_vec2 clicked_pos;
};

struct nk_mouse {
  struct nk_mouse_button buttons[NK_BUTTON_MAX];
  struct nk_vec2         pos;
#ifdef NK_BUTTON_TRIGGER_ON_RELEASE
  struct nk_vec2 down_pos;
#endif
  struct nk_vec2 prev;
  struct nk_vec2 delta;
  struct nk_vec2 scroll_delta;
  unsigned char  grab;
  unsigned char  grabbed;
  unsigned char  ungrab;
};

struct nk_key {
  nk_bool      down;
  unsigned int clicked;
};

struct nk_keyboard {
  struct nk_key keys[NK_KEY_MAX];
  char          text[NK_INPUT_MAX];
  int           text_len;
};

struct nk_input {
  struct nk_keyboard keyboard;
  struct nk_mouse    mouse;
};

NK_API nk_bool
nk_input_has_mouse_click(const struct nk_input *, enum nk_buttons);
NK_API nk_bool
nk_input_has_mouse_click_in_rect(const struct nk_input *, enum nk_buttons, struct nk_rect);
NK_API nk_bool
nk_input_has_mouse_click_in_button_rect(const struct nk_input *, enum nk_buttons, struct nk_rect);
NK_API nk_bool
nk_input_has_mouse_click_down_in_rect(const struct nk_input *, enum nk_buttons, struct nk_rect, nk_bool down);
NK_API nk_bool
nk_input_is_mouse_click_in_rect(const struct nk_input *, enum nk_buttons, struct nk_rect);
NK_API nk_bool
nk_input_is_mouse_click_down_in_rect(const struct nk_input *i, enum nk_buttons id, struct nk_rect b, nk_bool down);
NK_API nk_bool
nk_input_any_mouse_click_in_rect(const struct nk_input *, struct nk_rect);
NK_API nk_bool
nk_input_is_mouse_prev_hovering_rect(const struct nk_input *, struct nk_rect);
NK_API nk_bool
nk_input_is_mouse_hovering_rect(const struct nk_input *, struct nk_rect);
NK_API nk_bool
nk_input_is_mouse_moved(const struct nk_input *);
NK_API nk_bool
nk_input_mouse_clicked(const struct nk_input *, enum nk_buttons, struct nk_rect);
NK_API nk_bool
nk_input_is_mouse_down(const struct nk_input *, enum nk_buttons);
NK_API nk_bool
nk_input_is_mouse_pressed(const struct nk_input *, enum nk_buttons);
NK_API nk_bool
nk_input_is_mouse_released(const struct nk_input *, enum nk_buttons);
NK_API nk_bool
nk_input_is_key_pressed(const struct nk_input *, enum nk_keys);
NK_API nk_bool
nk_input_is_key_released(const struct nk_input *, enum nk_keys);
NK_API nk_bool
nk_input_is_key_down(const struct nk_input *, enum nk_keys);

/* ===============================================================
 *
 *                          DRAW LIST
 *
 * ===============================================================*/
#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
/**
 * \page "Draw List"
 * The optional vertex buffer draw list provides a 2D drawing context
 * with antialiasing functionality which takes basic filled or outlined shapes
 * or a path and outputs vertexes, elements and draw commands.
 * The actual draw list API is not required to be used directly while using this
 * library since converting the default library draw command output is done by
 * just calling `nk_convert` but I decided to still make this library accessible
 * since it can be useful.
 *
 * The draw list is based on a path buffering and polygon and polyline
 * rendering API which allows a lot of ways to draw 2D content to screen.
 * In fact it is probably more powerful than needed but allows even more crazy
 * things than this library provides by default.
 */

#  ifdef NK_UINT_DRAW_INDEX
typedef nk_uint nk_draw_index;
#  else
typedef nk_ushort nk_draw_index;
#  endif

enum nk_draw_list_stroke {
  NK_STROKE_OPEN   = nk_false, /***< build up path has no connection back to the beginning */
  NK_STROKE_CLOSED = nk_true   /***< build up path has a connection back to the beginning */
};

enum nk_draw_vertex_layout_attribute {
  NK_VERTEX_POSITION,
  NK_VERTEX_COLOR,
  NK_VERTEX_TEXCOORD,
  NK_VERTEX_ATTRIBUTE_COUNT
};

enum nk_draw_vertex_layout_format {
  NK_FORMAT_SCHAR,
  NK_FORMAT_SSHORT,
  NK_FORMAT_SINT,
  NK_FORMAT_UCHAR,
  NK_FORMAT_USHORT,
  NK_FORMAT_UINT,
  NK_FORMAT_FLOAT,
  NK_FORMAT_DOUBLE,

  NK_FORMAT_COLOR_BEGIN,
  NK_FORMAT_R8G8B8 = NK_FORMAT_COLOR_BEGIN,
  NK_FORMAT_R16G15B16,
  NK_FORMAT_R32G32B32,

  NK_FORMAT_R8G8B8A8,
  NK_FORMAT_B8G8R8A8,
  NK_FORMAT_R16G15B16A16,
  NK_FORMAT_R32G32B32A32,
  NK_FORMAT_R32G32B32A32_FLOAT,
  NK_FORMAT_R32G32B32A32_DOUBLE,

  NK_FORMAT_RGB32,
  NK_FORMAT_RGBA32,
  NK_FORMAT_COLOR_END = NK_FORMAT_RGBA32,
  NK_FORMAT_COUNT
};

#  define NK_VERTEX_LAYOUT_END NK_VERTEX_ATTRIBUTE_COUNT, NK_FORMAT_COUNT, 0

struct nk_draw_vertex_layout_element {
  enum nk_draw_vertex_layout_attribute attribute;
  enum nk_draw_vertex_layout_format    format;
  nk_size                              offset;
};

struct nk_draw_command {
  unsigned int   elem_count; /**< number of elements in the current draw batch */
  struct nk_rect clip_rect;  /**< current screen clipping rectangle */
  nk_handle      texture;    /**< current texture to set */
#  ifdef NK_INCLUDE_COMMAND_USERDATA
  nk_handle userdata;
#  endif
};

struct nk_draw_list {
  struct nk_rect           clip_rect;
  struct nk_vec2           circle_vtx[12];
  struct nk_convert_config config;

  struct nk_buffer *buffer;
  struct nk_buffer *vertices;
  struct nk_buffer *elements;

  unsigned int element_count;
  unsigned int vertex_count;
  unsigned int cmd_count;
  nk_size      cmd_offset;

  unsigned int path_count;
  unsigned int path_offset;

  enum nk_anti_aliasing line_AA;
  enum nk_anti_aliasing shape_AA;

#  ifdef NK_INCLUDE_COMMAND_USERDATA
  nk_handle userdata;
#  endif
};

/* draw list */
NK_API void
nk_draw_list_init(struct nk_draw_list *);
NK_API void
nk_draw_list_setup(struct nk_draw_list *,
                   const struct nk_convert_config *,
                   struct nk_buffer     *cmds,
                   struct nk_buffer     *vertices,
                   struct nk_buffer     *elements,
                   enum nk_anti_aliasing line_aa,
                   enum nk_anti_aliasing shape_aa);

/* drawing */
#  define nk_draw_list_foreach(cmd, can, b) \
    for ((cmd) = nk__draw_list_begin(can, b); (cmd) != 0; (cmd) = nk__draw_list_next(cmd, b, can))

NK_API const struct nk_draw_command *
nk__draw_list_begin(const struct nk_draw_list *, const struct nk_buffer *);
NK_API const struct nk_draw_command *
nk__draw_list_next(const struct nk_draw_command *, const struct nk_buffer *, const struct nk_draw_list *);
NK_API const struct nk_draw_command *
nk__draw_list_end(const struct nk_draw_list *, const struct nk_buffer *);

/* path */
NK_API void
nk_draw_list_path_clear(struct nk_draw_list *);
NK_API void
nk_draw_list_path_line_to(struct nk_draw_list *, struct nk_vec2 pos);
NK_API void
nk_draw_list_path_arc_to_fast(struct nk_draw_list *, struct nk_vec2 center, float radius, int a_min, int a_max);
NK_API void
nk_draw_list_path_arc_to(
  struct nk_draw_list *, struct nk_vec2 center, float radius, float a_min, float a_max, unsigned int segments);
NK_API void
nk_draw_list_path_rect_to(struct nk_draw_list *, struct nk_vec2 a, struct nk_vec2 b, float rounding);
NK_API void
nk_draw_list_path_curve_to(
  struct nk_draw_list *, struct nk_vec2 p2, struct nk_vec2 p3, struct nk_vec2 p4, unsigned int num_segments);
NK_API void
nk_draw_list_path_fill(struct nk_draw_list *, struct nk_color);
NK_API void
nk_draw_list_path_stroke(struct nk_draw_list *, struct nk_color, enum nk_draw_list_stroke closed, float thickness);

/* stroke */
NK_API void
nk_draw_list_stroke_line(struct nk_draw_list *, struct nk_vec2 a, struct nk_vec2 b, struct nk_color, float thickness);
NK_API void
nk_draw_list_stroke_rect(struct nk_draw_list *, struct nk_rect rect, struct nk_color, float rounding, float thickness);
NK_API void
nk_draw_list_stroke_triangle(
  struct nk_draw_list *, struct nk_vec2 a, struct nk_vec2 b, struct nk_vec2 c, struct nk_color, float thickness);
NK_API void
nk_draw_list_stroke_circle(
  struct nk_draw_list *, struct nk_vec2 center, float radius, struct nk_color, unsigned int segs, float thickness);
NK_API void
nk_draw_list_stroke_curve(struct nk_draw_list *,
                          struct nk_vec2 p0,
                          struct nk_vec2 cp0,
                          struct nk_vec2 cp1,
                          struct nk_vec2 p1,
                          struct nk_color,
                          unsigned int segments,
                          float        thickness);
NK_API void
nk_draw_list_stroke_poly_line(struct nk_draw_list *,
                              const struct nk_vec2 *pnts,
                              const unsigned int    cnt,
                              struct nk_color,
                              enum nk_draw_list_stroke,
                              float thickness,
                              enum nk_anti_aliasing);

/* fill */
NK_API void
nk_draw_list_fill_rect(struct nk_draw_list *, struct nk_rect rect, struct nk_color, float rounding);
NK_API void
nk_draw_list_fill_rect_multi_color(struct nk_draw_list *,
                                   struct nk_rect  rect,
                                   struct nk_color left,
                                   struct nk_color top,
                                   struct nk_color right,
                                   struct nk_color bottom);
NK_API void
nk_draw_list_fill_triangle(
  struct nk_draw_list *, struct nk_vec2 a, struct nk_vec2 b, struct nk_vec2 c, struct nk_color);
NK_API void
nk_draw_list_fill_circle(
  struct nk_draw_list *, struct nk_vec2 center, float radius, struct nk_color col, unsigned int segs);
NK_API void
nk_draw_list_fill_poly_convex(struct nk_draw_list *,
                              const struct nk_vec2 *points,
                              const unsigned int    count,
                              struct nk_color,
                              enum nk_anti_aliasing);

/* misc */
NK_API void
nk_draw_list_add_image(struct nk_draw_list *, struct nk_image texture, struct nk_rect rect, struct nk_color);
NK_API void
nk_draw_list_add_text_shape(struct nk_draw_list *, const struct nk_text_shape *, struct nk_rect, float font_height, struct nk_color);

#  ifdef NK_INCLUDE_COMMAND_USERDATA
NK_API void
nk_draw_list_push_userdata(struct nk_draw_list *, nk_handle userdata);
#  endif

#endif

/* ===============================================================
 *
 *                          GUI
 *
 * ===============================================================*/
enum nk_style_item_type { NK_STYLE_ITEM_COLOR, NK_STYLE_ITEM_IMAGE, NK_STYLE_ITEM_NINE_SLICE };

union nk_style_item_data {
  struct nk_color      color;
  struct nk_image      image;
  struct nk_nine_slice slice;
};

struct nk_style_item {
  enum nk_style_item_type  type;
  union nk_style_item_data data;
};

struct nk_style_text {
  struct nk_color color;
  struct nk_vec2  padding;
  float           color_factor;
  float           disabled_factor;
};

struct nk_style_button {
  /* background */
  struct nk_style_item normal;
  struct nk_style_item hover;
  struct nk_style_item active;
  struct nk_color      border_color;
  float                color_factor_background;

  /* text */
  struct nk_color text_background;
  struct nk_color text_normal;
  struct nk_color text_hover;
  struct nk_color text_active;
  nk_flags        text_alignment;
  float           color_factor_text;

  /* properties */
  float          border;
  float          rounding;
  struct nk_vec2 padding;
  struct nk_vec2 image_padding;
  struct nk_vec2 touch_padding;
  float          disabled_factor;

  /* optional user callbacks */
  nk_handle userdata;
  void (*draw_begin)(struct nk_command_buffer *, nk_handle userdata);
  void (*draw_end)(struct nk_command_buffer *, nk_handle userdata);
};

struct nk_style_toggle {
  /* background */
  struct nk_style_item normal;
  struct nk_style_item hover;
  struct nk_style_item active;
  struct nk_color      border_color;

  /* cursor */
  struct nk_style_item cursor_normal;
  struct nk_style_item cursor_hover;

  /* text */
  struct nk_color text_normal;
  struct nk_color text_hover;
  struct nk_color text_active;
  struct nk_color text_background;
  nk_flags        text_alignment;

  /* properties */
  struct nk_vec2 padding;
  struct nk_vec2 touch_padding;
  float          spacing;
  float          border;
  float          color_factor;
  float          disabled_factor;

  /* optional user callbacks */
  nk_handle userdata;
  void (*draw_begin)(struct nk_command_buffer *, nk_handle);
  void (*draw_end)(struct nk_command_buffer *, nk_handle);
};

struct nk_style_selectable {
  /* background (inactive) */
  struct nk_style_item normal;
  struct nk_style_item hover;
  struct nk_style_item pressed;

  /* background (active) */
  struct nk_style_item normal_active;
  struct nk_style_item hover_active;
  struct nk_style_item pressed_active;

  /* text color (inactive) */
  struct nk_color text_normal;
  struct nk_color text_hover;
  struct nk_color text_pressed;

  /* text color (active) */
  struct nk_color text_normal_active;
  struct nk_color text_hover_active;
  struct nk_color text_pressed_active;
  struct nk_color text_background;
  nk_flags        text_alignment;

  /* properties */
  float          rounding;
  struct nk_vec2 padding;
  struct nk_vec2 touch_padding;
  struct nk_vec2 image_padding;
  float          color_factor;
  float          disabled_factor;

  /* optional user callbacks */
  nk_handle userdata;
  void (*draw_begin)(struct nk_command_buffer *, nk_handle);
  void (*draw_end)(struct nk_command_buffer *, nk_handle);
};

struct nk_style_slider {
  /* background */
  struct nk_style_item normal;
  struct nk_style_item hover;
  struct nk_style_item active;
  struct nk_color      border_color;

  /* background bar */
  struct nk_color bar_normal;
  struct nk_color bar_hover;
  struct nk_color bar_active;
  struct nk_color bar_filled;

  /* cursor */
  struct nk_style_item cursor_normal;
  struct nk_style_item cursor_hover;
  struct nk_style_item cursor_active;

  /* properties */
  float          border;
  float          rounding;
  float          bar_height;
  struct nk_vec2 padding;
  struct nk_vec2 spacing;
  struct nk_vec2 cursor_size;
  float          color_factor;
  float          disabled_factor;

  /* optional buttons */
  int                    show_buttons;
  struct nk_style_button inc_button;
  struct nk_style_button dec_button;
  enum nk_symbol_type    inc_symbol;
  enum nk_symbol_type    dec_symbol;

  /* optional user callbacks */
  nk_handle userdata;
  void (*draw_begin)(struct nk_command_buffer *, nk_handle);
  void (*draw_end)(struct nk_command_buffer *, nk_handle);
};

struct nk_style_knob {
  /* background */
  struct nk_style_item normal;
  struct nk_style_item hover;
  struct nk_style_item active;
  struct nk_color      border_color;

  /* knob */
  struct nk_color knob_normal;
  struct nk_color knob_hover;
  struct nk_color knob_active;
  struct nk_color knob_border_color;

  /* cursor */
  struct nk_color cursor_normal;
  struct nk_color cursor_hover;
  struct nk_color cursor_active;

  /* properties */
  float          border;
  float          knob_border;
  struct nk_vec2 padding;
  struct nk_vec2 spacing;
  float          cursor_width;
  float          color_factor;
  float          disabled_factor;

  /* optional user callbacks */
  nk_handle userdata;
  void (*draw_begin)(struct nk_command_buffer *, nk_handle);
  void (*draw_end)(struct nk_command_buffer *, nk_handle);
};

struct nk_style_progress {
  /* background */
  struct nk_style_item normal;
  struct nk_style_item hover;
  struct nk_style_item active;
  struct nk_color      border_color;

  /* cursor */
  struct nk_style_item cursor_normal;
  struct nk_style_item cursor_hover;
  struct nk_style_item cursor_active;
  struct nk_color      cursor_border_color;

  /* properties */
  float          rounding;
  float          border;
  float          cursor_border;
  float          cursor_rounding;
  struct nk_vec2 padding;
  float          color_factor;
  float          disabled_factor;

  /* optional user callbacks */
  nk_handle userdata;
  void (*draw_begin)(struct nk_command_buffer *, nk_handle);
  void (*draw_end)(struct nk_command_buffer *, nk_handle);
};

struct nk_style_scrollbar {
  /* background */
  struct nk_style_item normal;
  struct nk_style_item hover;
  struct nk_style_item active;
  struct nk_color      border_color;

  /* cursor */
  struct nk_style_item cursor_normal;
  struct nk_style_item cursor_hover;
  struct nk_style_item cursor_active;
  struct nk_color      cursor_border_color;

  /* properties */
  float          border;
  float          rounding;
  float          border_cursor;
  float          rounding_cursor;
  struct nk_vec2 padding;
  float          cursor_min_size;
  float          color_factor;
  float          disabled_factor;

  /* optional buttons */
  int                    show_buttons;
  struct nk_style_button inc_button;
  struct nk_style_button dec_button;
  enum nk_symbol_type    inc_symbol;
  enum nk_symbol_type    dec_symbol;

  /* optional user callbacks */
  nk_handle userdata;
  void (*draw_begin)(struct nk_command_buffer *, nk_handle);
  void (*draw_end)(struct nk_command_buffer *, nk_handle);
};

struct nk_style_edit {
  /* background */
  struct nk_style_item      normal;
  struct nk_style_item      hover;
  struct nk_style_item      active;
  struct nk_color           border_color;
  struct nk_style_scrollbar scrollbar;

  /* cursor  */
  struct nk_color cursor_normal;
  struct nk_color cursor_hover;
  struct nk_color cursor_text_normal;
  struct nk_color cursor_text_hover;

  /* text (unselected) */
  struct nk_color text_normal;
  struct nk_color text_hover;
  struct nk_color text_active;

  /* text (selected) */
  struct nk_color selected_normal;
  struct nk_color selected_hover;
  struct nk_color selected_text_normal;
  struct nk_color selected_text_hover;

  /* properties */
  float          border;
  float          rounding;
  float          cursor_size;
  struct nk_vec2 scrollbar_size;
  struct nk_vec2 padding;
  float          row_padding;
  float          color_factor;
  float          disabled_factor;
};

struct nk_style_property {
  /* background */
  struct nk_style_item normal;
  struct nk_style_item hover;
  struct nk_style_item active;
  struct nk_color      border_color;

  /* text */
  struct nk_color label_normal;
  struct nk_color label_hover;
  struct nk_color label_active;

  /* symbols */
  enum nk_symbol_type sym_left;
  enum nk_symbol_type sym_right;

  /* properties */
  float          border;
  float          rounding;
  struct nk_vec2 padding;
  float          color_factor;
  float          disabled_factor;

  struct nk_style_edit   edit;
  struct nk_style_button inc_button;
  struct nk_style_button dec_button;

  /* optional user callbacks */
  nk_handle userdata;
  void (*draw_begin)(struct nk_command_buffer *, nk_handle);
  void (*draw_end)(struct nk_command_buffer *, nk_handle);
};

struct nk_style_chart {
  /* colors */
  struct nk_style_item background;
  struct nk_color      border_color;
  struct nk_color      selected_color;
  struct nk_color      color;

  /* properties */
  float          border;
  float          rounding;
  struct nk_vec2 padding;
  float          color_factor;
  float          disabled_factor;
  nk_bool        show_markers;
};

struct nk_style_combo {
  /* background */
  struct nk_style_item normal;
  struct nk_style_item hover;
  struct nk_style_item active;
  struct nk_color      border_color;

  /* label */
  struct nk_color label_normal;
  struct nk_color label_hover;
  struct nk_color label_active;

  /* symbol */
  struct nk_color symbol_normal;
  struct nk_color symbol_hover;
  struct nk_color symbol_active;

  /* button */
  struct nk_style_button button;
  enum nk_symbol_type    sym_normal;
  enum nk_symbol_type    sym_hover;
  enum nk_symbol_type    sym_active;

  /* properties */
  float          border;
  float          rounding;
  struct nk_vec2 content_padding;
  struct nk_vec2 button_padding;
  struct nk_vec2 spacing;
  float          color_factor;
  float          disabled_factor;
};

struct nk_style_tab {
  /* background */
  struct nk_style_item background;
  struct nk_color      border_color;
  struct nk_color      text;

  /* button */
  struct nk_style_button tab_maximize_button;
  struct nk_style_button tab_minimize_button;
  struct nk_style_button node_maximize_button;
  struct nk_style_button node_minimize_button;
  enum nk_symbol_type    sym_minimize;
  enum nk_symbol_type    sym_maximize;

  /* properties */
  float          border;
  float          rounding;
  float          indent;
  struct nk_vec2 padding;
  struct nk_vec2 spacing;
  float          color_factor;
  float          disabled_factor;
};

enum nk_style_header_align { NK_HEADER_LEFT, NK_HEADER_RIGHT };

struct nk_style_window_header {
  /* background */
  struct nk_style_item normal;
  struct nk_style_item hover;
  struct nk_style_item active;

  /* button */
  struct nk_style_button close_button;
  struct nk_style_button minimize_button;
  enum nk_symbol_type    close_symbol;
  enum nk_symbol_type    minimize_symbol;
  enum nk_symbol_type    maximize_symbol;

  /* title */
  struct nk_color label_normal;
  struct nk_color label_hover;
  struct nk_color label_active;

  /* properties */
  enum nk_style_header_align align;
  struct nk_vec2             padding;
  struct nk_vec2             label_padding;
  struct nk_vec2             spacing;
};

struct nk_style_window {
  struct nk_style_window_header header;
  struct nk_style_item          fixed_background;
  struct nk_color               background;

  struct nk_color      border_color;
  struct nk_color      popup_border_color;
  struct nk_color      combo_border_color;
  struct nk_color      contextual_border_color;
  struct nk_color      menu_border_color;
  struct nk_color      group_border_color;
  struct nk_color      tooltip_border_color;
  struct nk_style_item scaler;

  float border;
  float combo_border;
  float contextual_border;
  float menu_border;
  float group_border;
  float tooltip_border;
  float popup_border;
  float min_row_height_padding;

  float          rounding;
  struct nk_vec2 spacing;
  struct nk_vec2 scrollbar_size;
  struct nk_vec2 min_size;

  struct nk_vec2 padding;
  struct nk_vec2 group_padding;
  struct nk_vec2 popup_padding;
  struct nk_vec2 combo_padding;
  struct nk_vec2 contextual_padding;
  struct nk_vec2 menu_padding;
  struct nk_vec2 tooltip_padding;

  enum nk_tooltip_pos tooltip_origin;
  struct nk_vec2      tooltip_offset;
};

struct nk_style {
  const struct nk_user_font *font;
  float                      font_size;
  const struct nk_cursor    *cursors[NK_CURSOR_COUNT];
  const struct nk_cursor    *cursor_active;
  struct nk_cursor          *cursor_last;
  int                        cursor_visible;
  struct nk_color            nav_highlight; /**!< navigation focus outline */
  struct nk_color            nav_active;    /**!< outline while active */
  struct nk_color            nav_move;
  struct nk_color            nav_resize;

  struct nk_style_text       text;
  struct nk_style_button     button;
  struct nk_style_button     contextual_button;
  struct nk_style_button     menu_button;
  struct nk_style_toggle     option;
  struct nk_style_toggle     checkbox;
  struct nk_style_selectable selectable;
  struct nk_style_slider     slider;
  struct nk_style_knob       knob;
  struct nk_style_progress   progress;
  struct nk_style_property   property;
  struct nk_style_edit       edit;
  struct nk_style_chart      chart;
  struct nk_style_scrollbar  scrollh;
  struct nk_style_scrollbar  scrollv;
  struct nk_style_tab        tab;
  struct nk_style_combo      combo;
  struct nk_style_window     window;
};

NK_API struct nk_style_item nk_style_item_color(struct nk_color);
NK_API struct nk_style_item
nk_style_item_image(struct nk_image img);
NK_API struct nk_style_item
nk_style_item_nine_slice(struct nk_nine_slice slice);
NK_API struct nk_style_item
nk_style_item_hide(void);

/* ==============================================================
 *                          WIDGET ID
 * ============================================================== */

#ifndef NK_ID_STACK_SIZE
#  define NK_ID_STACK_SIZE 32
#endif

struct nk_id_stack {
  nk_hash values[NK_ID_STACK_SIZE];
  nk_uint sequence[NK_ID_STACK_SIZE + 1];
  int     count;
};

NK_API nk_bool
nk_push_id(struct nk_context *ctx, nk_hash key);

NK_API nk_bool
nk_push_id_string(struct nk_context *ctx, const char *str, int len);

NK_API nk_bool
nk_pop_id(struct nk_context *ctx);

NK_API nk_hash
nk_get_id(struct nk_context *ctx, nk_hash key);

NK_API nk_hash
nk_get_id_string(struct nk_context *ctx, const char *str, int len);

enum nk_prompt_icon {
  NK_PROMPT_KEY,
  NK_PROMPT_GAMEPAD_BUTTON,
};

struct nk_input_prompt {
  enum nk_prompt_icon icon;
  const char         *key;
  const char         *label;
  struct nk_color     color;
};

NK_API void
nk_input_prompts(struct nk_context *ctx, const struct nk_input_prompt *prompts, int count, enum nk_orientation orientation);
NK_API float
nk_input_prompts_height(const struct nk_context *ctx, int count, enum nk_orientation orientation);

/*==============================================================
 *                          PANEL
 * =============================================================*/
#ifndef NK_MAX_LAYOUT_ROW_TEMPLATE_COLUMNS
#  define NK_MAX_LAYOUT_ROW_TEMPLATE_COLUMNS 16
#endif

#ifndef NK_CHART_MAX_SLOT
#  define NK_CHART_MAX_SLOT 4
#endif

enum nk_panel_type {
  NK_PANEL_NONE       = 0,
  NK_PANEL_WINDOW     = NK_FLAG(0),
  NK_PANEL_GROUP      = NK_FLAG(1),
  NK_PANEL_POPUP      = NK_FLAG(2),
  NK_PANEL_CONTEXTUAL = NK_FLAG(4),
  NK_PANEL_COMBO      = NK_FLAG(5),
  NK_PANEL_MENU       = NK_FLAG(6),
  NK_PANEL_TOOLTIP    = NK_FLAG(7)
};

enum nk_panel_set {
  NK_PANEL_SET_NONBLOCK = NK_PANEL_CONTEXTUAL | NK_PANEL_COMBO | NK_PANEL_MENU | NK_PANEL_TOOLTIP,
  NK_PANEL_SET_POPUP    = NK_PANEL_CONTEXTUAL | NK_PANEL_COMBO | NK_PANEL_MENU | NK_PANEL_TOOLTIP | NK_PANEL_POPUP,
  NK_PANEL_SET_SUB      = NK_PANEL_CONTEXTUAL | NK_PANEL_COMBO | NK_PANEL_MENU | NK_PANEL_TOOLTIP | NK_PANEL_POPUP | NK_PANEL_GROUP,
};

struct nk_chart_slot {
  enum nk_chart_type type;
  struct nk_color    color;
  struct nk_color    highlight;
  float              min, max, range;
  int                count;
  struct nk_vec2     last;
  int                index;
  nk_bool            show_markers;
};

struct nk_chart {
  int                  slot;
  float                x, y, w, h;
  struct nk_chart_slot slots[NK_CHART_MAX_SLOT];
};

enum nk_panel_row_layout_type {
  NK_LAYOUT_DYNAMIC_FIXED = 0,
  NK_LAYOUT_DYNAMIC_ROW,
  NK_LAYOUT_DYNAMIC_FREE,
  NK_LAYOUT_DYNAMIC,
  NK_LAYOUT_STATIC_FIXED,
  NK_LAYOUT_STATIC_ROW,
  NK_LAYOUT_STATIC_FREE,
  NK_LAYOUT_STATIC,
  NK_LAYOUT_TEMPLATE,
  NK_LAYOUT_COUNT
};

struct nk_row_layout {
  enum nk_panel_row_layout_type type;
  int                           index;
  float                         height;
  float                         min_height;
  int                           columns;
  const float                  *ratio;
  float                         item_width;
  float                         item_height;
  float                         item_offset;
  float                         filled;
  struct nk_rect                item;
  int                           tree_depth;
  float                         templates[NK_MAX_LAYOUT_ROW_TEMPLATE_COLUMNS];
};

struct nk_popup_buffer {
  nk_size begin;
  nk_size parent;
  nk_size last;
  nk_size end;
  nk_bool active;
};

struct nk_menu_state {
  float            x, y, w, h;
  struct nk_scroll offset;
};

struct nk_panel {
  enum nk_panel_type               type;
  nk_flags                         flags;
  struct nk_rect                   bounds;
  nk_uint                         *offset_x;
  nk_uint                         *offset_y;
  nk_uint                         *prev_max_x;
  nk_uint                         *prev_max_y;
  nk_uint                         *scroll_flags;
  float                            at_x, at_y, max_x;
  float                            footer_height;
  float                            header_height;
  float                            border;
  unsigned int                     has_scrolling;
  struct nk_rect                   clip;
  struct nk_menu_state             menu;
  struct nk_row_layout             row;
  struct nk_chart                  chart;
  struct nk_command_buffer        *buffer;
  struct nk_panel                 *parent;
  struct nk_text_selection_context text_selection;
  nk_hash                          text_selection_scope;
  unsigned int                     tab_seq;
  nk_bool                          text_selection_loaded;
  nk_hash                          id;
  struct nk_id_stack               id_stack;
  nk_flags                         next_nav_flags;
  nk_hash                          nav_region;
};

/*==============================================================
 *                          WINDOW
 * =============================================================*/
#ifndef NK_WINDOW_MAX_NAME
#  define NK_WINDOW_MAX_NAME 64
#endif

struct nk_table;

enum nk_window_flags {
  NK_WINDOW_PRIVATE         = NK_FLAG(15),
  NK_WINDOW_DYNAMIC         = NK_WINDOW_PRIVATE,         /**< special window type growing up in height while being filled to a certain maximum height */
  NK_WINDOW_ROM             = NK_FLAG(16),               /**< sets window widgets into a read only mode and does not allow input changes */
  NK_WINDOW_NOT_INTERACTIVE = NK_FLAG(16) | NK_FLAG(12), /**< prevents all interaction caused by input to either window or widgets inside */
  NK_WINDOW_HIDDEN          = NK_FLAG(17),               /**< Hides window and stops any window interaction and drawing */
  NK_WINDOW_CLOSED          = NK_FLAG(18),               /**< Directly closes and frees the window at the end of the frame */
  NK_WINDOW_MINIMIZED       = NK_FLAG(19),               /**< marks the window as minimized */
  NK_WINDOW_MAXIMIZED       = NK_FLAG(20),               /**< marks the window as maximized */
  NK_WINDOW_REMOVE_ROM      = NK_FLAG(21),               /**< Removes read only mode at the end of the window */
};

struct nk_popup_state {
  struct nk_window      *win;
  enum nk_panel_type     type;
  struct nk_popup_buffer buf;
  nk_hash                name;
  nk_bool                active;
  unsigned               combo_count;
  unsigned               con_count, con_old;
  unsigned               active_con;
  struct nk_rect         header;
};

struct nk_edit_state {
  nk_hash          name;
  unsigned int     seq;
  unsigned int     old;
  int              active, prev;
  int              cursor;
  int              sel_start;
  int              sel_end;
  struct nk_scroll scrollbar;
  unsigned char    mode;
  unsigned char    single_line;
};

struct nk_property_state {
  int          active, prev;
  char         buffer[NK_MAX_NUMBER_BUFFER];
  int          length;
  int          cursor;
  int          select_start;
  int          select_end;
  nk_hash      name;
  unsigned int seq;
  unsigned int old;
  int          state;
  int          prev_state;
  nk_hash      prev_name;
  char         prev_buffer[NK_MAX_NUMBER_BUFFER];
  int          prev_length;
};

struct nk_window {
  unsigned int seq;
  nk_hash      name;
  char         name_string[NK_WINDOW_MAX_NAME];
  nk_flags     flags;

  struct nk_rect           bounds;
  struct nk_rect           restore_bounds;
  struct nk_scroll         scrollbar;
  struct nk_command_buffer buffer;
  struct nk_panel         *layout;
  float                    scrollbar_hiding_timer;

  /* persistent widget state */
  struct nk_property_state property;
  struct nk_popup_state    popup;
  struct nk_edit_state     edit;
  unsigned int             scrolled;
  nk_bool                  widgets_disabled;

  /* Tab focus */
  nk_bool tab_next;
  nk_hash tab_target;
  nk_bool tab_target_seen;
  nk_bool tab_target_new;
  nk_hash tab_last;
  nk_hash tab_frame_last; /* where Shift+Tab wraps to */

  struct nk_table *tables;
  unsigned int     table_count;

  /* window list hooks */
  struct nk_window *next;
  struct nk_window *prev;
  struct nk_window *parent;
};


/*==============================================================
 *                          STACK
 * =============================================================*/
/**
 * \page Stack
 * The style modifier stack can be used to temporarily change a
 * property inside `nk_style`. For example if you want a special
 * red button you can temporarily push the old button color onto a stack
 * draw the button with a red color and then you just pop the old color
 * back from the stack:
 *
 *     nk_style_push_style_item(ctx, &ctx->style.button.normal, nk_style_item_color(nk_rgb(255,0,0)));
 *     nk_style_push_style_item(ctx, &ctx->style.button.hover, nk_style_item_color(nk_rgb(255,0,0)));
 *     nk_style_push_style_item(ctx, &ctx->style.button.active, nk_style_item_color(nk_rgb(255,0,0)));
 *     nk_style_push_vec2(ctx, &cx->style.button.padding, nk_vec2(2,2));
 *
 *     nk_button(...);
 *
 *     nk_style_pop_style_item(ctx);
 *     nk_style_pop_style_item(ctx);
 *     nk_style_pop_style_item(ctx);
 *     nk_style_pop_vec2(ctx);
 *
 * Nuklear has a stack for style_items, float properties, vector properties,
 * flags, colors, fonts and for button_behavior. Each has it's own fixed size stack
 * which can be changed at compile time.
 */

#ifndef NK_BUTTON_BEHAVIOR_STACK_SIZE
#  define NK_BUTTON_BEHAVIOR_STACK_SIZE 8
#endif

#ifndef NK_FONT_STACK_SIZE
#  define NK_FONT_STACK_SIZE 8
#endif

#ifndef NK_STYLE_ITEM_STACK_SIZE
#  define NK_STYLE_ITEM_STACK_SIZE 16
#endif

#ifndef NK_FLOAT_STACK_SIZE
#  define NK_FLOAT_STACK_SIZE 32
#endif

#ifndef NK_VECTOR_STACK_SIZE
#  define NK_VECTOR_STACK_SIZE 16
#endif

#ifndef NK_FLAGS_STACK_SIZE
#  define NK_FLAGS_STACK_SIZE 32
#endif

#ifndef NK_COLOR_STACK_SIZE
#  define NK_COLOR_STACK_SIZE 32
#endif

#define NK_CONFIGURATION_STACK_TYPE(prefix, name, type) \
  struct nk_config_stack_##name##_element {             \
    prefix##_##type *address;                           \
    prefix##_##type  old_value;                         \
  }
#define NK_CONFIG_STACK(type, size)                         \
  struct nk_config_stack_##type {                           \
    int                                     head;           \
    struct nk_config_stack_##type##_element elements[size]; \
  }

#define nk_float float

NK_CONFIGURATION_STACK_TYPE(struct nk, style_item, style_item);
NK_CONFIGURATION_STACK_TYPE(nk, float, float);
NK_CONFIGURATION_STACK_TYPE(struct nk, vec2, vec2);
NK_CONFIGURATION_STACK_TYPE(nk, flags, flags);
NK_CONFIGURATION_STACK_TYPE(struct nk, color, color);
NK_CONFIGURATION_STACK_TYPE(const struct nk, user_font, user_font *);
NK_CONFIGURATION_STACK_TYPE(enum nk, button_behavior, button_behavior);

NK_CONFIG_STACK(style_item, NK_STYLE_ITEM_STACK_SIZE);
NK_CONFIG_STACK(float, NK_FLOAT_STACK_SIZE);
NK_CONFIG_STACK(vec2, NK_VECTOR_STACK_SIZE);
NK_CONFIG_STACK(flags, NK_FLAGS_STACK_SIZE);
NK_CONFIG_STACK(color, NK_COLOR_STACK_SIZE);
NK_CONFIG_STACK(user_font, NK_FONT_STACK_SIZE);
NK_CONFIG_STACK(button_behavior, NK_BUTTON_BEHAVIOR_STACK_SIZE);

struct nk_configuration_stacks {
  struct nk_config_stack_style_item      style_items;
  struct nk_config_stack_float           floats;
  struct nk_config_stack_vec2            vectors;
  struct nk_config_stack_flags           flags;
  struct nk_config_stack_color           colors;
  struct nk_config_stack_user_font       fonts;
  struct nk_config_stack_button_behavior button_behaviors;
};

/*==============================================================
 *                          CONTEXT
 * =============================================================*/
#define NK_VALUE_PAGE_CAPACITY (((NK_MAX(sizeof(struct nk_window), sizeof(struct nk_panel)) / sizeof(nk_uint))) / 2)

struct nk_table {
  unsigned int     seq;
  unsigned int     size;
  nk_hash          keys[NK_VALUE_PAGE_CAPACITY];
  nk_uint          values[NK_VALUE_PAGE_CAPACITY];
  struct nk_table *next, *prev;
};

union nk_page_data {
  struct nk_table  tbl;
  struct nk_panel  pan;
  struct nk_window win;
};

struct nk_page_element {
  union nk_page_data      data;
  struct nk_page_element *next;
  struct nk_page_element *prev;
};

struct nk_page {
  unsigned int           size;
  struct nk_page        *next;
  struct nk_page_element win[1];
};

struct nk_pool {
  struct nk_allocator     alloc;
  enum nk_allocation_type type;
  unsigned int            page_count;
  struct nk_page         *pages;
  struct nk_page_element *freelist;
  unsigned                capacity;
  nk_size                 size;
  nk_size                 cap;
};

/* ==============================================================
 *
 *                          NAVIGATION
 *
 * ===============================================================*/
/**
 * \page Navigation
 * With nk_nav_enable the UI works with the NK_KEY_NAV_* keys alone (e.g. a gamepad). Every
 * interactive widget is a stop; a direction moves the focus to the nearest stop that way, scrolling
 * when there is none. The mouse follows the focus and NK_KEY_NAV_ACTIVATE is its left button.
 * Value widgets are adjusted with the directions after NK_KEY_NAV_ACTIVATE, until it or
 * NK_KEY_NAV_CANCEL. An active edit field keeps the keys. Moving the real mouse ends navigation.
 */
#ifndef NK_NAV_INITIAL_STOPS
#  define NK_NAV_INITIAL_STOPS 64
#endif

#ifndef NK_NAV_MAX_STOPS
#  define NK_NAV_MAX_STOPS 65536
#endif

#ifndef NK_NAV_INITIAL_SCROLLS
#  define NK_NAV_INITIAL_SCROLLS 8
#endif

#ifndef NK_NAV_MAX_SCROLLS
#  define NK_NAV_MAX_SCROLLS 1024
#endif

#ifndef NK_POINTER_INITIAL_TARGETS
#  define NK_POINTER_INITIAL_TARGETS 32
#endif

#ifndef NK_POINTER_MAX_TARGETS
#  define NK_POINTER_MAX_TARGETS 16384
#endif

#ifndef NK_NAV_MAX_WINDOWS
#  define NK_NAV_MAX_WINDOWS 32
#endif

#ifndef NK_NAV_FIXED_STOPS
#  define NK_NAV_FIXED_STOPS 1024
#endif

#ifndef NK_POINTER_FIXED_TARGETS
#  define NK_POINTER_FIXED_TARGETS 1024
#endif

#ifndef NK_NAV_FIXED_SCROLLS
#  define NK_NAV_FIXED_SCROLLS 64
#endif

enum nk_nav_stop_flags {
  NK_NAV_STOP_ADJUST          = NK_FLAG(0), /**!< left and right change the value */
  NK_NAV_STOP_NO_CLICK        = NK_FLAG(1), /**!< activate does not click it */
  NK_NAV_STOP_CAPTURE         = NK_FLAG(2), /**!< activate captures the directions */
  NK_NAV_STOP_PANEL           = NK_FLAG(3), /**!< a window without widgets */
  NK_NAV_STOP_ACTIVE          = NK_FLAG(4), /**!< being edited */
  NK_NAV_STOP_HIDDEN          = NK_FLAG(5), /**!< scrolled out of view */
  NK_NAV_STOP_TEXT            = NK_FLAG(6), /**!< an edit field */
  NK_NAV_STOP_DIRECT          = NK_FLAG(7),
  NK_NAV_STOP_DEFAULT         = NK_FLAG(8),
  NK_NAV_STOP_NO_DEFAULT      = NK_FLAG(9),
  NK_NAV_STOP_CONTINUOUS      = NK_FLAG(10),
  NK_NAV_STOP_HORIZONTAL_ONLY = NK_FLAG(11),
  NK_NAV_STOP_VERTICAL_ONLY   = NK_FLAG(12),
  NK_NAV_STOP_NUMBER          = NK_FLAG(13),
};

enum nk_activation_policy {
  NK_ACTIVATE_ON_PRESS,
  NK_ACTIVATE_ON_RELEASE,
  NK_ACTIVATE_WHILE_HELD
};

struct nk_interaction {
  nk_hash id;

  struct nk_rect bounds;
  struct nk_rect hit_bounds;

  enum nk_widget_layout_states layout_state;

  nk_flags state;

  nk_bool enabled;
  nk_bool focused;

  nk_bool hovered;
  nk_bool pointer_pressed;
  nk_bool pointer_released;
  nk_bool pointer_captured;

  struct nk_vec2 pointer_position;
  struct nk_vec2 pointer_origin;
  struct nk_vec2 pointer_delta;

  nk_bool nav_pressed;
  nk_bool nav_released;
  nk_bool nav_held;

  int            nav_adjust;
  int            nav_adjust_y;
  struct nk_vec2 nav_adjust_delta;
};

NK_API nk_bool
nk_interaction_begin(
  struct nk_context *ctx,
  struct nk_interaction *interaction,
  nk_hash key,
  nk_flags nav_flags,
  struct nk_vec2 touch_padding,
  nk_bool enabled);

NK_API void
nk_interaction_get(
  struct nk_context *ctx,
  struct nk_interaction *interaction);

NK_API nk_bool
nk_interaction_activate(
  struct nk_context *ctx,
  const struct nk_interaction *interaction,
  enum nk_activation_policy policy);

struct nk_nav_stop {
  nk_hash        id;
  nk_hash        scope;
  nk_hash        window;
  nk_hash        nav_region;
  nk_bool        popup;
  nk_flags       flags;
  struct nk_rect bounds;
  struct nk_rect clip;
  nk_uint       *scroll_x;
  nk_uint       *scroll_y;
  nk_uint       *scroll_max_x;
  nk_uint       *scroll_max_y;
};

#ifndef NK_OSK_ROWS
#  define NK_OSK_ROWS 4
#endif

/** A page of the on-screen keyboard: rows of keys, one UTF-8 character per key. */
struct nk_osk_page {
  const char *label;                 /**!< on the key that switches to this page */
  const char *rows[NK_OSK_ROWS];     /**!< NULL for no row */
  const char *shifted[NK_OSK_ROWS];  /**!< with Shift; NULL to keep the row */
};

#ifndef NK_OSK_PREVIEW_SIZE
#  define NK_OSK_PREVIEW_SIZE 256
#endif

struct nk_osk_state {
  nk_bool                   open;
  struct nk_rect            field;
  char                      preview[NK_OSK_PREVIEW_SIZE]; /**!< the field's line */
  int                       preview_len;
  int                       preview_cursor;
  nk_bool                   closing;
  nk_bool                   seen;
  int                       frames;
  nk_hash                   window;
  nk_hash                   edit;
  nk_hash                   name;
  nk_hash                   return_focus;
  int                       page;
  int                       shift; /**!< 0 off, 1 next letter, 2 locked */
  float                     shift_hold;
  nk_bool                   shift_held;
  nk_bool                   property;
  nk_bool                   commit;
  int                       repeat_key; /**!< the held pad shortcut */
  float                     repeat_time;
  const struct nk_osk_page *pages; /**!< NULL: built-in */
  int                       page_count;
  nk_rune                   text[32];
  int                       text_len;
  int                       keys[8];
  int                       key_count;
  int                       release[8];
  int                       release_count;
};

/* a scrollable group: the right stick scrolls it when the focus is not in one */
struct nk_nav_scroll {
  nk_hash  window;
  nk_uint *x, *y;
  nk_uint *max_x, *max_y;
  float    area;
  nk_hash  nav_region;
  nk_bool  popup;
};

struct nk_nav_activation {
  nk_hash owner;
  nk_hash pressed;
  nk_hash released;
  nk_bool consumed;
};

enum nk_nav_window_mode {
  NK_NAV_WINDOW_MODE_NONE = 0,
  NK_NAV_WINDOW_MODE_MOVE,
  NK_NAV_WINDOW_MODE_RESIZE,
};

struct nk_nav_bookmark {
  nk_hash id;
  nk_hash window;
  nk_hash scope;

  struct nk_rect bounds;
};

struct nk_nav {
  nk_bool                  enabled;
  nk_bool                  active;
  nk_hash                  focus; /**!< 0 for none */
  struct nk_rect           focus_bounds;
  nk_hash                  return_focus;
  int                      adjust;
  int                      adjust_y;
  struct nk_vec2           adjust_delta;
  nk_hash                  adjust_owner;
  struct nk_vec2           adjust_direction;
  float                    adjust_hold_time;
  nk_bool                  captured;
  nk_bool                  leave;
  nk_bool                  click_focus;
  nk_bool                  osk_on_activate;
  nk_hash                  number_window, number_edit;
  nk_flags                 focus_flags;
  nk_bool                  cancel;
  nk_bool                  activate;
  nk_bool                  menu;
  nk_bool                  editing;
  nk_bool                  editing_last;
  nk_hash                  focus_window;
  nk_hash                  focus_scope;
  struct {
    nk_hash window, focus;
  }                        remembered[NK_NAV_MAX_WINDOWS];
  nk_bool                  text_request;
  struct nk_rect           text_bounds;
  nk_hash                  text_window, text_edit;
  nk_bool                  text_property;
  double                   adjust_fast;
  nk_bool                  hold;
  struct nk_osk_state      osk;
  int                      repeat_key;
  int                      deferred;
  int                      edit_key;
  nk_hash                  window_menu;
  enum nk_nav_window_mode  window_mode;
  struct nk_vec2           analog;
  nk_hash                  mode_window;
  nk_hash                  close_window;
  nk_hash                  focus_request; /**!< set by nk_window_set_focus */
  struct nk_nav_bookmark   restore_request;
  float                    repeat_time;
  nk_bool                  suppress;
  int                      current;
  int                      count[2];
  int                      capacity[2];
  struct nk_nav_stop      *stops[2];
  int                      scroll_count[2];
  int                      scroll_capacity[2];
  struct nk_nav_scroll    *scrolls[2];
  struct nk_nav_activation activation;
};

NK_API void
nk_nav_default_focus(struct nk_context *ctx);
NK_API struct nk_nav_bookmark
nk_nav_save_focus(const struct nk_context *ctx);
NK_API void
nk_nav_restore_focus(struct nk_context *ctx, struct nk_nav_bookmark bookmark);

NK_API nk_hash
nk_nav_set_region(struct nk_context *ctx, nk_hash region);

/**
 * Continuous navigation input.
 * Both axes are in [-1, 1].
 * Positive X is right; positive Y is down.
 *
 * Submit between nk_input_begin() and nk_input_end().
 * The vector is reset by nk_input_begin().
 */
NK_API void
nk_input_nav_analog(struct nk_context *ctx, float x, float y);

/**
 * Drops every held mouse button and the pointer gesture without a release: no click fires and a drag ends where it is.
 * For input the window can no longer see (it was hidden, or the app lost focus).
 */
NK_API void
nk_input_cancel_pointer(struct nk_context *ctx);

/**
 * Returns the current persistent window interaction mode.
 */
NK_API enum nk_nav_window_mode
nk_nav_get_window_mode(const struct nk_context *ctx);
/**
 * Whether navigation currently owns continuous analog input.
 */
NK_API nk_bool
nk_nav_wants_analog(const struct nk_context *ctx);

/** Turns navigation by NK_KEY_NAV_* keys on or off (on from the start with NK_DEFAULT_NAVIGATION). */
NK_API void
nk_nav_enable(struct nk_context *ctx, nk_bool enable);
/** True since a NK_KEY_NAV_* key, until the real mouse moves. */
NK_API nk_bool
nk_nav_active(const struct nk_context *ctx);
/** After drawing: NK_KEY_NAV_CANCEL was pressed and nothing used it. */
NK_API nk_bool
nk_nav_cancel_unused(const struct nk_context *ctx);
/** The window that has the navigation focus (the owner window for a popup), or NULL. */
NK_API struct nk_window *
nk_nav_focus_window(struct nk_context *ctx);
/** After drawing: navigation activated an edit field in this frame. */
NK_API nk_bool
nk_nav_text_requested(const struct nk_context *ctx, struct nk_rect *field);

/**
 * \page On-screen keyboard
 * nk_osk_open opens it for the field navigation just activated; nk_osk draws it after all other
 * windows. Typed text reaches the field in the next frame. NK_KEY_NAV_MENU is backspace,
 * NK_KEY_NAV_WINDOW_PREV/NEXT and NK_KEY_NAV_WORD_PREV/NEXT move the cursor, NK_KEY_NAV_CANCEL closes it.
 */
NK_API nk_bool
nk_osk_open(struct nk_context *ctx);
NK_API void
nk_osk_close(struct nk_context *ctx);
NK_API nk_bool
nk_osk_is_open(const struct nk_context *ctx);
/** Replaces the built-in pages; NULL restores them. */
NK_API void
nk_osk_layout(struct nk_context *ctx, const struct nk_osk_page *pages, int count);
NK_API nk_bool
nk_osk(struct nk_context *ctx, struct nk_rect bounds);
/** At the bottom, or at the top when the bottom would cover the field. */
NK_API struct nk_rect
nk_osk_place(const struct nk_context *ctx, struct nk_rect screen, float width, float height);

/*==============================================================
 *                       FILE PICKER
 * =============================================================*/

enum nk_file_picker_mode {
  NK_FILE_PICKER_OPEN_FILE,
  NK_FILE_PICKER_OPEN_FILES,
  NK_FILE_PICKER_OPEN_DIRECTORY,
};

enum nk_file_picker_result {
  NK_FILE_PICKER_PENDING,
  NK_FILE_PICKER_ACCEPTED,
  NK_FILE_PICKER_CANCELLED,
};

struct nk_file_picker_entry {
  const char *name;
  const char *path;
  nk_bool     directory;
};

struct nk_file_picker_place {
  const char *name;
  const char *path;
};

struct nk_file_picker_listing {
  struct nk_file_picker_entry *entries;
  int                          count;
  void                        *memory;
};

struct nk_file_picker_places {
  struct nk_file_picker_place *entries;
  int                          count;
  void                        *memory;
};

/*
 * Provider callbacks return zero on success.
 * Returned memory must be allocated with the supplied allocator and released through allocator.free().
 * The listing and places structures each own one allocation through their memory field.
 */
struct nk_file_picker_fs {
  nk_handle userdata;

  int     (*list)   (nk_handle userdata, const struct nk_allocator *allocator, const char *directory, struct nk_file_picker_listing *out);
  int     (*places) (nk_handle userdata, const struct nk_allocator *allocator, struct nk_file_picker_places *out);
  char   *(*resolve)(nk_handle userdata, const struct nk_allocator *allocator, const char *directory, const char *path);
  char   *(*parent) (nk_handle userdata, const struct nk_allocator *allocator, const char *path);
  nk_bool (*exists) (nk_handle userdata, const char *path, nk_bool directory);
};

struct nk_file_picker_filter {
  const char *name;
  const char *extensions; /* example: "mp3;ogg;flac;wav", or "*" */
};

struct nk_file_picker_options {
  const char                         *title;
  const char                         *initial_directory;
  enum nk_file_picker_mode            mode;
  const struct nk_file_picker_filter *filters;
  int                                 filter_count;
};

struct nk_file_picker {
  struct nk_file_picker *next;
  struct nk_context     *context;

  struct nk_allocator           allocator;
  struct nk_file_picker_fs      fs;
  struct nk_file_picker_listing listing;
  struct nk_file_picker_places  places;
  struct nk_file_picker_options options;

  char *directory;
  char *parent;

  char *path_edit;
  int   path_capacity;
  int   path_length;

  char search[256];
  int  search_length;

  nk_byte *selected;
  int selected_count;

  int filter_index;
  int error;

  nk_bool opened;
  nk_bool reset_scroll;

  struct nk_nav_bookmark return_focus;

  char window_name[48];

  nk_bool window_started;
  nk_bool focus_entries;

  enum nk_file_picker_result result;

  struct nk_rect bounds;
};

NK_API nk_bool
nk_file_picker_init(struct nk_file_picker *picker, const struct nk_allocator *allocator, const struct nk_file_picker_fs *fs);

NK_API void
nk_file_picker_free(struct nk_file_picker *picker);

NK_API nk_bool
nk_file_picker_open(struct nk_context *ctx, struct nk_file_picker *picker, const struct nk_file_picker_options *options);

NK_API enum nk_file_picker_result
nk_file_picker_draw(struct nk_context *ctx, struct nk_file_picker *picker, struct nk_rect bounds);

NK_API int
nk_file_picker_selected_count(const struct nk_file_picker *picker);

NK_API const char *
nk_file_picker_selected_path(const struct nk_file_picker *picker, int index);

NK_API void
nk_file_pickers_draw(struct nk_context *ctx, nk_bool gamepad_input);

#ifndef NK_EDIT_REVERT_SIZE
#  define NK_EDIT_REVERT_SIZE 1024
#endif

/* restored by NK_KEY_NAV_CANCEL */
struct nk_edit_revert {
  nk_hash window, edit;
  int     len;
  nk_bool valid;
  char    text[NK_EDIT_REVERT_SIZE];
};

struct nk_text_cache_entry;

/** The text cache: a ring of records in caller memory; see nk_text_memory_init. */
struct nk_text_cache {
  struct nk_text_cache_entry **buckets; /**!< NULL: no cache */
  nk_byte                     *ring;
  nk_size                      capacity;
  nk_size                      head;
  nk_size                      tail;
  nk_size                      used;
  nk_size                      wrap;
  nk_size                      hits; /**!< statistics */
  nk_size                      misses;
};

enum nk_pointer_target_flags {
  NK_POINTER_TARGET_CAPTURE = NK_FLAG(0),
  NK_POINTER_TARGET_POPUP   = NK_FLAG(1),
};

enum nk_pointer_priority {
  NK_POINTER_PRIORITY_CONTENT = 0,
  NK_POINTER_PRIORITY_CONTROL,
  NK_POINTER_PRIORITY_CHROME,
};

struct nk_pointer_target {
  nk_hash id;
  nk_hash window;

  struct nk_rect bounds;
  struct nk_rect clip;

  nk_flags flags;
  int priority;
};

struct nk_pointer {
  nk_hash hot;
  nk_hash owner;

  nk_hash pressed;
  nk_hash released;

  struct nk_vec2 position;
  struct nk_vec2 previous;
  nk_hash        previous_hot;
  struct nk_vec2 delta;
  struct nk_vec2 press_position;

  nk_bool down;

  int                       current;
  int                       count[2];
  int                       capacity[2];
  struct nk_pointer_target *targets[2];

  nk_bool        physical_down;
  struct nk_vec2 physical_click;
  nk_bool        physical_pressed;
  nk_bool        physical_released;
  struct nk_vec2 physical_release;
};

enum nk_interaction_storage_kind {
  NK_INTERACTION_STORAGE_NAV,
  NK_INTERACTION_STORAGE_POINTER,
  NK_INTERACTION_STORAGE_SCROLL,

  NK_INTERACTION_STORAGE_COUNT,
};

typedef void *(*nk_interaction_resize_fn)(
  nk_handle userdata,
  enum nk_interaction_storage_kind kind,
  int buffer,
  void *memory,
  nk_size old_size,
  nk_size new_size
);

struct nk_interaction_allocator {
  nk_handle                userdata;
  nk_interaction_resize_fn resize;
};

struct nk_interaction_stats {
  nk_uint frames;

  int nav_count;
  int nav_peak;

  int pointer_count;
  int pointer_peak;

  int scroll_count;
  int scroll_peak;

  int hidden_count;
  int hidden_peak;

  int direct_count;
  int direct_peak;

  nk_uint nav_overflows;
  nk_uint pointer_overflows;
  nk_uint scroll_overflows;
};

struct nk_context {
  /* public: can be accessed freely */
  struct nk_input                input;
  struct nk_style                style;
  struct nk_buffer               memory;
  struct nk_clipboard            clip;
  nk_flags                       last_widget_state;
  enum nk_button_behavior        button_behavior;
  struct nk_configuration_stacks stacks;
  float                          delta_time_seconds;
  /* needs more frames without input */
  nk_bool                        animating;
  float                          button_repeat_time;

/* private:
    should only be accessed if you
    know what you are doing */
#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
  struct nk_draw_list draw_list;
#endif
#ifdef NK_INCLUDE_COMMAND_USERDATA
  nk_handle userdata;
#endif
  /** text editor objects are quite big because of an internal
   * undo/redo stack. Therefore it does not make sense to have one for
   * each window for temporary use cases, so I only provide *one* instance
   * for all windows. This works because the content is cleared anyway */
  struct nk_text_edit      text_edit;
  /** draw buffer used for overlay drawing operation like cursor */
  struct nk_command_buffer overlay;

  /** text shaping and its optional cache (nk_text_memory_init) */
  struct nk_text_cache            text_cache;
  struct nk_nav                   nav;
  struct nk_pointer               pointer;
  struct nk_interaction_stats     interaction_stats;
  struct nk_interaction_allocator interaction_allocator;
  struct nk_allocator             interaction_default_allocator;
  struct nk_edit_revert           edit_revert;
  float                           edit_blink;
  struct nk_text_backend          text_backend;

  struct nk_rect window_maximize_bounds;

  /** windows */
  int                     build;
  int                     use_pool;
  struct nk_pool          pool;
  struct nk_window       *begin;
  struct nk_window       *end;
  struct nk_window       *active;
  struct nk_window       *current;
  struct nk_page_element *freelist;
  unsigned int            count;
  unsigned int            seq;
  struct nk_file_picker  *file_pickers;
};

/* ==============================================================
 *                          MATH
 * =============================================================== */
#define NK_PI                  3.141592654f
#define NK_PI_HALF             1.570796326f
#define NK_UTF_INVALID         0xFFFD
#define NK_MAX_FLOAT_PRECISION 2

#define NK_UNUSED(x)                 ((void)(x))
#define NK_SATURATE(x)               (NK_MAX(0, NK_MIN(1.0f, x)))
#define NK_LEN(a)                    (sizeof(a) / sizeof(a)[0])
#define NK_ABS(a)                    (((a) < 0) ? -(a) : (a))
#define NK_BETWEEN(x, a, b)          ((a) <= (x) && (x) < (b))
#define NK_INBOX(px, py, x, y, w, h) (NK_BETWEEN(px, x, x + w) && NK_BETWEEN(py, y, y + h))
#define NK_INTERSECT(x0, y0, w0, h0, x1, y1, w1, h1) \
  ((x1 < (x0 + w0)) && (x0 < (x1 + w1)) && (y1 < (y0 + h0)) && (y0 < (y1 + h1)))
#define NK_CONTAINS(x, y, w, h, bx, by, bw, bh) \
  (NK_INBOX(x, y, bx, by, bw, bh) && NK_INBOX(x + w, y + h, bx, by, bw, bh))

#define nk_vec2_sub(a, b)  nk_vec2((a).x - (b).x, (a).y - (b).y)
#define nk_vec2_add(a, b)  nk_vec2((a).x + (b).x, (a).y + (b).y)
#define nk_vec2_len_sqr(a) ((a).x * (a).x + (a).y * (a).y)
#define nk_vec2_muls(a, t) nk_vec2((a).x *(t), (a).y *(t))

#define nk_ptr_add(t, p, i)       ((t *)((void *)((nk_byte *)(p) + (i))))
#define nk_ptr_add_const(t, p, i) ((const t *)((const void *)((const nk_byte *)(p) + (i))))
#define nk_zero_struct(s)         nk_zero(&s, sizeof(s))

/* ==============================================================
 *                          ALIGNMENT
 * =============================================================== */
/* Pointer to Integer type conversion for pointer alignment */
#if defined(__PTRDIFF_TYPE__) /* This case should work for GCC*/
#  define NK_UINT_TO_PTR(x) ((void *)(__PTRDIFF_TYPE__)(x))
#  define NK_PTR_TO_UINT(x) ((nk_size)(__PTRDIFF_TYPE__)(x))
#elif !defined(__GNUC__) /* works for compilers other than LLVM */
#  define NK_UINT_TO_PTR(x) ((void *)&((char *)0)[x])
#  define NK_PTR_TO_UINT(x) ((nk_size)(((char *)x) - (char *)0))
#elif defined(NK_USE_FIXED_TYPES) /* used if we have <stdint.h> */
#  define NK_UINT_TO_PTR(x) ((void *)(uintptr_t)(x))
#  define NK_PTR_TO_UINT(x) ((uintptr_t)(x))
#else /* generates warning but works */
#  define NK_UINT_TO_PTR(x) ((void *)(x))
#  define NK_PTR_TO_UINT(x) ((nk_size)(x))
#endif

#define NK_ALIGN_PTR(x, mask)      (NK_UINT_TO_PTR((NK_PTR_TO_UINT((nk_byte *)(x) + (mask - 1)) & ~(mask - 1))))
#define NK_ALIGN_PTR_BACK(x, mask) (NK_UINT_TO_PTR((NK_PTR_TO_UINT((nk_byte *)(x)) & ~(mask - 1))))

#if ((defined(__GNUC__) && __GNUC__ >= 4) || defined(__clang__)) && !defined(EMSCRIPTEN)
#  define NK_OFFSETOF(st, m) (__builtin_offsetof(st, m))
#else
#  define NK_OFFSETOF(st, m) ((nk_ptr) & (((st *)0)->m))
#endif

#ifdef __cplusplus
}
#endif

#if defined(_MSC_VER) && !defined(__cplusplus)
#  define NK_ALIGNOF(t) __alignof(t)
#elif defined(__cplusplus)
template <typename T> struct nk_alignof;

template <typename T, int size_diff> struct nk_helper {
  enum { value = size_diff };
};

template <typename T> struct nk_helper<T, 0> {
  enum { value = nk_alignof<T>::value };
};

template <typename T> struct nk_alignof {
  struct Big {
    T    x;
    char c;
  };
  enum { diff = sizeof(Big) - sizeof(T), value = nk_helper<Big, diff>::value };
};

#  define NK_ALIGNOF(t) (nk_alignof<t>::value)
#else
#  define NK_ALIGNOF(t) \
    NK_OFFSETOF(        \
      struct {          \
        char c;         \
        t    _h;        \
      },                \
      _h)
#endif

#define NK_CONTAINER_OF(ptr, type, member) \
  (type *)((void *)((char *)(1 ? (ptr) : &((type *)0)->member) - NK_OFFSETOF(type, member)))

/* NK_INTERNAL_H */

#ifndef NK_POOL_DEFAULT_CAPACITY
#  define NK_POOL_DEFAULT_CAPACITY 16
#endif

#ifndef NK_DEFAULT_COMMAND_BUFFER_SIZE
#  define NK_DEFAULT_COMMAND_BUFFER_SIZE (4 * 1024)
#endif

#ifndef NK_BUFFER_DEFAULT_INITIAL_SIZE
#  define NK_BUFFER_DEFAULT_INITIAL_SIZE (4 * 1024)
#endif

/* standard library headers */
#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
#  include <stdlib.h> /* malloc, free */
#endif

#ifdef NK_INCLUDE_STANDARD_IO
#  include <stdio.h> /* fopen, fclose,... */
#endif

#ifdef NK_INCLUDE_STANDARD_VARARGS
#  include <stdarg.h> /* valist, va_start, va_end, ... */
#endif

#ifndef NK_ASSERT
#  include <assert.h>
#  define NK_ASSERT(expr) assert(expr)
#endif

#define NK_DEFAULT (-1)

#ifndef NK_VSNPRINTF
/* If your compiler does support `vsnprintf` I would highly recommend
 * defining this to vsnprintf instead since `vsprintf` is basically
 * unbelievable unsafe and should *NEVER* be used. But I have to support
 * it since C89 only provides this unsafe version. */
#  if (defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199901L)) || \
    (defined(__cplusplus) && (__cplusplus >= 201103L)) ||             \
    (defined(_POSIX_C_SOURCE) && (_POSIX_C_SOURCE >= 200112L)) ||     \
    (defined(_XOPEN_SOURCE) && (_XOPEN_SOURCE >= 500)) || defined(_ISOC99_SOURCE) || defined(_BSD_SOURCE)
#    define NK_VSNPRINTF(s, n, f, a) vsnprintf(s, n, f, a)
#  else
#    define NK_VSNPRINTF(s, n, f, a) vsprintf(s, f, a)
#  endif
#endif

#define NK_SCHAR_MIN  (-127)
#define NK_SCHAR_MAX  127
#define NK_UCHAR_MIN  0
#define NK_UCHAR_MAX  256
#define NK_SSHORT_MIN (-32767)
#define NK_SSHORT_MAX 32767
#define NK_USHORT_MIN 0
#define NK_USHORT_MAX 65535
#define NK_SINT_MIN   (-2147483647)
#define NK_SINT_MAX   2147483647
#define NK_UINT_MIN   0
#define NK_UINT_MAX   4294967295u

/* Make sure correct type size:
 * This will fire with a negative subscript error if the type sizes
 * are set incorrectly by the compiler, and compile out if not */
NK_STATIC_ASSERT(sizeof(nk_size) >= sizeof(void *));
NK_STATIC_ASSERT(sizeof(nk_ptr) == sizeof(void *));
NK_STATIC_ASSERT(sizeof(nk_flags) >= 4);
NK_STATIC_ASSERT(sizeof(nk_rune) >= 4);
NK_STATIC_ASSERT(sizeof(nk_ushort) == 2);
NK_STATIC_ASSERT(sizeof(nk_short) == 2);
NK_STATIC_ASSERT(sizeof(nk_uint) == 4);
NK_STATIC_ASSERT(sizeof(nk_int) == 4);
NK_STATIC_ASSERT(sizeof(nk_byte) == 1);
NK_STATIC_ASSERT(sizeof(nk_bool) <= sizeof(int));

NK_GLOBAL const struct nk_rect nk_null_rect = {-8192.0f, -8192.0f, 16384, 16384};

#define NK_FLOAT_PRECISION 0.00000000000001

NK_GLOBAL const struct nk_color nk_red = {255, 0, 0, 255};

NK_GLOBAL const struct nk_color nk_green = {0, 255, 0, 255};

NK_GLOBAL const struct nk_color nk_blue = {0, 0, 255, 255};

NK_GLOBAL const struct nk_color nk_white = {255, 255, 255, 255};

NK_GLOBAL const struct nk_color nk_black = {0, 0, 0, 255};

NK_GLOBAL const struct nk_color nk_yellow = {255, 255, 0, 255};

/* widget */
#define nk_widget_state_reset(s)                                  \
  if ((*(s)) & NK_WIDGET_STATE_MODIFIED)                          \
    (*(s)) = NK_WIDGET_STATE_INACTIVE | NK_WIDGET_STATE_MODIFIED; \
  else                                                            \
    (*(s)) = NK_WIDGET_STATE_INACTIVE;

/* math */
#ifndef NK_INV_SQRT
#  define NK_INV_SQRT nk_inv_sqrt
#  define NK_INV_SQRT_NEEDED

NK_LIB float
nk_inv_sqrt(float n);
#endif

#ifndef NK_SIN
#  define NK_SIN nk_sin
#  define NK_SIN_NEEDED

NK_LIB float
nk_sin(float x);
#endif

#ifndef NK_COS
#  define NK_COS nk_cos
#  define NK_COS_NEEDED

NK_LIB float
nk_cos(float x);
#endif

#ifndef NK_ATAN
#  define NK_ATAN nk_atan
#  define NK_ATAN_NEEDED

NK_LIB float
nk_atan(float x);
#endif

#ifndef NK_ATAN2
#  define NK_ATAN2 nk_atan2
#  define NK_ATAN2_NEEDED

NK_LIB float
nk_atan2(float y, float x);
#endif

NK_LIB nk_uint
nk_round_up_pow2(nk_uint v);
NK_LIB struct nk_rect
nk_shrink_rect(struct nk_rect r, float amount);
NK_LIB struct nk_rect
nk_pad_rect(struct nk_rect r, struct nk_vec2 pad);
NK_LIB void
nk_unify(struct nk_rect *clip, const struct nk_rect *a, float x0, float y0, float x1, float y1);
NK_LIB int
nk_ifloorf(float x);
NK_LIB int
nk_iceilf(float x);
NK_LIB float
nk_roundf(float x);

/* util */
enum { NK_DO_NOT_STOP_ON_NEW_LINE, NK_STOP_ON_NEW_LINE };

#if defined(NK_INCLUDE_DEFAULT_ALLOCATOR) && !defined(NK_MEMCPY) && !defined(NK_MEMSET) && !defined(NK_MEMMOVE)
#  include <string.h>
#  define NK_MEMCPY  memcpy
#  define NK_MEMSET  memset
#  define NK_MEMMOVE memmove
#  define NK_MEMCMP  memcmp
#endif

/* NK_MEMMOVE: copies between overlapping regions */
#ifndef NK_MEMMOVE
#  define NK_MEMMOVE nk_memmove
#  define NK_MEMMOVE_NEEDED

NK_LIB void *
nk_memmove(void *dst, const void *src, nk_size n);
#endif

#ifndef NK_MEMCPY
#  define NK_MEMCPY nk_memcopy
#  define NK_MEMCPY_NEEDED

NK_LIB void *
nk_memcopy(void *dst, const void *src, nk_size n);
#endif

#ifndef NK_MEMSET
#  define NK_MEMSET nk_memset
#  define NK_MEMSET_NEEDED

NK_LIB void
nk_memset(void *ptr, int c0, nk_size size);
#endif

NK_LIB void
nk_zero(void *ptr, nk_size size);
NK_LIB char *
nk_itoa(char *s, long n);
NK_LIB int
nk_string_float_limit(char *string, int prec);

#ifndef NK_DTOA
#  define NK_DTOA nk_dtoa
#  define NK_DTOA_NEEDED

NK_LIB char *
nk_dtoa(char *s, double n);
#endif

NK_LIB nk_bool
nk_pointer_owns(const struct nk_context *ctx, nk_hash id);
NK_LIB nk_bool
nk_pointer_pressed(const struct nk_context *ctx, nk_hash id);
NK_LIB nk_bool
nk_pointer_released(const struct nk_context *ctx, nk_hash id);
NK_LIB void
nk_pointer_register(
  struct nk_context *ctx,
  nk_hash id,
  nk_hash window,
  struct nk_rect bounds,
  struct nk_rect clip,
  nk_flags flags,
  int priority);

struct nk_text_shape;
/* true when it has the navigation focus */
NK_LIB nk_bool
nk_nav_stop(struct nk_context *ctx, struct nk_rect bounds, nk_flags flags);
/* for a widget that moves while focused */
NK_LIB nk_bool
nk_nav_stop_keyed(struct nk_context *ctx, struct nk_rect bounds, nk_flags flags, nk_hash key);
NK_LIB enum nk_widget_layout_states
nk_widget_nav(struct nk_rect *bounds, struct nk_context *ctx);
NK_LIB void
nk_nav_update(struct nk_context *ctx);
NK_LIB void
nk_nav_next_frame(struct nk_context *ctx);
NK_LIB void
nk_draw_text_shaped(struct nk_command_buffer *b, struct nk_rect r, const char *string, int length,
                    const struct nk_user_font *font, struct nk_color bg, struct nk_color fg, const struct nk_text_shape *shape);
NK_LIB int
nk_text_clamp(struct nk_context          *ctx,
              const struct nk_user_font *font,
              const char                *text,
              int                        text_len,
              float                      space,
              int                       *glyphs,
              float                     *text_width);
NK_LIB struct nk_vec2
nk_text_calculate_text_bounds(struct nk_context          *ctx,
                              const struct nk_user_font *font,
                              const char                *begin,
                              int                        byte_len,
                              float                      row_height,
                              const char               **remaining,
                              struct nk_vec2            *out_offset,
                              int                       *glyphs,
                              int                        op);

#ifdef NK_INCLUDE_STANDARD_VARARGS
NK_LIB int
nk_strfmt(char *buf, int buf_size, const char *fmt, va_list args);
#endif

/* math helpers that are only used by nk_dtoa */
#ifdef NK_DTOA_NEEDED
NK_LIB double
nk_pow(double x, int n);
NK_LIB int
nk_ifloord(double x);
NK_LIB int
nk_log10(double n);
#endif

/* buffer */
#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
NK_LIB void *
nk_malloc(nk_handle unused, void *old, nk_size size);
NK_LIB void
nk_mfree(nk_handle unused, void *ptr);
#endif

NK_LIB void *
nk_buffer_align(void *unaligned, nk_size align, nk_size *alignment, enum nk_buffer_allocation_type type);
NK_LIB void *
nk_buffer_alloc(struct nk_buffer *b, enum nk_buffer_allocation_type type, nk_size size, nk_size align);
NK_LIB void *
nk_buffer_realloc(struct nk_buffer *b, nk_size capacity, nk_size *size);

/* draw */
NK_LIB void
nk_command_buffer_init(struct nk_command_buffer *cb, struct nk_buffer *b, enum nk_command_clipping clip);
NK_LIB void
nk_command_buffer_reset(struct nk_command_buffer *b);
NK_LIB void *
nk_command_buffer_push(struct nk_command_buffer *b, enum nk_command_type t, nk_size size);
NK_LIB void
nk_draw_symbol(struct nk_command_buffer  *out,
               enum nk_symbol_type        type,
               struct nk_rect             content,
               struct nk_color            background,
               struct nk_color            foreground,
               float                      border_width,
               const struct nk_user_font *font);

/* buffering */
NK_LIB void
nk_start_buffer(struct nk_context *ctx, struct nk_command_buffer *b);
NK_LIB void
nk_start(struct nk_context *ctx, struct nk_window *win);
NK_LIB void
nk_start_popup(struct nk_context *ctx, struct nk_window *win);
NK_LIB void
nk_finish_popup(struct nk_context *ctx, struct nk_window *);
NK_LIB void
nk_finish_buffer(struct nk_context *ctx, struct nk_command_buffer *b);
NK_LIB void
nk_finish(struct nk_context *ctx, struct nk_window *w);
NK_LIB void
nk_build(struct nk_context *ctx);

/* text editor */
NK_LIB void
nk_textedit_clear_state(struct nk_text_edit *state, enum nk_text_edit_type type, nk_plugin_filter filter);
NK_LIB void
nk_textedit_click(struct nk_text_edit *state, float x, float y, const struct nk_user_font *font, float row_height);
NK_LIB void
nk_textedit_drag(struct nk_text_edit *state, float x, float y, const struct nk_user_font *font, float row_height);
NK_LIB void
nk_textedit_key(
  struct nk_text_edit *state, enum nk_keys key, int shift_mod, const struct nk_user_font *font, float row_height);

/* window */
enum nk_window_insert_location {
  NK_INSERT_BACK, /* inserts window into the back of list (front of screen) */
  NK_INSERT_FRONT /* inserts window into the front of list (back of screen) */
};

NK_LIB void *
nk_create_window(struct nk_context *ctx);
NK_LIB void
nk_remove_window(struct nk_context *, struct nk_window *);
NK_LIB void
nk_free_window(struct nk_context *ctx, struct nk_window *win);
NK_LIB struct nk_window *
nk_find_window(const struct nk_context *ctx, nk_hash hash, const char *name);
NK_LIB void
nk_insert_window(struct nk_context *ctx, struct nk_window *win, enum nk_window_insert_location loc);

/* pool */
NK_LIB void
nk_pool_init(struct nk_pool *pool, const struct nk_allocator *alloc, unsigned int capacity);
NK_LIB void
nk_pool_free(struct nk_pool *pool);
NK_LIB void
nk_pool_init_fixed(struct nk_pool *pool, void *memory, nk_size size);
NK_LIB struct nk_page_element *
nk_pool_alloc(struct nk_pool *pool);

/* page-element */
NK_LIB struct nk_page_element *
nk_create_page_element(struct nk_context *ctx);
NK_LIB void
nk_link_page_element_into_freelist(struct nk_context *ctx, struct nk_page_element *elem);
NK_LIB void
nk_free_page_element(struct nk_context *ctx, struct nk_page_element *elem);

/* table */
NK_LIB struct nk_table *
nk_create_table(struct nk_context *ctx);
NK_LIB void
nk_remove_table(struct nk_window *win, struct nk_table *tbl);
NK_LIB void
nk_free_table(struct nk_context *ctx, struct nk_table *tbl);
NK_LIB void
nk_push_table(struct nk_window *win, struct nk_table *tbl);
NK_LIB nk_uint *
nk_add_value(struct nk_context *ctx, struct nk_window *win, nk_hash name, nk_uint value);
NK_LIB nk_uint *
nk_find_value(const struct nk_window *win, nk_hash name);

/* panel */
NK_LIB void *
nk_create_panel(struct nk_context *ctx);
NK_LIB void
nk_free_panel(struct nk_context *, struct nk_panel *pan);
NK_LIB nk_bool
nk_panel_has_header(nk_flags flags, const char *title);
NK_LIB struct nk_vec2
nk_panel_get_padding(const struct nk_style *style, enum nk_panel_type type);
NK_LIB float
nk_panel_get_border(const struct nk_style *style, nk_flags flags, enum nk_panel_type type);
NK_LIB struct nk_color
nk_panel_get_border_color(const struct nk_style *style, enum nk_panel_type type);
NK_LIB nk_bool
nk_panel_is_sub(enum nk_panel_type type);
NK_LIB nk_bool
nk_panel_is_nonblock(enum nk_panel_type type);
NK_LIB nk_bool
nk_panel_begin(struct nk_context *ctx, const char *title, enum nk_panel_type panel_type);
NK_LIB void
nk_panel_end(struct nk_context *ctx);

/* layout */
NK_LIB float
nk_layout_row_calculate_usable_space(const struct nk_style *style,
                                     enum nk_panel_type     type,
                                     float                  total_space,
                                     int                    columns);
NK_LIB void
nk_panel_layout(const struct nk_context *ctx, struct nk_window *win, float height, int cols);
NK_LIB void
nk_row_layout(struct nk_context *ctx, enum nk_layout_format fmt, float height, int cols, int width);
NK_LIB void
nk_panel_alloc_row(const struct nk_context *ctx, struct nk_window *win);
NK_LIB void
nk_layout_widget_space(struct nk_rect *bounds, const struct nk_context *ctx, struct nk_window *win, int modify);
NK_LIB void
nk_panel_alloc_space(struct nk_rect *bounds, const struct nk_context *ctx);
NK_LIB void
nk_layout_peek(struct nk_rect *bounds, const struct nk_context *ctx);

/* popup */
NK_LIB nk_bool
nk_nonblock_begin(struct nk_context *ctx, nk_flags flags, struct nk_rect body, struct nk_rect header, enum nk_panel_type panel_type, nk_hash identity);

/* text */
struct nk_text {
  struct nk_vec2  padding;
  struct nk_color background;
  struct nk_color text;
};

NK_LIB void
nk_widget_text(struct nk_command_buffer  *o,
               struct nk_rect             b,
               const char                *string,
               int                        len,
               const struct nk_text      *t,
               nk_flags                   a,
               const struct nk_user_font *f);
NK_LIB void
nk_widget_text_wrap(struct nk_command_buffer  *o,
                    struct nk_rect             b,
                    const char                *string,
                    int                        len,
                    const struct nk_text      *t,
                    const struct nk_user_font *f);

/* button */
NK_LIB nk_bool
nk_button_behavior(nk_flags *state, struct nk_rect r, const struct nk_input *i, enum nk_button_behavior behavior);
NK_LIB const struct nk_style_item *
nk_draw_button(struct nk_command_buffer     *out,
               const struct nk_rect         *bounds,
               nk_flags                      state,
               const struct nk_style_button *style);
NK_LIB nk_bool
nk_do_button(nk_flags                     *state,
             struct nk_command_buffer     *out,
             struct nk_rect                r,
             const struct nk_style_button *style,
             const struct nk_input        *in,
             enum nk_button_behavior       behavior,
             struct nk_rect               *content);
NK_LIB void
nk_draw_button_text(struct nk_command_buffer     *out,
                    const struct nk_rect         *bounds,
                    const struct nk_rect         *content,
                    nk_flags                      state,
                    const struct nk_style_button *style,
                    const char                   *txt,
                    int                           len,
                    nk_flags                      text_alignment,
                    const struct nk_user_font    *font);
NK_LIB nk_bool
nk_do_button_text(nk_flags                     *state,
                  struct nk_command_buffer     *out,
                  struct nk_rect                bounds,
                  const char                   *string,
                  int                           len,
                  nk_flags                      align,
                  enum nk_button_behavior       behavior,
                  const struct nk_style_button *style,
                  const struct nk_input        *in,
                  const struct nk_user_font    *font);
NK_LIB void
nk_draw_button_symbol(struct nk_command_buffer     *out,
                      const struct nk_rect         *bounds,
                      const struct nk_rect         *content,
                      nk_flags                      state,
                      const struct nk_style_button *style,
                      enum nk_symbol_type           type,
                      const struct nk_user_font    *font);
NK_LIB nk_bool
nk_do_button_symbol(nk_flags                     *state,
                    struct nk_command_buffer     *out,
                    struct nk_rect                bounds,
                    enum nk_symbol_type           symbol,
                    enum nk_button_behavior       behavior,
                    const struct nk_style_button *style,
                    const struct nk_input        *in,
                    const struct nk_user_font    *font);
NK_LIB void
nk_draw_button_image(struct nk_command_buffer     *out,
                     const struct nk_rect         *bounds,
                     const struct nk_rect         *content,
                     nk_flags                      state,
                     const struct nk_style_button *style,
                     const struct nk_image        *img);
NK_LIB nk_bool
nk_do_button_image(nk_flags                     *state,
                   struct nk_command_buffer     *out,
                   struct nk_rect                bounds,
                   struct nk_image               img,
                   enum nk_button_behavior       b,
                   const struct nk_style_button *style,
                   const struct nk_input        *in);
NK_LIB void
nk_draw_button_text_symbol(struct nk_command_buffer     *out,
                           const struct nk_rect         *bounds,
                           const struct nk_rect         *label,
                           const struct nk_rect         *symbol,
                           nk_flags                      state,
                           const struct nk_style_button *style,
                           const char                   *str,
                           int                           len,
                           enum nk_symbol_type           type,
                           const struct nk_user_font    *font);
NK_LIB nk_bool
nk_do_button_text_symbol(nk_flags                     *state,
                         struct nk_command_buffer     *out,
                         struct nk_rect                bounds,
                         enum nk_symbol_type           symbol,
                         const char                   *str,
                         int                           len,
                         nk_flags                      align,
                         enum nk_button_behavior       behavior,
                         const struct nk_style_button *style,
                         const struct nk_user_font    *font,
                         const struct nk_input        *in);
NK_LIB void
nk_draw_button_text_image(struct nk_command_buffer     *out,
                          const struct nk_rect         *bounds,
                          const struct nk_rect         *label,
                          const struct nk_rect         *image,
                          nk_flags                      state,
                          const struct nk_style_button *style,
                          const char                   *str,
                          int                           len,
                          const struct nk_user_font    *font,
                          const struct nk_image        *img);
NK_LIB nk_bool
nk_do_button_text_image(nk_flags                     *state,
                        struct nk_command_buffer     *out,
                        struct nk_rect                bounds,
                        struct nk_image               img,
                        const char                   *str,
                        int                           len,
                        nk_flags                      align,
                        enum nk_button_behavior       behavior,
                        const struct nk_style_button *style,
                        const struct nk_user_font    *font,
                        const struct nk_input        *in);

/* toggle */
enum nk_toggle_type { NK_TOGGLE_CHECK, NK_TOGGLE_OPTION };

NK_LIB nk_bool
nk_toggle_behavior(const struct nk_input *in, struct nk_rect select, nk_flags *state, nk_bool active);
NK_LIB void
nk_draw_checkbox(struct nk_command_buffer     *out,
                 nk_flags                      state,
                 const struct nk_style_toggle *style,
                 nk_bool                       active,
                 const struct nk_rect         *label,
                 const struct nk_rect         *selector,
                 const struct nk_rect         *cursors,
                 const char                   *string,
                 int                           len,
                 const struct nk_user_font    *font,
                 nk_flags                      text_alignment);
NK_LIB void
nk_draw_option(struct nk_command_buffer     *out,
               nk_flags                      state,
               const struct nk_style_toggle *style,
               nk_bool                       active,
               const struct nk_rect         *label,
               const struct nk_rect         *selector,
               const struct nk_rect         *cursors,
               const char                   *string,
               int                           len,
               const struct nk_user_font    *font,
               nk_flags                      text_alignment);
NK_LIB nk_bool
nk_do_toggle(nk_flags                     *state,
             struct nk_command_buffer     *out,
             struct nk_rect                r,
             nk_bool                      *active,
             const char                   *str,
             int                           len,
             enum nk_toggle_type           type,
             const struct nk_style_toggle *style,
             const struct nk_input        *in,
             const struct nk_user_font    *font,
             nk_flags                      widget_alignment,
             nk_flags                      text_alignment,
             nk_hash                       id);

/* progress */
NK_LIB nk_size
nk_progress_behavior(nk_flags        *state,
                     struct nk_input *in,
                     struct nk_rect   r,
                     struct nk_rect   cursor,
                     nk_size          max,
                     nk_size          value,
                     nk_bool          modifiable);
NK_LIB void
nk_draw_progress(struct nk_command_buffer       *out,
                 nk_flags                        state,
                 const struct nk_style_progress *style,
                 const struct nk_rect           *bounds,
                 const struct nk_rect           *scursor,
                 nk_size                         value,
                 nk_size                         max);
NK_LIB nk_size
nk_do_progress(nk_flags                       *state,
               struct nk_command_buffer       *out,
               struct nk_rect                  bounds,
               nk_size                         value,
               nk_size                         max,
               nk_bool                         modifiable,
               const struct nk_style_progress *style,
               struct nk_input                *in);

/* slider */
NK_LIB float
nk_slider_behavior(nk_flags        *state,
                   struct nk_rect  *logical_cursor,
                   struct nk_rect  *visual_cursor,
                   struct nk_input *in,
                   struct nk_rect   bounds,
                   float            slider_min,
                   float            slider_max,
                   float            slider_value,
                   float            slider_step,
                   float            slider_steps);
NK_LIB void
nk_draw_slider(struct nk_command_buffer     *out,
               nk_flags                      state,
               const struct nk_style_slider *style,
               const struct nk_rect         *bounds,
               const struct nk_rect         *visual_cursor,
               float                         min,
               float                         value,
               float                         max);
NK_LIB float
nk_do_slider(nk_flags                     *state,
             struct nk_command_buffer     *out,
             struct nk_rect                bounds,
             float                         min,
             float                         val,
             float                         max,
             float                         step,
             const struct nk_style_slider *style,
             struct nk_input              *in,
             const struct nk_user_font    *font);

/* scrollbar */
NK_LIB float
nk_scrollbar_behavior(nk_flags             *state,
                      struct nk_input      *in,
                      int                   has_scrolling,
                      const struct nk_rect *scroll,
                      const struct nk_rect *cursor,
                      const struct nk_rect *empty0,
                      const struct nk_rect *empty1,
                      float                 scroll_offset,
                      float                 max_offset,
                      float                 scroll_step,
                      float                 cursor_travel,
                      enum nk_orientation   o);
NK_LIB void
nk_draw_scrollbar(struct nk_command_buffer        *out,
                  nk_flags                         state,
                  const struct nk_style_scrollbar *style,
                  const struct nk_rect            *bounds,
                  const struct nk_rect            *scroll);
NK_LIB float
nk_do_scrollbarv_id(
  nk_flags *state,
  struct nk_command_buffer *out,
  struct nk_rect scroll,
  int has_scrolling,
  float offset,
  float target,
  float step,
  float button_pixel_inc,
  const struct nk_style_scrollbar *style,
  struct nk_input *in,
  const struct nk_user_font *font,
  nk_hash id,
  struct nk_rect clip);
NK_LIB float
nk_do_scrollbarv(
  nk_flags *state,
  struct nk_command_buffer *out,
  struct nk_rect scroll,
  int has_scrolling,
  float offset,
  float target,
  float step,
  float button_pixel_inc,
  const struct nk_style_scrollbar *style,
  struct nk_input *in,
  const struct nk_user_font *font);
NK_LIB float
nk_do_scrollbarh_id(
  nk_flags *state,
  struct nk_command_buffer *out,
  struct nk_rect scroll,
  int has_scrolling,
  float offset,
  float target,
  float step,
  float button_pixel_inc,
  const struct nk_style_scrollbar *style,
  struct nk_input *in,
  const struct nk_user_font *font,
  nk_hash id,
  struct nk_rect clip);
NK_LIB float
nk_do_scrollbarh(
  nk_flags *state,
  struct nk_command_buffer *out,
  struct nk_rect scroll,
  int has_scrolling,
  float offset,
  float target,
  float step,
  float button_pixel_inc,
  const struct nk_style_scrollbar *style,
  struct nk_input *in,
  const struct nk_user_font *font);

/* selectable */
NK_LIB void
nk_draw_selectable(struct nk_command_buffer         *out,
                   nk_flags                          state,
                   const struct nk_style_selectable *style,
                   nk_bool                           active,
                   const struct nk_rect             *bounds,
                   const struct nk_rect             *icon,
                   const struct nk_image            *img,
                   enum nk_symbol_type               sym,
                   const char                       *string,
                   int                               len,
                   nk_flags                          align,
                   const struct nk_user_font        *font);
NK_LIB nk_bool
nk_do_selectable(nk_flags                         *state,
                 struct nk_command_buffer         *out,
                 struct nk_rect                    bounds,
                 const char                       *str,
                 int                               len,
                 nk_flags                          align,
                 nk_bool                          *value,
                 const struct nk_style_selectable *style,
                 const struct nk_input            *in,
                 const struct nk_user_font        *font,
                 nk_hash                           id);
NK_LIB nk_bool
nk_do_selectable_image(nk_flags                         *state,
                       struct nk_command_buffer         *out,
                       struct nk_rect                    bounds,
                       const char                       *str,
                       int                               len,
                       nk_flags                          align,
                       nk_bool                          *value,
                       const struct nk_image            *img,
                       const struct nk_style_selectable *style,
                       const struct nk_input            *in,
                       const struct nk_user_font        *font,
                       nk_hash                           id);

/* edit */
NK_LIB void
nk_edit_draw_text(struct nk_command_buffer   *out,
                  const struct nk_style_edit *style,
                  float                       pos_x,
                  float                       pos_y,
                  float                       x_offset,
                  const char                 *text,
                  int                         byte_len,
                  float                       row_height,
                  const struct nk_user_font  *font,
                  struct nk_color             background,
                  struct nk_color             foreground,
                  nk_bool                     is_selected);
NK_LIB nk_flags
nk_do_edit(nk_flags                   *state,
           struct nk_command_buffer   *out,
           struct nk_rect              bounds,
           nk_flags                    flags,
           nk_plugin_filter            filter,
           struct nk_text_edit        *edit,
           const struct nk_style_edit *style,
           struct nk_input            *in,
           const struct nk_user_font  *font);

/* color-picker */
NK_LIB nk_bool
nk_color_picker_behavior(nk_flags              *state,
                         const struct nk_rect  *bounds,
                         const struct nk_rect  *matrix,
                         const struct nk_rect  *hue_bar,
                         const struct nk_rect  *alpha_bar,
                         struct nk_colorf      *color,
                         const struct nk_input *in);
NK_LIB void
nk_draw_color_picker(struct nk_command_buffer *o,
                     const struct nk_rect     *matrix,
                     const struct nk_rect     *hue_bar,
                     const struct nk_rect     *alpha_bar,
                     struct nk_colorf          col);
NK_LIB nk_bool
nk_do_color_picker(nk_flags                  *state,
                   struct nk_command_buffer  *out,
                   struct nk_colorf          *col,
                   enum nk_color_format       fmt,
                   struct nk_rect             bounds,
                   struct nk_vec2             padding,
                   const struct nk_input     *in,
                   const struct nk_user_font *font);

/* property */
enum nk_property_status {
  NK_PROPERTY_DEFAULT,
  NK_PROPERTY_EDIT,
  NK_PROPERTY_DRAG,
};

enum nk_property_filter {
  NK_FILTER_INT,
  NK_FILTER_FLOAT,
};

enum nk_property_kind {
  NK_PROPERTY_INT,
  NK_PROPERTY_FLOAT,
  NK_PROPERTY_DOUBLE,
};

union nk_property {
  int    i;
  float  f;
  double d;
};

struct nk_property_variant {
  enum nk_property_kind kind;
  union nk_property     value;
  union nk_property     min_value;
  union nk_property     max_value;
  union nk_property     step;
};

NK_LIB struct nk_property_variant
nk_property_variant_int(int value, int min_value, int max_value, int step);
NK_LIB struct nk_property_variant
nk_property_variant_float(float value, float min_value, float max_value, float step);
NK_LIB struct nk_property_variant
nk_property_variant_double(double value, double min_value, double max_value, double step);

NK_LIB void
nk_drag_behavior(nk_flags                   *state,
                 const struct nk_input      *in,
                 struct nk_rect              drag,
                 struct nk_property_variant *variant,
                 float                       inc_per_pixel);
NK_LIB void
nk_property_behavior(nk_flags                   *ws,
                     const struct nk_input      *in,
                     struct nk_rect              property,
                     struct nk_rect              label,
                     struct nk_rect              edit,
                     struct nk_rect              empty,
                     int                        *state,
                     struct nk_property_variant *variant,
                     float                       inc_per_pixel);
NK_LIB void
nk_draw_property(struct nk_command_buffer       *out,
                 const struct nk_style_property *style,
                 const struct nk_rect           *bounds,
                 const struct nk_rect           *label,
                 nk_flags                        state,
                 const char                     *name,
                 int                             len,
                 const struct nk_user_font      *font);
NK_LIB void
nk_do_property(nk_flags                       *ws,
               struct nk_command_buffer       *out,
               struct nk_rect                  property,
               const char                     *name,
               struct nk_property_variant     *variant,
               float                           inc_per_pixel,
               char                           *buffer,
               int                            *len,
               int                            *state,
               int                            *cursor,
               int                            *select_begin,
               int                            *select_end,
               const struct nk_style_property *style,
               enum nk_property_filter         filter,
               struct nk_input                *in,
               const struct nk_user_font      *font,
               struct nk_text_edit            *text_edit,
               enum nk_button_behavior         behavior,
               nk_hash                         id);
NK_LIB void
nk_property(struct nk_context            *ctx,
            const char                   *name,
            struct nk_property_variant   *variant,
            float                         inc_per_pixel,
            const enum nk_property_filter filter);


#endif /* NK_NUKLEAR_H_ */
