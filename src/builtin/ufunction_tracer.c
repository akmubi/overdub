#include "builtin.h"
#include "common.h"

#include "overdub/arena.h"
#include "overdub/file.h"
#include "overdub/input.h"
#include "overdub/path.h"
#include "overdub/str.h"
#include "overdub/types.h"
#include "overdub/unreal.h"

#include "globals.h"
#include "log.h"
#include "mod_manager.h"
#include "ui_nuklear.h"

#include "vendor_nuklear.h"
#include "vendor_stb.h"

#include <stdio.h>

#define CFG_MAX_CALLS_ID   "max-calls"
#define CFG_OPEN_WINDOW_ID "open-window"
#define CFG_PAGE_SIZE_ID   "page-size"

#define DETAIL_C_ROW_COLLAPSIBLE_BG     nk_rgba(34, 43, 48, 210)
#define DETAIL_C_ROW_COLLAPSIBLE_HOVER  nk_rgba(95, 178, 145, 255)
#define DETAIL_C_ROW_COLLAPSIBLE_ACTIVE nk_rgba(50, 65, 72, 245)

#define TRACE_RAW_ALIGN       (16)
#define TRACE_SAVE_PATH_MAX   (260)
#define TRACE_FILTER_TEXT_CAP (4 * KB)
#define TRACE_FILTER_RULE_MAX (128)

#define TRACE_PARAMETER_MAX_DEPTH       (8)
#define TRACE_PARAMETER_MAX_ELEMENTS    (64)
#define TRACE_PARAMETER_MAX_NODES       (256)
#define TRACE_PARAMETER_MAX_TEXT_LENGTH (512)
#define TRACE_PARAMETER_MEMORY_LIMIT    (64 * MB)

#define TRACE_CALL_COL_COUNT    (8)
#define TRACE_CALL_COL_SEQ      "SEQ"
#define TRACE_CALL_COL_TIME     "TIME"
#define TRACE_CALL_COL_DURATION "DURATION (us)"
#define TRACE_CALL_COL_DEPTH    "DEPTH"
#define TRACE_CALL_COL_KIND     "SOURCE"
#define TRACE_CALL_COL_CLASS    "CLASS"
#define TRACE_CALL_COL_OBJECT   "OBJECT"
#define TRACE_CALL_COL_FUNCTION "FUNCTION"

#define TRACE_CALL_HOOK_KIND_PE            "PE"
#define TRACE_CALL_HOOK_KIND_INVOKE        "I"
#define TRACE_CALL_HOOK_KIND_PE_AND_INVOKE "PE+I"

typedef uint8_t trace_hook_kind_t;
enum {
  TRACE_HOOK_PROCESS_EVENT = 0,
  TRACE_HOOK_INVOKE        = 1,
};

typedef uint8_t trace_parameter_state_t;
enum {
  TRACE_PARAMETERS_NONE = 0,
  TRACE_PARAMETERS_AVAILABLE,
  TRACE_PARAMETERS_INVOKE_UNAVAILABLE,
  TRACE_PARAMETERS_INVALID,
  TRACE_PARAMETERS_MEMORY_LIMIT,
};

typedef uint8_t trace_filter_sign_t;
enum {
  TRACE_FILTER_SIGN_NONE,
  TRACE_FILTER_SIGN_INCLUDE,
  TRACE_FILTER_SIGN_EXCLUDE,
};

typedef uint8_t trace_filter_target_t;
enum {
  TRACE_FILTER_TARGET_NONE,
  TRACE_FILTER_TARGET_SELF_NAME,
  TRACE_FILTER_TARGET_SELF_OUTER_NAME,
  TRACE_FILTER_TARGET_CLASS_NAME,
  TRACE_FILTER_TARGET_CLASS_OUTER_NAME,
  TRACE_FILTER_TARGET_CLASS_INHERIT,
  TRACE_FILTER_TARGET_FUNC_NAME,
  TRACE_FILTER_TARGET_FUNC_OUTER_NAME,

  TRACE_FILTER_TARGET_MAX,
};

typedef struct trace_filter_rule_s trace_filter_rule_t;
struct trace_filter_rule_s {
  str_t                 text;
  trace_filter_target_t target;
  trace_filter_sign_t   sign;
};

typedef struct trace_filter_set_s trace_filter_set_t;
struct trace_filter_set_s {
  trace_filter_rule_t *rules;
  uint32_t             rule_count;
  char                *rule_input;
  uint32_t             rule_input_len;
  char                *preview;
  uint32_t             preview_len;
  bool                 ignore_case;
  bool                 exact_match;
};

typedef TARRAY(void) tarray_view_t;

typedef uint8_t trace_filter_dialog_kind_t;
enum {
  TRACE_FILTER_DIALOG_NONE,
  TRACE_FILTER_DIALOG_CAPTURE,
};

typedef struct trace_call_s trace_call_t;
struct trace_call_s {
  /* capture order */
  trace_call_t *next;

  /* captured-call tree */
  trace_call_t *parent;
  trace_call_t *first_child;
  trace_call_t *last_child;
  trace_call_t *next_sibling;

  uint64_t start_us;
  uint64_t end_us;
  uint32_t seq;
  uint32_t depth;

  uobject_t *self;
  ufunc_t   *func;

  fname_t self_fname;
  fname_t class_fname;
  fname_t func_fname;

  ui_text_span_t class_name;
  ui_text_span_t self_name;
  ui_text_span_t func_name;

  unreal_prop_snapshot_t *first_input;
  unreal_prop_snapshot_t *last_input;
  unreal_prop_snapshot_t *first_output;
  unreal_prop_snapshot_t *last_output;
  unreal_prop_snapshot_t *first_return;
  unreal_prop_snapshot_t *last_return;

  uint32_t                parameter_node_count;
  trace_parameter_state_t parameter_state;
  uint8_t                 source_flags;
  uint8_t                 consumed_flags;
  uobject_kind_t          self_kind;
  bool                    parameters_truncated;
  bool                    maximized;
};

typedef struct trace_frame_s trace_frame_t;
struct trace_frame_s {
  trace_frame_t *prev;
  trace_frame_t *free_next;

  uobject_t *self;
  ufunc_t   *func;

  trace_call_t     *call;
  trace_hook_kind_t kind;

  bool owns_logical_call;
  bool invoke_seen;
};

typedef struct trace_ui_s trace_ui_t;
struct trace_ui_s {
  bool           closed;
  bool           ignore_case;
  bool           exact_match;
  bool           capture_nested_calls;
  char          *capture_filter_input;
  uint32_t       capture_filter_input_len;
  char          *save_path;
  uint32_t       save_path_len;
  bool           filter_dialog_is_open;
  struct nk_rect filter_dialog_bounds;
  uint32_t       page_idx;
  arena_t        page_arena;
  allocator_t    page_alloc;

  ui_text_span_t         seq;
  ui_text_span_t         time;
  ui_text_span_t         duration;
  ui_text_span_t         depth;
  ui_text_span_t         kind;
  ui_text_span_t         class_name;
  ui_text_span_t         self_name;
  ui_text_span_t         func_name;
  ui_text_span_t         kind_pe;
  ui_text_span_t         kind_invoke;
  ui_text_span_t         kind_pe_and_invoke;
  struct nk_grid_state   call_grid;
  struct nk_grid_state   parameter_grid;
  ui_nk_splitter_state_t parameter_splitter;
  trace_call_t          *selected_call;
};

typedef struct trace_cfg_s trace_cfg_t;
struct trace_cfg_s {
  mod_cfg_handle_t max_calls_h;
  mod_cfg_handle_t open_window_h;
  mod_cfg_handle_t page_size_h;
};

typedef struct trace_tool_s trace_tool_t;
struct trace_tool_s {
  allocator_t perm;
  uint64_t    perm_size;

  trace_call_t *first_call;
  trace_call_t *last_call;

  trace_call_t *first_root;
  trace_call_t *last_root;

  trace_call_t *active_captured_call;

  trace_frame_t *frame_top;
  trace_frame_t *frame_free;

  uint32_t logical_depth;
  uint32_t dropped_frame_depth;

  uint32_t call_count;
  uint32_t max_call_count;
  uint32_t seq_counter;
  uint64_t parameter_bytes;

  bool capture_full;
  bool clear_pending;
  bool capturing;

  trace_filter_set_t capture_filter;
  trace_ui_t         ui;
  trace_cfg_t        cfg;

  mod_handle_t       handle;
  struct nk_context *ctx;
  bool               inited;
};

static trace_tool_t g_trace_tool = {0};

static trace_frame_t *
trace_frame_alloc(trace_tool_t *tool)
{
  trace_frame_t *frame = tool->frame_free;
  if (frame) {
    tool->frame_free = frame->free_next;
    mem_zero(frame, sizeof(*frame));
    return frame;
  }

  return ALLOCATOR_ALLOC_ZERO(tool->perm, trace_frame_t);
}

static void
trace_frame_release(trace_tool_t *tool, trace_frame_t *frame)
{
  ASSERT(tool != NULL);
  ASSERT(frame != NULL);

  frame->free_next = tool->frame_free;
  tool->frame_free = frame;
}

static trace_frame_t *
trace_frame_push(trace_tool_t *tool, trace_hook_kind_t kind, uobject_t *self, ufunc_t *func)
{
  if (tool->dropped_frame_depth > 0) {
    tool->dropped_frame_depth += 1;
    return NULL;
  }

  trace_frame_t *frame = trace_frame_alloc(tool);
  if (!frame) {
    tool->capture_full        = true;
    tool->dropped_frame_depth = 1;
    return NULL;
  }

  frame->kind = kind;
  frame->self = self;
  frame->func = func;
  frame->prev = tool->frame_top;

  tool->frame_top = frame;
  return frame;
}

static trace_frame_t *
trace_frame_pop(trace_tool_t *tool, trace_hook_kind_t kind, uobject_t *self, ufunc_t *func)
{
  trace_frame_t *frame = tool->frame_top;

  ASSERT(frame != NULL);
  ASSERT(frame->kind == kind);
  ASSERT(frame->self == self);
  ASSERT(frame->func == func);

  tool->frame_top = frame->prev;
  return frame;
}

static trace_call_t *
trace_call_alloc(trace_tool_t *tool)
{
  if (tool->call_count >= tool->max_call_count) {
    return NULL;
  }

  trace_call_t *call = ALLOCATOR_ALLOC_ZERO(tool->perm, trace_call_t);
  if (!call) {
    tool->capture_full = true;
    return NULL;
  }

  call->seq = ++tool->seq_counter;

  if (tool->last_call) {
    tool->last_call->next = call;
  } else {
    tool->first_call = call;
  }

  tool->last_call   = call;
  tool->call_count += 1;

  if (!tool->ui.selected_call) {
    tool->ui.selected_call = call;
  }

  return call;
}

static void
trace_call_link(trace_tool_t *tool, trace_call_t *call, trace_call_t *parent)
{
  ASSERT(tool != NULL);
  ASSERT(call != NULL);

  call->parent = parent;

  if (parent) {
    if (parent->last_child) {
      parent->last_child->next_sibling = call;
    } else {
      parent->first_child = call;
    }

    parent->last_child = call;
  } else {
    if (tool->last_root) {
      tool->last_root->next_sibling = call;
    } else {
      tool->first_root = call;
    }

    tool->last_root = call;
  }
}

static void
trace_rebuild_capture_rules(trace_tool_t *tool)
{
  ASSERT(tool != NULL);

  trace_filter_set_t *set         = &tool->capture_filter;
  str_t               input       = str_make(tool->ui.capture_filter_input, tool->ui.capture_filter_input_len);
  bool                ignore_case = tool->ui.ignore_case;
  bool                exact_match = tool->ui.exact_match;

  set->rule_count     = 0;
  set->ignore_case    = ignore_case;
  set->exact_match    = exact_match;
  set->preview_len    = 0;
  set->rule_input_len = (uint32_t)str_write_data(input, set->rule_input, TRACE_FILTER_TEXT_CAP);

  temp_t tmp = temp_begin();
  {
    str_t splits[] = {
      STR_LIT(";"),
      STR_LIT("\n"),
      STR_LIT("\r"),
    };

    str_list_t tokens = str_split(tmp.alloc, str_make(set->rule_input, set->rule_input_len), COUNTOF(splits), splits);
    for (str_node_t *node = tokens.first; node && set->rule_count < TRACE_FILTER_RULE_MAX; node = node->next) {
      str_t raw   = str_trim_space(node->str);
      str_t token = raw;
      if (str_is_empty(raw)) {
        continue;
      }

      trace_filter_sign_t sign = TRACE_FILTER_SIGN_NONE;
      if (token.data[0] == '+') {
        sign = TRACE_FILTER_SIGN_INCLUDE;
      } else if (token.data[0] == '-') {
        sign = TRACE_FILTER_SIGN_EXCLUDE;
      } else {
        continue;
      }

      token = str_slice(token, 1, token.len);
      if (str_is_empty(token)) {
        continue;
      }

      str_t      split  = STR_LIT(":");
      str_list_t fields = str_split(tmp.alloc, token, 1, &split);

      str_t target_str = STR_NULL;
      str_t filter_str = STR_NULL;

      if (fields.count == 2) {
        target_str = str_trim_space(fields.first->str);
        filter_str = str_trim_space(fields.last->str);
      } else if (fields.count == 1) {
        target_str = STR_LIT("func");
        filter_str = str_trim_space(fields.first->str);
      } else {
        continue;
      }

      if (str_is_empty(target_str) || str_is_empty(filter_str)) {
        continue;
      }

      trace_filter_target_t target = TRACE_FILTER_TARGET_NONE;
      if (str_equal_icase(target_str, STR_LIT("self_name")) || str_equal_icase(target_str, STR_LIT("self")) || str_equal_icase(target_str, STR_LIT("obj")) ||
          str_equal_icase(target_str, STR_LIT("object"))) {
        target = TRACE_FILTER_TARGET_SELF_NAME;
      } else if (str_equal_icase(target_str, STR_LIT("self_outer_name")) || str_equal_icase(target_str, STR_LIT("self_outer")) ||
                 str_equal_icase(target_str, STR_LIT("obj_outer")) || str_equal_icase(target_str, STR_LIT("object_outer"))) {
        target = TRACE_FILTER_TARGET_SELF_OUTER_NAME;
      } else if (str_equal_icase(target_str, STR_LIT("class_name")) || str_equal_icase(target_str, STR_LIT("class")) || str_equal_icase(target_str, STR_LIT("self_class"))) {
        target = TRACE_FILTER_TARGET_CLASS_NAME;
      } else if (str_equal_icase(target_str, STR_LIT("class_outer_name")) || str_equal_icase(target_str, STR_LIT("class_outer")) ||
                 str_equal_icase(target_str, STR_LIT("self_class_outer"))) {
        target = TRACE_FILTER_TARGET_CLASS_OUTER_NAME;
      } else if (str_equal_icase(target_str, STR_LIT("class_inherit")) || str_equal_icase(target_str, STR_LIT("class_super")) ||
                 str_equal_icase(target_str, STR_LIT("self_super"))) {
        target = TRACE_FILTER_TARGET_CLASS_INHERIT;
      } else if (str_equal_icase(target_str, STR_LIT("func_name")) || str_equal_icase(target_str, STR_LIT("func")) || str_equal_icase(target_str, STR_LIT("function"))) {
        target = TRACE_FILTER_TARGET_FUNC_NAME;
      } else if (str_equal_icase(target_str, STR_LIT("func_name_outer")) || str_equal_icase(target_str, STR_LIT("func_outer_name")) ||
                 str_equal_icase(target_str, STR_LIT("func_outer")) || str_equal_icase(target_str, STR_LIT("function_outer"))) {
        target = TRACE_FILTER_TARGET_FUNC_OUTER_NAME;
      } else {
        continue;
      }

      trace_filter_rule_t *rule = &set->rules[set->rule_count++];
      rule->sign                = sign;
      rule->target              = target;
      rule->text                = filter_str;

      if (set->preview_len < TRACE_FILTER_TEXT_CAP) {
        if (set->preview_len > 0) {
          set->preview_len += stbsp_snprintf(set->preview + set->preview_len, TRACE_FILTER_TEXT_CAP - set->preview_len, ";%.*s", STR_ARG(raw));
        } else {
          set->preview_len += stbsp_snprintf(set->preview + set->preview_len, TRACE_FILTER_TEXT_CAP - set->preview_len, "%.*s", STR_ARG(raw));
        }
      }
    }
  }
  temp_end(tmp);
}

static bool
trace_uobject_name_matches(uobject_t *obj, str_t text, bool ignore_case, bool exact_match)
{
  return obj && unreal_fname_match_text(obj->name, text, ignore_case, exact_match);
}

static bool
trace_uobject_outer_chain_matches(uobject_t *obj, str_t text, bool ignore_case, bool exact_match)
{
  return unreal_outer_chain_contains(obj ? obj->outer : NULL, text, ignore_case, exact_match);
}

static bool
trace_filter_rule_matches(trace_filter_set_t *set, trace_filter_rule_t *rule, uobject_t *self, ufunc_t *func)
{
  uobject_t *class_obj = (uobject_t *)(self ? self->cls : NULL);
  uobject_t *func_obj  = (uobject_t *)func;

  switch (rule->target) {
  case TRACE_FILTER_TARGET_SELF_NAME:
    return trace_uobject_name_matches(self, rule->text, set->ignore_case, set->exact_match);
  case TRACE_FILTER_TARGET_SELF_OUTER_NAME:
    return trace_uobject_outer_chain_matches(self, rule->text, set->ignore_case, set->exact_match);
  case TRACE_FILTER_TARGET_CLASS_NAME:
    return trace_uobject_name_matches(class_obj, rule->text, set->ignore_case, set->exact_match);
  case TRACE_FILTER_TARGET_CLASS_OUTER_NAME:
    return trace_uobject_outer_chain_matches(class_obj, rule->text, set->ignore_case, set->exact_match);
  case TRACE_FILTER_TARGET_CLASS_INHERIT:
    return unreal_super_chain_contains(self ? self->cls : NULL, rule->text, set->ignore_case, set->exact_match);
  case TRACE_FILTER_TARGET_FUNC_NAME:
    return trace_uobject_name_matches(func_obj, rule->text, set->ignore_case, set->exact_match);
  case TRACE_FILTER_TARGET_FUNC_OUTER_NAME:
    return trace_uobject_outer_chain_matches(func_obj, rule->text, set->ignore_case, set->exact_match);
  }
  return false;
}

static bool
trace_filter_set_passes(trace_filter_set_t *set, uobject_t *self, ufunc_t *func)
{
  bool has_include = false;
  bool any_matched = false;

  for (uint32_t i = 0; i < set->rule_count; ++i) {
    trace_filter_rule_t *rule = &set->rules[i];

    if (rule->sign == TRACE_FILTER_SIGN_INCLUDE) {
      has_include = true;

      if (trace_filter_rule_matches(set, rule, self, func)) {
        any_matched = true;
        break;
      }
    }
  }

  if (has_include && !any_matched) {
    return false;
  }

  for (uint32_t i = 0; i < set->rule_count; ++i) {
    trace_filter_rule_t *rule = &set->rules[i];

    if (rule->sign == TRACE_FILTER_SIGN_EXCLUDE) {
      if (trace_filter_rule_matches(set, rule, self, func)) {
        return false;
      }
    }
  }

  return true;
}

static trace_call_t *
trace_call_root_at(trace_tool_t *tool, uint32_t index)
{
  trace_call_t *call = tool->first_call;
  for (uint32_t i = 0; call && i < index; ++i) {
    call = call->next_sibling;
  }
  return call;
}

static uint32_t
trace_call_root_count(trace_tool_t *tool)
{
  uint32_t count = 0;
  for (trace_call_t *call = tool->first_call; call; call = call->next_sibling) {
    count += 1;
  }
  return count;
}

static void
trace_call_cache_names(trace_tool_t *tool, trace_call_t *call)
{
  ASSERT(tool != NULL);
  ASSERT(tool->ctx != NULL);
  ASSERT(call != NULL);

  if (str_is_empty(call->self_name.str)) {
    call->self_name = ui_text_span_make(tool->ctx, unreal_fname_to_str(call->self_fname, tool->ui.page_alloc));
  }

  if (str_is_empty(call->class_name.str)) {
    call->class_name = ui_text_span_make(tool->ctx, unreal_fname_to_str(call->class_fname, tool->ui.page_alloc));
  }

  if (str_is_empty(call->func_name.str)) {
    call->func_name = ui_text_span_make(tool->ctx, unreal_fname_to_str(call->func_fname, tool->ui.page_alloc));
  }
}

static bool
trace_parameter_layout_is_valid(ufunc_t *func, fprop_t *prop)
{
  if (!func || !prop || prop->offset_internal < 0 || prop->elem_size <= 0 || prop->array_dim <= 0) {
    return false;
  }

  uint64_t end = (uint64_t)prop->offset_internal + unreal_fprop_complete_size(prop);
  return end <= func->params_size;
}

static void
trace_parameter_push(trace_call_t *call, unreal_func_param_role_t role, unreal_prop_snapshot_t *snapshot)
{
  if (role == UNREAL_FUNC_PARAM_INPUT) {
    QUEUE_PUSH(call->first_input, call->last_input, snapshot);
  } else if (role == UNREAL_FUNC_PARAM_OUTPUT) {
    QUEUE_PUSH(call->first_output, call->last_output, snapshot);
  } else {
    QUEUE_PUSH(call->first_return, call->last_return, snapshot);
  }
}

static bool
trace_parameter_should_capture(unreal_func_param_role_t role, bool capture_inputs)
{
  if (capture_inputs) {
    return role == UNREAL_FUNC_PARAM_INPUT;
  }

  return role == UNREAL_FUNC_PARAM_OUTPUT || role == UNREAL_FUNC_PARAM_RETURN;
}

static void
trace_parameters_capture(trace_tool_t *tool, trace_call_t *call, const void *params, bool capture_inputs)
{
  if (!tool || !call || !call->func || call->parameter_state != TRACE_PARAMETERS_AVAILABLE) {
    return;
  }

  if (call->func->params_size > 0 && !params) {
    call->parameter_state = TRACE_PARAMETERS_INVALID;
    return;
  }

  if (tool->parameter_bytes >= TRACE_PARAMETER_MEMORY_LIMIT) {
    if (call->parameter_node_count > 0) {
      call->parameters_truncated = true;
    } else {
      call->parameter_state = TRACE_PARAMETERS_MEMORY_LIMIT;
    }

    return;
  }

  unreal_prop_snapshot_builder_t builder = {0};
  unreal_prop_snapshot_builder_init(&builder, tool->perm);
  builder.max_depth              = TRACE_PARAMETER_MAX_DEPTH;
  builder.max_container_elements = TRACE_PARAMETER_MAX_ELEMENTS;
  builder.max_text_length        = TRACE_PARAMETER_MAX_TEXT_LENGTH;

  if (call->parameter_node_count < TRACE_PARAMETER_MAX_NODES) {
    builder.max_nodes = TRACE_PARAMETER_MAX_NODES - call->parameter_node_count;
  } else {
    builder.max_nodes = 0;
  }

  arena_t *perm_arena = (arena_t *)tool->perm.data;

  uint64_t memory_before = arena_get_used(perm_arena);
  for (ffield_t *field = call->func->child_props; field; field = field->next) {
    fprop_t *prop = (fprop_t *)field;
    if (!(prop->prop_flags & CPF_PARM)) {
      continue;
    }

    unreal_func_param_role_t role = unreal_fprop_get_param_role(prop);
    if (!trace_parameter_should_capture(role, capture_inputs)) {
      continue;
    }

    if (!trace_parameter_layout_is_valid(call->func, prop)) {
      call->parameter_state = TRACE_PARAMETERS_INVALID;
      break;
    }

    unreal_prop_snapshot_t *snapshot = NULL;
    temp_t                  tmp      = temp_begin_conflict(tool->perm);
    {
      str_t       name  = unreal_fname_to_str(prop->name, tmp.alloc);
      const void *value = (const uint8_t *)params + prop->offset_internal;
      snapshot = unreal_fprop_snapshot_build(&builder, prop, name, value);
    }
    temp_end(tmp);

    if (!snapshot) {
      call->parameters_truncated = true;
      break;
    }

    trace_parameter_push(call, role, snapshot);
  }

  call->parameter_node_count += builder.node_count;
  call->parameters_truncated  = call->parameters_truncated || builder.truncated;
  tool->parameter_bytes      += arena_get_used(perm_arena) - memory_before;
}

static trace_call_t *
trace_logical_call_begin(trace_tool_t *tool, uobject_t *self, ufunc_t *func, uint8_t source)
{
  uint32_t depth       = tool->logical_depth;
  tool->logical_depth += 1;

  if (!tool->capturing || !self || !func) {
    return NULL;
  }

  bool in_capture_scope = tool->ui.capture_nested_calls && tool->active_captured_call != NULL;

  if (!in_capture_scope && !trace_filter_set_passes(&tool->capture_filter, self, func)) {
    return NULL;
  }

  trace_call_t *call = trace_call_alloc(tool);
  if (!call) {
    return NULL;
  }

  call->depth           = depth;
  call->self            = self;
  call->func            = func;
  call->self_fname      = self->name;
  call->class_fname     = self->cls ? self->cls->name : (fname_t){0};
  call->func_fname      = func->name;
  call->self_kind       = uobject_kind(self);
  call->source_flags    = source;
  call->parameter_state = TRACE_PARAMETERS_NONE;

  trace_call_link(tool, call, tool->active_captured_call);

  tool->active_captured_call = call;
  return call;
}

static void
trace_logical_call_end(trace_tool_t *tool, trace_call_t *call)
{
  ASSERT(tool->logical_depth > 0);

  if (call) {
    ASSERT(tool->active_captured_call == call);

    tool->active_captured_call = call->parent;
  }

  tool->logical_depth -= 1;
}

static void
trace_clear_now(trace_tool_t *tool)
{
  ASSERT(tool->frame_top == NULL);
  ASSERT(tool->dropped_frame_depth == 0);

  tool->first_call           = NULL;
  tool->last_call            = NULL;
  tool->first_root           = NULL;
  tool->last_root            = NULL;
  tool->active_captured_call = NULL;

  tool->frame_free       = NULL;
  tool->logical_depth    = 0;
  tool->call_count       = 0;
  tool->seq_counter      = 0;
  tool->parameter_bytes  = 0;
  tool->capture_full     = false;
  tool->clear_pending    = false;
  tool->ui.page_idx      = 0;
  tool->ui.selected_call = NULL;

  nk_grid_state_reset(&tool->ui.parameter_grid);

  allocator_reset(tool->ui.page_alloc);

  arena_t *perm_arena = (arena_t *)tool->perm.data;
  arena_set_used(perm_arena, tool->perm_size);
}

static void
trace_clear(trace_tool_t *tool)
{
  if (tool->frame_top || tool->dropped_frame_depth > 0) {
    tool->clear_pending = true;
    return;
  }

  trace_clear_now(tool);
}

typedef enum detail_tree_row_view_e {
  DETAIL_TREE_ROW_TEXT,
  DETAIL_TREE_ROW_CLOSED,
  DETAIL_TREE_ROW_OPEN,
} detail_tree_row_view_t;

typedef struct ui_detail_row_s ui_detail_row_t;
struct ui_detail_row_s {
  ui_text_cell_t *parts;
  int             count;
  bool            has_children;
  bool            selected;
  int             depth;
  str_t           copy_text;
  str_t           tooltip;
};

static str_t
detail_row_push_line(allocator_t alloc, ui_detail_row_t row)
{
  str_list_t list = {0};
  for (int i = 0; i < row.count; ++i) {
    if (!str_is_empty(row.parts[i].text.str)) {
      str_list_push_str(alloc, &list, row.parts[i].text.str);
    }
  }
  return str_list_join(alloc, list, STR_NULL, STR_LIT("  "), STR_NULL);
}

static void
detail_copy_text(struct nk_context *ctx, str_t text)
{
  if (!ctx || str_is_empty(text) || !ctx->clip.copy) {
    return;
  }
  ctx->clip.copy(ctx->clip.userdata, (const char *)text.data, (int)text.len);
}

static bool
ui_detail_row(trace_tool_t *tool, struct nk_grid_state *grid_state, ui_detail_row_t row, bool *maximized, bool *pressed)
{
  struct nk_grid_column  columns[NK_GRID_MAX_COLUMNS] = {0};
  struct nk_grid_options grid_options = {0};
  struct nk_context     *ctx;
  struct nk_style       *style;
  struct nk_panel       *layout;
  struct nk_grid         grid;
  struct nk_rect         row_bounds = {0};
  float                  indent_w;
  float                  symbol_w;
  float                  gap_w;
  bool                   expanded;
  detail_tree_row_view_t view;
  int i;

  ASSERT(tool != NULL);
  ASSERT(tool->ctx != NULL);
  ASSERT(grid_state != NULL);
  ASSERT(row.parts != NULL);
  ASSERT(row.count > 0 && row.count + 1 <= NK_GRID_MAX_COLUMNS);
  if (row.has_children) {
    ASSERT(maximized != NULL);
  }

  if (pressed) {
    *pressed = false;
  }

  ctx = tool->ctx;
  if (!ctx->current || !ctx->current->layout) {
    return false;
  }

  style     = &ctx->style;
  layout    = ctx->current->layout;
  gap_w     = ui_text_width(ctx, STR_LIT(" "));
  indent_w  = style->tab.indent;
  symbol_w  = NK_MAX(style->font_size, 12.0f);
  row.depth = NK_MAX(row.depth, 0);

  if (indent_w <= 0.0f) {
    indent_w = ui_text_width(ctx, STR_LIT("  "));
  }

  if (indent_w <= 0.0f) {
    indent_w = 12.0f;
  }

  columns[0].sizing = NK_GRID_COLUMN_FIXED;
  columns[0].width  = style->tab.padding.x + (float)row.depth * indent_w + symbol_w + gap_w;
  for (i = 0; i < row.count; ++i) {
    columns[i + 1].sizing = NK_GRID_COLUMN_CONTENT;
  }

  grid_options.row_height = style->font_size + 2.0f * style->tab.padding.y;
  grid_options.column_gap = gap_w;
  nk_grid_begin(ctx, &grid, grid_state, columns, row.count + 1, &grid_options);

  expanded = row.has_children ? *maximized : false;
  view     = row.has_children ? (*maximized ? DETAIL_TREE_ROW_OPEN : DETAIL_TREE_ROW_CLOSED) : DETAIL_TREE_ROW_TEXT;

  nk_layout_set_min_row_height(ctx, grid_options.row_height);
  if (nk_grid_row_begin(&grid)) {
    struct nk_rect               bounds;
    enum nk_widget_layout_states layout_state;

    nk_grid_push_row(&grid);
    layout_state = nk_widget(&bounds, ctx);
    if (layout_state != NK_WIDGET_INVALID) {
      struct nk_input          *in        = NULL;
      nk_flags                  row_state = 0;
      struct nk_command_buffer *out       = nk_window_get_canvas(ctx);
      struct nk_color           bg        = row.has_children ? DETAIL_C_ROW_COLLAPSIBLE_BG : UI_C_TRANSPARENT;
      struct nk_rect            sym;

      if (row.selected) {
        bg = DETAIL_C_ROW_COLLAPSIBLE_ACTIVE;
      }

      row_bounds   = bounds;
      row_bounds.w = grid.offsets[row.count] + grid.widths[row.count];

      if (layout_state != NK_WIDGET_ROM && layout_state != NK_WIDGET_DISABLED &&
          !(layout->flags & NK_WINDOW_ROM) && !(layout->flags & NK_WINDOW_NO_INPUT) &&
          ui_nk_current_panel_accepts_input(ctx)) {
        in = &ctx->input;
      }

      if (in && (row.has_children || pressed)) {
        if (nk_button_behavior(&row_state, row_bounds, in, NK_BUTTON_DEFAULT)) {
          if (pressed) {
            *pressed = true;
          }

          if (row.has_children) {
            *maximized = !*maximized;
            expanded   = *maximized;
            view       = *maximized ? DETAIL_TREE_ROW_OPEN : DETAIL_TREE_ROW_CLOSED;
          }
        }
        ctx->last_widget_state = row_state;
      }

      if ((row.has_children || pressed) && row_state & NK_WIDGET_STATE_HOVER) {
        bg = DETAIL_C_ROW_COLLAPSIBLE_HOVER;
      }

      if ((row.has_children || pressed) && row_state & NK_WIDGET_STATE_ACTIVE) {
        bg = DETAIL_C_ROW_COLLAPSIBLE_ACTIVE;
      }

      if (bg.a > 0) {
        nk_fill_rect(out, row_bounds, style->selectable.rounding, bg);
      }

      sym = nk_rect(bounds.x + style->tab.padding.x + (float)row.depth * indent_w,
                    bounds.y + (bounds.h - symbol_w) * 0.5f, symbol_w, symbol_w);
      if (view != DETAIL_TREE_ROW_TEXT) {
        enum nk_symbol_type           symbol;
        const struct nk_style_button *button;
        nk_flags                      draw_state = 0;

        if (view == DETAIL_TREE_ROW_OPEN) {
          symbol = style->tab.sym_maximize;
          button = &style->tab.node_maximize_button;
        } else {
          symbol = style->tab.sym_minimize;
          button = &style->tab.node_minimize_button;
        }
        nk_do_button_symbol(&draw_state, out, sym, symbol, NK_BUTTON_DEFAULT, button, NULL, style->font);
      }

    }
  }
  for (i = 0; i < row.count; ++i) {
    struct nk_text_options options = {
      .alignment = row.parts[i].align,
      .flags     = NK_TEXT_OPTION_SELECTABLE,
      .color     = row.parts[i].fg,
    };
    ui_grid_str(&grid, i + 1, row.parts[i].text.str, &options);
  }

  if (!str_is_empty(row.tooltip) && nk_widget_is_hovered(ctx)) {
    nk_tooltip_text(ctx, (const char *)row.tooltip.data, (int)row.tooltip.len);
  }

  nk_grid_row_end(&grid);
  nk_grid_end(&grid);
  nk_layout_reset_min_row_height(ctx);

  if (nk_contextual_begin(ctx, NK_WINDOW_BORDER, nk_vec2(190.0f, 92.0f), row_bounds)) {
    if (!str_is_empty(row.copy_text)) {
      nk_layout_row_dynamic(ctx, 20.0f, 1);
      if (nk_contextual_item_label(ctx, "Copy value", NK_TEXT_LEFT)) {
        detail_copy_text(ctx, row.copy_text);
      }
    }

    nk_layout_row_dynamic(ctx, 20.0f, 1);
    if (nk_contextual_item_label(ctx, "Copy row", NK_TEXT_LEFT)) {
      temp_t tmp = temp_begin();
      {
        str_t line = detail_row_push_line(tmp.alloc, row);
        detail_copy_text(ctx, line);
      }
      temp_end(tmp);
    }

    nk_contextual_end(ctx);
  }
  return expanded;
}

static inline int
u32_count_digits(uint32_t v)
{
  int count = 1;
  while (v >= 10) {
    v     /= 10;
    count += 1;
  }
  return count;
}

static ui_text_span_t
trace_call_hook_kind_text(trace_tool_t *tool, trace_call_t *call)
{
  ASSERT(call != NULL);

  bool has_pe     = (call->source_flags & FLAG(TRACE_HOOK_PROCESS_EVENT));
  bool has_invoke = (call->source_flags & FLAG(TRACE_HOOK_INVOKE));

  if (has_pe && has_invoke) {
    return tool->ui.kind_pe_and_invoke;
  } else if (has_pe) {
    return tool->ui.kind_pe;
  } else if (has_invoke) {
    return tool->ui.kind_invoke;
  }
  return ui_text_span_make(tool->ctx, STR_NULL);
}

static str_t
trace_timestamp_push(allocator_t alloc, uint64_t time_us)
{
  uint64_t total_ms = (time_us / 1000);
  uint64_t millis   = (total_ms % 1000);
  uint64_t seconds  = (total_ms / 1000) % 60;
  uint64_t minutes  = (total_ms / (60 * 1000)) % 60;
  uint64_t hours    = (total_ms / (60 * 60 * 1000));

  return str_fmt(alloc, "%02llu:%02llu:%02llu.%03llu", hours, minutes, seconds, millis);
}

static void
draw_detail_call(trace_tool_t *tool, trace_call_t *call, int depth)
{
  ASSERT(tool != NULL);
  ASSERT(call != NULL);

  uint64_t capture_start_us = (tool->first_call) ? tool->first_call->start_us : 0ULL;

  bool        maximized = false;
  temp_t tmp       = temp_begin();
  {
    ui_text_span_t seq_text      = ui_text_span_make(tool->ctx, str_fmt(tmp.alloc, "%u", call->seq));
    ui_text_span_t duration_text = ui_text_span_make(tool->ctx, str_fmt(tmp.alloc, "%llu", call->end_us - call->start_us));
    ui_text_span_t time_text     = ui_text_span_make(tool->ctx, trace_timestamp_push(tmp.alloc, call->start_us - capture_start_us));
    ui_text_span_t depth_text    = ui_text_span_make(tool->ctx, str_fmt(tmp.alloc, "%u", call->depth));
    ui_text_span_t kind_text     = trace_call_hook_kind_text(tool, call);

    trace_call_cache_names(tool, call);

    ui_text_cell_t parts[] = {
      UI_TEXT_CELL(seq_text, UI_C_TEXT),
      UI_TEXT_CELL(time_text, UI_C_TEXT_MUTED),
      UI_TEXT_CELL(duration_text, UI_C_TEXT_MUTED),
      UI_TEXT_CELL(depth_text, UI_C_TEXT_MUTED),
      UI_TEXT_CELL(kind_text, UI_C_TEXT),
      UI_TEXT_CELL(call->class_name, uobject_kind_color(call->self_kind)),
      UI_TEXT_CELL(call->self_name, UI_C_TEXT),
      UI_TEXT_CELL(call->func_name, uobject_kind_color(UOBJECT_KIND_FUNC)),
    };

    ui_detail_row_t row = {
      .parts        = parts,
      .count        = COUNTOF(parts),
      .depth        = depth,
      .has_children = (call->first_child != NULL),
      .selected     = tool->ui.selected_call == call,
      .copy_text    = STR_NULL,
    };

    bool pressed = false;
    maximized = ui_detail_row(tool, &tool->ui.call_grid, row, row.has_children ? &call->maximized : NULL, &pressed);
    if (pressed) {
      tool->ui.selected_call = call;
    }
  }
  temp_end(tmp);

  if (maximized) {
    for (trace_call_t *child = call->first_child; child; child = child->next_sibling) {
      draw_detail_call(tool, child, depth + 1);
    }
  }
}

static void
trace_draw_parameter_snapshot(trace_tool_t *tool, unreal_prop_snapshot_t *snapshot, int depth)
{
  temp_t tmp = temp_begin();
  {
    str_t value = snapshot->value;
    if (snapshot->truncated) {
      value = str_fmt(tmp.alloc, "%.*s%s", STR_ARG(value), str_is_empty(value) ? "truncated" : " [truncated]");
    }

    struct nk_color value_color = UI_C_PROP_VALUE_TEXT;
    if (!str_is_empty(snapshot->tooltip)) {
      value_color = UI_C_PROP_LINK_TEXT;
    }

    ui_text_cell_t parts[] = {
      UI_TEXT_CELL(ui_text_span_make(tool->ctx, snapshot->type), UI_C_PROP_TYPE_TEXT),
      UI_TEXT_CELL(ui_text_span_make(tool->ctx, snapshot->name), UI_C_TEXT),
      UI_TEXT_CELL(ui_text_span_make(tool->ctx, value),          value_color),
    };

    ui_detail_row_t row = {
      .parts        = parts,
      .count        = COUNTOF(parts),
      .has_children = snapshot->first_child != NULL,
      .selected     = false,
      .depth        = depth,
      .copy_text    = snapshot->value,
      .tooltip      = snapshot->tooltip,
    };

    bool expanded = ui_detail_row(tool, &tool->ui.parameter_grid, row, row.has_children ? &snapshot->expanded : NULL, NULL);
    if (expanded) {
      for (unreal_prop_snapshot_t *child = snapshot->first_child; child; child = child->next) {
        trace_draw_parameter_snapshot(tool, child, depth + 1);
      }
    }
  }
  temp_end(tmp);
}

static void
trace_draw_parameter_list(trace_tool_t *tool, const char *label, unreal_prop_snapshot_t *first)
{
  if (!first) {
    return;
  }

  nk_layout_row_dynamic(tool->ctx, 20.0f, 1);
  nk_label(tool->ctx, label, NK_TEXT_LEFT);

  for (unreal_prop_snapshot_t *snapshot = first; snapshot; snapshot = snapshot->next) {
    trace_draw_parameter_snapshot(tool, snapshot, 0);
  }
}

static void
trace_draw_parameter_panel(trace_tool_t *tool)
{
  struct nk_context *ctx  = tool->ctx;
  trace_call_t      *call = tool->ui.selected_call;

  if (!call) {
    nk_layout_row_dynamic(ctx, 24.0f, 1);
    nk_label_colored(ctx, "Select a call to inspect its parameters", NK_TEXT_CENTERED, UI_C_TEXT_MUTED);
    return;
  }

  nk_layout_row_dynamic(ctx, 22.0f, 1);
  nk_labelf(ctx, NK_TEXT_LEFT, "PARAMETERS - CALL #%u", call->seq);

  if (call->parameter_state == TRACE_PARAMETERS_INVOKE_UNAVAILABLE) {
    nk_layout_row_dynamic(ctx, 24.0f, 1);
    nk_label_colored(ctx, "Parameters unavailable for Invoke-only calls", NK_TEXT_CENTERED, UI_C_TEXT_MUTED);
    return;
  }

  if (call->parameter_state == TRACE_PARAMETERS_INVALID) {
    nk_layout_row_dynamic(ctx, 24.0f, 1);
    nk_label_colored(ctx, "Parameters unavailable because the reflected layout is invalid", NK_TEXT_CENTERED, UI_C_RED);
    return;
  }

  if (call->parameter_state == TRACE_PARAMETERS_MEMORY_LIMIT) {
    nk_layout_row_dynamic(ctx, 24.0f, 1);
    nk_label_colored(ctx, "Parameters unavailable because the snapshot memory limit was reached", NK_TEXT_CENTERED, UI_C_ORANGE);
    return;
  }

  if (call->parameter_state != TRACE_PARAMETERS_AVAILABLE) {
    nk_layout_row_dynamic(ctx, 24.0f, 1);
    nk_label_colored(ctx, "Parameters unavailable", NK_TEXT_CENTERED, UI_C_TEXT_MUTED);
    return;
  }

  bool has_parameters = call->first_input || call->first_output || call->first_return;
  if (!has_parameters) {
    nk_layout_row_dynamic(ctx, 24.0f, 1);
    nk_label_colored(ctx, "No parameters", NK_TEXT_CENTERED, UI_C_TEXT_MUTED);
    return;
  }

  ui_text_cell_t header_parts[] = {
    UI_TEXT_CELL(ui_text_span_make(ctx, STR_LIT("TYPE")), UI_C_TEXT),
    UI_TEXT_CELL(ui_text_span_make(ctx, STR_LIT("NAME")), UI_C_TEXT),
    UI_TEXT_CELL(ui_text_span_make(ctx, STR_LIT("VALUE")), UI_C_TEXT),
  };

  ui_detail_row_t header = {
    .parts        = header_parts,
    .count        = COUNTOF(header_parts),
    .has_children = false,
    .selected     = false,
    .depth        = 0,
    .copy_text    = STR_NULL,
  };
  ui_detail_row(tool, &tool->ui.parameter_grid, header, NULL, NULL);

  trace_draw_parameter_list(tool, "INPUTS", call->first_input);
  trace_draw_parameter_list(tool, "OUTPUTS", call->first_output);
  trace_draw_parameter_list(tool, "RETURN", call->first_return);

  if (call->parameters_truncated) {
    nk_layout_row_dynamic(ctx, 22.0f, 1);
    nk_label_colored(ctx, "Some parameter values were truncated by capture limits", NK_TEXT_LEFT, UI_C_ORANGE);
  }
}

static uint32_t
trace_page_count(uint32_t item_count, uint32_t page_size)
{
  if (page_size == 0) {
    return 1;
  }
  return MAX_VAL(1u, (item_count + page_size - 1u) / page_size);
}

static bool
trace_checkbox_label(struct nk_context *ctx, const char *label, bool *v)
{
  nk_bool value   = *v ? nk_true : nk_false;
  bool    changed = nk_checkbox_label(ctx, label, &value) != 0;
  if (changed) {
    *v = value != nk_false;
  }
  return changed;
}

static void
trace_filter_dialog_open(trace_tool_t *tool, unsigned int vw, unsigned int vh)
{
  if (!tool) {
    return;
  }

  float w = 620.0f;
  float h = 420.0f;
  float x = ((float)vw - w) * 0.5f;
  float y = ((float)vh - h) * 0.5f;

  tool->ui.filter_dialog_is_open = true;
  tool->ui.filter_dialog_bounds  = nk_rect(NK_MAX(x, 0.0f), NK_MAX(y, 0.0f), w, h);
}

static void
trace_filter_dialog_close(trace_tool_t *tool)
{
  if (tool) {
    tool->ui.filter_dialog_is_open = false;
  }
}

static void
trace_filter_tooltip(struct nk_context *ctx, char *text, uint32_t len)
{
  if (!ctx || !nk_widget_is_hovered(ctx)) {
    return;
  }

  if (text && len > 0) {
    nk_tooltip_text(ctx, text, (int)len);
  }
}

static void
trace_draw_filter_dialog(trace_tool_t *tool, struct nk_context *ctx)
{
  if (!tool || !ctx || !tool->ui.filter_dialog_is_open) {
    return;
  }

  const char *name  = "ufunction_tracer.capture_filter";
  const char *title = "Filter rules for capturing";
  nk_flags    flags = NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE | NK_WINDOW_TITLE | NK_WINDOW_CLOSABLE | NK_WINDOW_NO_SCROLLBAR;

  if (nk_begin_titled(ctx, name, title, tool->ui.filter_dialog_bounds, flags)) {
    tool->ui.filter_dialog_bounds = nk_window_get_bounds(ctx);

    struct nk_rect content = nk_window_get_content_region(ctx);
    float          edit_h  = content.h - 2.0f * ctx->style.window.padding.y;

    nk_layout_row_dynamic(ctx, edit_h, 1);
    {
      int len = (int)tool->ui.capture_filter_input_len;
      nk_edit_string(ctx, NK_EDIT_BOX, tool->ui.capture_filter_input, &len, TRACE_FILTER_TEXT_CAP, nk_filter_default);
      tool->ui.capture_filter_input_len = (uint32_t)len;

      str_t before = str_make(tool->capture_filter.rule_input, tool->capture_filter.rule_input_len);
      str_t after  = str_make(tool->ui.capture_filter_input, tool->ui.capture_filter_input_len);

      if (!str_equal(before, after, 0)) {
        trace_rebuild_capture_rules(tool);
      }
    }
  }
  nk_end(ctx);

  if (nk_window_is_closed(ctx, name)) {
    trace_filter_dialog_close(tool);
  }
}

static void
trace_save_parameter_snapshot(FILE *file, unreal_prop_snapshot_t *snapshot, const char *role, int depth)
{
  fprintf(file,
          "    %-6s %*s%.*s %.*s = %.*s%s\n",
          role,
          depth * 2,
          "",
          STR_ARG(snapshot->type),
          STR_ARG(snapshot->name),
          STR_ARG(snapshot->value),
          snapshot->truncated ? " [truncated]" : "");

  for (unreal_prop_snapshot_t *child = snapshot->first_child; child; child = child->next) {
    trace_save_parameter_snapshot(file, child, "", depth + 1);
  }
}

static void
trace_save_parameter_list(FILE *file, unreal_prop_snapshot_t *first, const char *role)
{
  for (unreal_prop_snapshot_t *snapshot = first; snapshot; snapshot = snapshot->next) {
    trace_save_parameter_snapshot(file, snapshot, role, 0);
  }
}

static void
trace_save_parameters(FILE *file, trace_call_t *call)
{
  if (call->parameter_state == TRACE_PARAMETERS_INVOKE_UNAVAILABLE) {
    fprintf(file, "    parameters unavailable for Invoke-only calls\n");
  } else if (call->parameter_state == TRACE_PARAMETERS_INVALID) {
    fprintf(file, "    parameters unavailable because the reflected layout is invalid\n");
  } else if (call->parameter_state == TRACE_PARAMETERS_MEMORY_LIMIT) {
    fprintf(file, "    parameters unavailable because the snapshot memory limit was reached\n");
  } else if (call->parameter_state == TRACE_PARAMETERS_AVAILABLE) {
    trace_save_parameter_list(file, call->first_input, "input");
    trace_save_parameter_list(file, call->first_output, "output");
    trace_save_parameter_list(file, call->first_return, "return");
  }
}

static void
trace_save(trace_tool_t *tool)
{
  temp_t tmp = temp_begin();
  {
    str_t save_path = str_make(tool->ui.save_path, tool->ui.save_path_len);
    dir_create_recursive(path_dir(save_path));

    FILE *file = fopen(str_to_cstr(tmp.alloc, save_path), "wb");
    if (file) {
      int max_seq   = 0;
      int max_depth = 0;

      uint64_t first_start_us = (tool->first_call) ? tool->first_call->start_us : 0ULL;
      uint32_t first_depth    = (tool->first_call) ? tool->first_call->depth : 0;

      int max_cls_name_len = (int)STR_LIT(TRACE_CALL_COL_CLASS).len;
      int max_obj_name_len = (int)STR_LIT(TRACE_CALL_COL_OBJECT).len;

      for (trace_call_t *call = tool->first_call; call; call = call->next) {
        max_seq   = MAX_VAL(max_seq, (int)call->seq);
        max_depth = MAX_VAL(max_depth, (int)call->depth);

        max_cls_name_len = MAX_VAL(max_cls_name_len, (int)unreal_fname_utf8_len(call->class_fname));
        max_obj_name_len = MAX_VAL(max_obj_name_len, (int)unreal_fname_utf8_len(call->self_fname));
      }

      int max_seq_len         = MAX_VAL(u32_count_digits(max_seq), (int)STR_LIT(TRACE_CALL_COL_SEQ).len);
      int max_depth_len       = MAX_VAL(u32_count_digits(max_depth), (int)STR_LIT(TRACE_CALL_COL_DEPTH).len);
      int max_duration_us_len = MAX_VAL(12, (int)STR_LIT(TRACE_CALL_COL_DURATION).len);
      int max_time_len        = MAX_VAL(12, (int)STR_LIT(TRACE_CALL_COL_TIME).len);
      int max_kind_len        = (int)STR_LIT(TRACE_CALL_COL_KIND).len;

      str_t indent = str_fill_byte(tmp.alloc, 2 * first_depth, ' ');

      fprintf(file, "%-*s  %-*s  %-*s  %-*s  %-*s  %.*s%-*s  %-*s  %s\n",
              max_seq_len,         TRACE_CALL_COL_SEQ,
              max_time_len,        TRACE_CALL_COL_TIME,
              max_duration_us_len, TRACE_CALL_COL_DURATION,
              max_depth_len,       TRACE_CALL_COL_DEPTH,
              max_kind_len,        TRACE_CALL_COL_KIND,
              STR_ARG(indent),
              max_cls_name_len,    TRACE_CALL_COL_CLASS,
              max_obj_name_len,    TRACE_CALL_COL_OBJECT,
              TRACE_CALL_COL_FUNCTION);

      for (trace_call_t *call = tool->first_call; call; call = call->next) {
        temp_t tmp2 = temp_begin_conflict(tmp.alloc);
        {
          uint64_t duration_us = 0;
          if (call->end_us >= call->start_us) {
            duration_us = call->end_us - call->start_us;
          }

          str_t indent = str_fill_byte(tmp.alloc, 2 * call->depth, ' ');

          str_t time_str   = trace_timestamp_push(tmp.alloc, call->start_us - first_start_us);
          str_t class_name = unreal_fname_to_str(call->class_fname, tmp.alloc);
          str_t self_name  = unreal_fname_to_str(call->self_fname, tmp.alloc);
          str_t func_name  = unreal_fname_to_str(call->func_fname, tmp.alloc);

          fprintf(file, "%*u  %-*.*s  %*llu  %*u  %-*.*s  %.*s%-*.*s  %-*.*s  %.*s\n",
                  max_seq_len,         call->seq,
                  max_time_len,        STR_ARG(time_str),
                  max_duration_us_len, duration_us,
                  max_depth_len,       call->depth,
                  max_kind_len,        STR_ARG(trace_call_hook_kind_text(tool, call).str),
                  STR_ARG(indent),
                  max_cls_name_len,    STR_ARG(class_name),
                  max_obj_name_len,    STR_ARG(self_name),
                  STR_ARG(func_name));

          trace_save_parameters(file, call);
        }
        temp_end(tmp2);
      }
      fclose(file);
    }
  }
  temp_end(tmp);
}

static void
trace_draw_window(trace_tool_t *tool, unsigned int vw, unsigned int vh)
{
  static struct nk_rect last_window_bounds = {0};
  struct nk_context *ctx  = tool->ctx;
  const char        *name = "ufunction_tracer";

  if (tool->ui.closed) {
    trace_filter_dialog_close(tool);
    if (!nk_window_is_hidden(ctx, name)) {
      nk_window_show(ctx, name, NK_HIDDEN);
    }
    return;
  }

  nk_window_set_maximize_bounds(ctx, nk_rect(0.0f, 0.0f, (float)vw, (float)vh));

  nk_flags flags =
    NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE | NK_WINDOW_TITLE | NK_WINDOW_CLOSABLE | NK_WINDOW_MINIMIZABLE | NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_MAXIMIZABLE | NK_WINDOW_CLOSE_BUTTON_HIDES;

  char title[256];
  stbsp_snprintf(title, sizeof(title), "UFunction Tracer - %s - %u calls", tool->capturing ? "capturing" : "stopped", tool->call_count);

  const float min_w = 900.0f;
  const float min_h = 650.0f;

  if (last_window_bounds.x == 0 && last_window_bounds.y == 0 && last_window_bounds.w == 0 && last_window_bounds.h == 0) {
    last_window_bounds = (struct nk_rect){
      .x = 130.0f,
      .y = 90.0f,
      .w = min_w,
      .h = min_h
    };
  }

  if (nk_begin_titled(ctx, name, title, last_window_bounds, flags)) {
    last_window_bounds = nk_window_get_bounds(ctx);
    nk_layout_row_begin(ctx, NK_DYNAMIC, 24.0f, 5);
    {
      nk_layout_row_push(ctx, 0.2f);
      if (ui_button_str(ctx, tool->capturing ? STR_LIT("Stop capture") : STR_LIT("Start capture"))) {
        if (!tool->capturing) {
          trace_rebuild_capture_rules(tool);
        }
        tool->capturing = !tool->capturing;
      }

      nk_layout_row_push(ctx, 0.2f);
      if (ui_button_str(ctx, STR_LIT("Clear calls"))) {
        trace_clear(tool);
      }

      nk_layout_row_push(ctx, 0.2f);
      nk_label(ctx, "Output file:", NK_TEXT_RIGHT);

      nk_layout_row_push(ctx, 0.2f);
      {
        int len = (int)tool->ui.save_path_len;
        nk_edit_string(ctx, NK_EDIT_FIELD, tool->ui.save_path, &len, TRACE_SAVE_PATH_MAX, nk_filter_default);
        tool->ui.save_path_len = len;
      }

      nk_layout_row_push(ctx, 0.2f);
      if (ui_button_str(ctx, STR_LIT("Save trace"))) {
        trace_save(tool);
      }
    }
    nk_layout_row_end(ctx);

    if (nk_tree_push(ctx, NK_TREE_TAB, "Capture filters", NK_MINIMIZED)) {
      nk_layout_row_dynamic(ctx, 24.0f, 1);
      {
        trace_filter_tooltip(ctx, tool->capture_filter.preview, tool->capture_filter.preview_len);
        if (ui_button_str(ctx, STR_LIT("Edit filters"))) {
          trace_filter_dialog_open(tool, vw, vh);
        }
      }

      nk_layout_row_begin(ctx, NK_DYNAMIC, 24.0f, 4);
      {
        nk_layout_row_push(ctx, 0.25f);
        trace_checkbox_label(ctx, "Capture nested calls", &tool->ui.capture_nested_calls);
        if (nk_widget_is_hovered(ctx)) {
          nk_tooltip(ctx, "Also capture calls made by a captured call before it returns");
        }

        nk_layout_row_push(ctx, 0.25f);
        trace_checkbox_label(ctx, "Ignore case", &tool->ui.ignore_case);

        nk_layout_row_push(ctx, 0.25f);
        trace_checkbox_label(ctx, "Exact match", &tool->ui.exact_match);

        nk_layout_row_push(ctx, 0.25f);
        nk_spacer(ctx);
      }
      nk_layout_row_end(ctx);

      nk_tree_pop(ctx);
    }

    uint32_t call_root_count = trace_call_root_count(tool);
    uint32_t page_size       = (uint32_t)MAX_VAL(1, mod_manager_cfg_get_int(&globals.mod_manager, tool->cfg.page_size_h));
    uint32_t page_count      = trace_page_count(call_root_count, page_size);
    if (tool->ui.page_idx >= page_count) {
      tool->ui.page_idx = page_count - 1;
    }

    if (page_count > 1) {
      nk_layout_row_begin(ctx, NK_DYNAMIC, 22.0f, 3);
      {
        nk_layout_row_push(ctx, 0.20f);
        if (ui_button_str(ctx, STR_LIT("<")) && tool->ui.page_idx > 0) {
          tool->ui.page_idx -= 1;
        }

        nk_layout_row_push(ctx, 0.60f);
        nk_labelf(ctx, NK_TEXT_CENTERED, "Page %u / %u", tool->ui.page_idx + 1, page_count);

        nk_layout_row_push(ctx, 0.20f);
        if (ui_button_str(ctx, STR_LIT(">")) && tool->ui.page_idx + 1 < page_count) {
          tool->ui.page_idx += 1;
        }
      }
      nk_layout_row_end(ctx);
    }

    float gap_y          = ctx->style.window.spacing.y;
    float splitter_h     = 8.0f;
    float split_area_h   = nk_layout_get_remaining_height(ctx);
    float panel_area_h   = split_area_h - splitter_h - 2.0f * gap_y;
    float min_calls_h    = 140.0f;
    float min_params_h   = 120.0f;
    float results_h      = 0.0f;
    float parameters_h   = 0.0f;

    panel_area_h = NK_MAX(panel_area_h, min_calls_h + min_params_h);
    results_h    = panel_area_h * tool->ui.parameter_splitter.ratio;
    results_h    = NK_CLAMP(min_calls_h, results_h, panel_area_h - min_params_h);
    parameters_h = panel_area_h - results_h;
    if (panel_area_h > 0.0f) {
      tool->ui.parameter_splitter.ratio = results_h / panel_area_h;
    }

    nk_layout_row_dynamic(ctx, results_h, 1);
    struct nk_rect split_track = nk_widget_bounds(ctx);
    split_track.h              = panel_area_h;

    if (nk_group_begin(ctx, "ufunction_trace_calls", NK_WINDOW_BORDER)) {
      if (call_root_count > 0) {
        uint32_t first_idx = tool->ui.page_idx * page_size;
        uint32_t last_idx  = MIN_VAL(first_idx + page_size, call_root_count);

        trace_call_t *first_call = trace_call_root_at(tool, first_idx);
        trace_call_t *last_call  = trace_call_root_at(tool, last_idx);

        ui_text_cell_t header_parts[] = {
          UI_TEXT_CELL(tool->ui.seq,        UI_C_TEXT),
          UI_TEXT_CELL(tool->ui.time,       UI_C_TEXT),
          UI_TEXT_CELL(tool->ui.duration,   UI_C_TEXT),
          UI_TEXT_CELL(tool->ui.depth,      UI_C_TEXT),
          UI_TEXT_CELL(tool->ui.kind,       UI_C_TEXT),
          UI_TEXT_CELL(tool->ui.class_name, UI_C_TEXT),
          UI_TEXT_CELL(tool->ui.self_name,  UI_C_TEXT),
          UI_TEXT_CELL(tool->ui.func_name,  UI_C_TEXT),
        };

        ui_detail_row_t row = {
          .parts        = header_parts,
          .count        = COUNTOF(header_parts),
          .depth        = 0,
          .has_children = false,
          .selected     = false,
          .copy_text    = STR_NULL,
        };
        ui_detail_row(tool, &tool->ui.call_grid, row, NULL, NULL);

        for (trace_call_t *call = first_call; call != NULL && call != last_call; call = call->next_sibling) {
          draw_detail_call(tool, call, 0);
        }
      }
      nk_group_end(ctx);
    }

    nk_layout_row_dynamic(ctx, splitter_h, 1);
    ui_nk_splitter_opts_t split_opts = {
      .axis           = UI_NK_AXIS_Y,
      .track          = split_track,
      .gap_before     = gap_y,
      .min_before     = min_calls_h,
      .min_after      = min_params_h,
      .line_thickness = 2.0f,
    };
    ui_splitter(ctx, &tool->ui.parameter_splitter, &split_opts);

    nk_layout_row_dynamic(ctx, parameters_h, 1);
    if (nk_group_begin(ctx, "ufunction_trace_parameters", NK_WINDOW_BORDER)) {
      trace_draw_parameter_panel(tool);
      nk_group_end(ctx);
    }
  }
  nk_end(ctx);

  if (nk_window_is_hidden(ctx, name)) {
    tool->ui.closed = true;
    trace_filter_dialog_close(tool);
  }

  trace_draw_filter_dialog(tool, ctx);
}

static bool MOD_CALL
trace_init(mod_handle_t h)
{
  trace_tool_t *tool = &g_trace_tool;
  mem_zero(tool, sizeof(*tool));

  arena_t *perm_arena = mod_get_perm_arena(&globals.mod_manager, h);

  tool->perm              = arena_allocator(perm_arena);
  tool->cfg.max_calls_h   = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_MAX_CALLS_ID));
  tool->cfg.open_window_h = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_OPEN_WINDOW_ID));
  tool->cfg.page_size_h   = mod_cfg_get_by_id(&globals.mod_manager, h, STR_LIT(CFG_PAGE_SIZE_ID));

  tool->max_call_count = (uint32_t)MAX_VAL(1, mod_manager_cfg_get_int(&globals.mod_manager, tool->cfg.max_calls_h));

  tool->ui.capture_filter_input     = ALLOCATOR_ALLOC_ARRAY_ZERO(tool->perm, char, TRACE_FILTER_TEXT_CAP);
  tool->ui.capture_filter_input_len = 0;
  tool->ui.save_path                = ALLOCATOR_ALLOC_ARRAY_ZERO(tool->perm, char, TRACE_SAVE_PATH_MAX);
  tool->ui.save_path_len            = 0;

  tool->capture_filter.rules       = ALLOCATOR_ALLOC_ARRAY_ZERO(tool->perm, trace_filter_rule_t, TRACE_FILTER_RULE_MAX);
  tool->capture_filter.rule_count  = 0;
  tool->capture_filter.rule_input  = ALLOCATOR_ALLOC_ARRAY_ZERO(tool->perm, char, TRACE_FILTER_TEXT_CAP);
  tool->capture_filter.preview     = ALLOCATOR_ALLOC_ARRAY_ZERO(tool->perm, char, TRACE_FILTER_TEXT_CAP);
  tool->capture_filter.preview_len = 0;

  if (!tool->ui.capture_filter_input || !tool->ui.save_path || !tool->capture_filter.rules || !tool->capture_filter.rule_input || !tool->capture_filter.preview) {
    LOG_ERROR("failed to allocate memory for internal structures");
    return false;
  }

  tool->ui.page_arena = arena_new_dynamic(64 * MB, 64 * KB);
  if (!tool->ui.page_arena.backing) {
    LOG_ERROR("failed to create arena");
    return false;
  }

  tool->ui.page_alloc = arena_allocator(&tool->ui.page_arena);

  tool->perm_size = arena_get_used(perm_arena);

  tool->ui.closed               = true;
  tool->ui.ignore_case          = true;
  tool->ui.exact_match          = false;
  tool->ui.capture_nested_calls = false;
  tool->ui.page_idx             = 0;

  tool->ui.parameter_splitter.ratio = 0.65f;

  tool->ui.seq                  = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_COL_SEQ));
  tool->ui.time                 = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_COL_TIME));
  tool->ui.duration             = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_COL_DURATION));
  tool->ui.depth                = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_COL_DEPTH));
  tool->ui.kind                 = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_COL_KIND));
  tool->ui.class_name           = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_COL_CLASS));
  tool->ui.self_name            = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_COL_OBJECT));
  tool->ui.func_name            = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_COL_FUNCTION));
  tool->ui.kind_pe              = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_HOOK_KIND_PE));
  tool->ui.kind_invoke          = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_HOOK_KIND_INVOKE));
  tool->ui.kind_pe_and_invoke   = ui_text_span_make(globals.ui_manager.ctx, STR_LIT(TRACE_CALL_HOOK_KIND_PE_AND_INVOKE));

  tool->ctx    = globals.ui_manager.ctx;
  tool->handle = h;
  tool->inited = true;

  tool->ui.save_path_len = (uint32_t)str_write_data(STR_LIT("trace.txt"), tool->ui.save_path, TRACE_SAVE_PATH_MAX);
  return true;
}

static void MOD_CALL
trace_deinit(mod_handle_t h)
{
  (void)h;

  trace_tool_t *tool       = &g_trace_tool;
  arena_t      *page_arena = (arena_t *)tool->ui.page_alloc.data;
  arena_destroy(page_arena);

  mem_zero(tool, sizeof(*tool));
}

static void MOD_CALL
trace_tick(mod_handle_t h, float delta)
{
  (void)h;
  (void)delta;

  trace_tool_t *tool = &g_trace_tool;
  if (!tool->inited) {
    return;
  }

  if (globals.ui_manager.inited && globals.ui_manager.ctx) {
    tool->ctx = globals.ui_manager.ctx;
    trace_draw_window(tool, globals.ui_manager.vw, globals.ui_manager.vh);
  }
}

static bool MOD_CALL
trace_input(mod_handle_t h, input_event_t *ev)
{
  (void)h;

  trace_tool_t *tool = &g_trace_tool;
  if (!tool->inited) {
    return false;
  }

  keybind_t toggle = mod_manager_cfg_get_keybind(&globals.mod_manager, tool->cfg.open_window_h);
  if (keybind_activated_by_event(toggle, ev)) {
    if (keybind_is_pressed(toggle)) {
      tool->ui.closed = !tool->ui.closed;
    }
    return true;
  }

  return false;
}

static bool MOD_CALL
trace_process_event_pre(mod_handle_t h, uobject_t *self, ufunc_t *func, void *params)
{
  (void)h;

  trace_tool_t *tool = &g_trace_tool;
  if (!tool->inited) {
    return false;
  }

  trace_frame_t *frame = trace_frame_push(tool, TRACE_HOOK_PROCESS_EVENT, self, func);
  if (!frame) {
    return false;
  }

  frame->owns_logical_call = true;
  frame->call              = trace_logical_call_begin(tool, self, func, FLAG(TRACE_HOOK_PROCESS_EVENT));
  if (frame->call) {
    frame->call->parameter_state = TRACE_PARAMETERS_AVAILABLE;
    trace_parameters_capture(tool, frame->call, params, true);
    frame->call->start_us = time_now_us();
    frame->call->end_us   = frame->call->start_us;
  }

  return false;
}

static bool MOD_CALL
trace_ufunction_invoke_pre(mod_handle_t h, ufunc_t *func, uobject_t *self, fframe_t *stack, void *result)
{
  (void)h;
  (void)stack;
  (void)result;

  trace_tool_t *tool = &g_trace_tool;
  if (!tool->inited) {
    return false;
  }

  trace_frame_t *parent = tool->frame_top;
  trace_frame_t *frame  = trace_frame_push(tool, TRACE_HOOK_INVOKE, self, func);
  if (!frame) {
    return false;
  }

  bool merge = parent && parent->kind == TRACE_HOOK_PROCESS_EVENT && parent->self == self && parent->func == func && !parent->invoke_seen;
  if (merge) {
    parent->invoke_seen = true;

    frame->owns_logical_call = false;
    frame->call              = parent->call;

    if (frame->call) {
      frame->call->source_flags |= FLAG(TRACE_HOOK_INVOKE);
    }
  } else {
    frame->owns_logical_call = true;
    frame->call              = trace_logical_call_begin(tool, self, func, FLAG(TRACE_HOOK_INVOKE));
    if (frame->call) {
      frame->call->parameter_state = TRACE_PARAMETERS_INVOKE_UNAVAILABLE;
      frame->call->start_us        = time_now_us();
      frame->call->end_us          = frame->call->start_us;
    }
  }

  return false;
}

static void
trace_hook_post(trace_tool_t *tool, trace_hook_kind_t kind, uobject_t *self, ufunc_t *func, void *params, uint8_t consumed_source, bool consumed)
{
  if (tool->dropped_frame_depth > 0) {
    tool->dropped_frame_depth -= 1;

    if (tool->dropped_frame_depth == 0 && !tool->frame_top && tool->clear_pending) {
      trace_clear_now(tool);
    }

    return;
  }

  trace_frame_t *frame = trace_frame_pop(tool, kind, self, func);

  if (frame->owns_logical_call) {
    if (frame->call) {
      frame->call->end_us = time_now_us();

      if (kind == TRACE_HOOK_PROCESS_EVENT) {
        trace_parameters_capture(tool, frame->call, params, false);
      }
    }

    trace_logical_call_end(tool, frame->call);
  }

  if (frame->call && consumed) {
    frame->call->consumed_flags |= consumed_source;
  }

  trace_frame_release(tool, frame);

  if (!tool->frame_top && tool->clear_pending) {
    trace_clear_now(tool);
  }
}

static void MOD_CALL
trace_process_event_post(mod_handle_t h, uobject_t *self, ufunc_t *func, void *params, bool consumed)
{
  (void)h;

  trace_hook_post(&g_trace_tool, TRACE_HOOK_PROCESS_EVENT, self, func, params, FLAG(TRACE_HOOK_PROCESS_EVENT), consumed);
}

static void MOD_CALL
trace_ufunction_invoke_post(mod_handle_t h, ufunc_t *func, uobject_t *self, fframe_t *stack, void *result, bool consumed)
{
  (void)h;
  (void)stack;
  (void)result;

  trace_hook_post(&g_trace_tool, TRACE_HOOK_INVOKE, self, func, NULL, FLAG(TRACE_HOOK_INVOKE), consumed);
}

static void MOD_CALL
trace_draw_panel(mod_handle_t h, struct nk_context *ctx)
{
  (void)h;

  trace_tool_t *tool = &g_trace_tool;
  if (!tool->inited) {
    return;
  }

  static bool panel_maximized = true;
  if (ui_tree_state_push(ctx, NK_TREE_TAB, STR_LIT("Tool"), &panel_maximized)) {
    nk_layout_row_dynamic(ctx, 28.0f, 1);
    if (ui_button_str(ctx, tool->ui.closed ? STR_LIT("Open window") : STR_LIT("Close window"))) {
      tool->ui.closed = !tool->ui.closed;
    }
    nk_tree_pop(ctx);
  }
}

void
register_builtin_ufunction_tracer(mod_manager_t *manager)
{
  keybind_t open_window_toggle_bind = keybind_parse(STR_LIT("F3"), KEYBIND_NULL);

  mod_option_info_t options[] = {
    {
      .type        = MOD_OPTION_INT,
      .id          = STR_CLIT(CFG_MAX_CALLS_ID),
      .label       = STR_CLIT("Maximum captured calls"),
      .description = STR_CLIT("Maximum number of calls retained in memory"),
      .val =
        {
          .integer =
            {
              .min_val     = 256,
              .default_val = 64 * KB,
              .max_val     = 1 * MB,
              .step        = 256,
            },
        },
    },
    {
      .type        = MOD_OPTION_INT,
      .id          = STR_CLIT(CFG_PAGE_SIZE_ID),
      .label       = STR_CLIT("Lines per page"),
      .description = STR_CLIT("Maximum number of root trace calls per page"),
      .val =
        {
          .integer =
            {
              .min_val     = 10,
              .default_val = 250,
              .max_val     = 5000,
              .step        = 10,
            },
        },
    },
    {.type        = MOD_OPTION_KEYBIND,
     .id          = STR_CLIT(CFG_OPEN_WINDOW_ID),
     .label       = STR_CLIT("Window shortcut"),
     .description = STR_CLIT("Shortcut to open the UFunction Tracer window"),
     .val =
       {
         .keybind =
           {
             .default_val = open_window_toggle_bind,
           },
       }},
  };

  mod_manifest_t manifest = {
    .info =
      {
        .id          = STR_CLIT("ufunction-tracer"),
        .name        = STR_CLIT("UFunction Tracer"),
        .author      = STR_CLIT("akmubi"),
        .description = STR_CLIT("Records UFunction calls from UObject->ProcessEvent/UFunction->Invoke."),
        .kind        = MOD_KIND_TOOL,
        .version     = MAKE_MOD_VERSION(0, 1, 0),
      },
    .options      = options,
    .option_count = COUNTOF(options),
  };

  mod_dll_runtime_funcs_t funcs = {
    .init             = trace_init,
    .deinit           = trace_deinit,
    .tick             = trace_tick,
    .input            = trace_input,
    .pe_pre           = trace_process_event_pre,
    .pe_post          = trace_process_event_post,
    .func_invoke_pre  = trace_ufunction_invoke_pre,
    .func_invoke_post = trace_ufunction_invoke_post,
    .draw_panel       = trace_draw_panel,
  };

  mod_handle_t h = mod_register_builtin(manager, &manifest, funcs);
  if (h == MOD_HANDLE_INVALID) {
    CONSOLE_ERROR("failed to register builtin UFunction Tracer tool");
  }
}

