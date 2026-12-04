#ifndef UNREAL_H
#define UNREAL_H

#include "overdub/unreal.h"

MOD_EXTERN_C_BEGIN

typedef struct unreal_common_s unreal_common_t;
struct unreal_common_s {
  // core classes
  uclass_t  *core_object;          // Class /Script/CoreUObject.Object
  uclass_t  *core_class;           // Class /Script/CoreUObject.Class
  uclass_t  *core_scriptstruct;    // Class /Script/CoreUObject.ScriptStruct
  uclass_t  *core_func;            // Class /Script/CoreUObject.Function
  uclass_t  *core_enum;            // Class /Script/CoreUObject.Enum
  uclass_t  *core_package;         // Class /Script/CoreUObject.Package
  uclass_t  *actor;                // Class /Script/Engine.Actor
  uclass_t  *player_ctrl;          // Class /Script/Engine.PlayerController
  uclass_t  *local_player;         // Class /Script/Engine.LocalPlayer
  uclass_t  *pawn;                 // Class /Script/Engine.Pawn
  uclass_t  *hud;                  // Class /Script/Engine.HUD
  uclass_t  *world;                // Class /Script/Engine.World
  uclass_t  *game_instance;        // Class /Script/Engine.GameInstance
  uclass_t  *level;                // Class /Script/Engine.Level
  uclass_t  *actor_component;      // Class /Script/Engine.ActorComponent
  uclass_t  *widget;               // Class /Script/UMG.Widget
  uclass_t  *blueprint;            // Class /Script/Engine.Blueprint
  uclass_t  *data_asset;           // Class /Script/Engine.DataAsset
  uclass_t  *data_table;           // Class /Script/Engine.DataTable
  uobject_t *gameplay_statics_cdo; // GameplayStatics /Script/Engine.Default__GameplayStatics
  ufunc_t   *begin_spawn;          // Function /Script/Engine.GameplayStatics.BeginDeferredActorSpawnFromClass
  ufunc_t   *finish_spawn;         // Function /Script/Engine.GameplayStatics.FinishSpawningActor
  ufunc_t   *destroy_actor;        // Function /Script/Engine.Actor.K2_DestroyActor
  uclass_t  *kismet_sys_lib_cls;
  uobject_t *kismet_sys_lib_cdo;
  ufunc_t   *exec_console_cmd;
  uobject_t *transient_package;    // Package /Engine/Transient

  // fnames
  fname_t bool_prop;
  fname_t byte_prop;
  fname_t int8_prop;
  fname_t int16_prop;
  fname_t int_prop;
  fname_t int32_prop;
  fname_t int64_prop;
  fname_t uint16_prop;
  fname_t uint32_prop;
  fname_t uint64_prop;
  fname_t float_prop;
  fname_t double_prop;
  fname_t name_prop;
  fname_t str_prop;
  fname_t text_prop;
  fname_t obj_prop;
  fname_t class_prop;
  fname_t soft_obj_prop;
  fname_t soft_class_prop;
  fname_t weak_obj_prop;
  fname_t lazy_obj_prop;
  fname_t interface_prop;
  fname_t struct_prop;
  fname_t array_prop;
  fname_t set_prop;
  fname_t map_prop;
  fname_t enum_prop;
  fname_t delegate_prop;
  fname_t mcast_delegate_prop;
  fname_t mcast_inline_delegate_prop;
  fname_t mcast_sparse_delegate_prop;

  fname_t rotator;
  fname_t color;

  fname_t vector;
  fname_t vector_net_quantize;
  fname_t vector_net_quantize10;
  fname_t vector_net_quantize100;
  fname_t vector_net_quantize_normal;
  fname_t vector2d;
  fname_t vector4;

  fname_t linear_color;
  fname_t quat;
  fname_t transform;

  fname_t key;
  fname_t gameplay_tag;
  fname_t gameplay_tag_container;

  fname_t guid;
  fname_t int_point;
  fname_t int_vector;
};

void
unreal_common_collect(unreal_common_t *common);

typedef struct uobject_listener_s uobject_listener_t;
struct uobject_listener_s {
  fuobject_listener_vftable_t *vftable;
  fuobject_listener_vftable_t  vftable_backing;
  uobject_listener_kind_t      kind;
  bool                         occupied;
  uobject_on_notify_cb_t       on_notify;
  void                        *user;
};

void
uobject_listener_destroy_cb(fuobject_listener_t *self);
void
uobject_listener_on_notify_cb(fuobject_listener_t *self, const uobject_t *obj, int32_t idx);
void
uobject_listener_on_shutdown_cb(fuobject_listener_t *self);

void
unreal_register_uobject_listener(uobject_listener_kind_t kind, uobject_on_notify_cb_t notify_cb, void *user);
void
unreal_deregister_object_listener(uobject_listener_kind_t kind, uobject_on_notify_cb_t notify_cb, void *user);

void
unreal_uobject_listener_add(uobject_listener_t *listener);
void
unreal_uobject_listener_del(uobject_listener_t *listener);

bool
unreal_pak_is_standalone(str_t file_path);
void
unreal_pak_only_mount_push(void);
void
unreal_pak_only_mount_pop(void);
bool
unreal_is_pak_only_mount_active(void);

MOD_API bool
unreal_gameplay_tags_manager_add(fname_t tag_name);
MOD_API void
unreal_gameplay_tags_manager_broadcast_tree_changed(void);
MOD_API fgameplay_tag_t
unreal_gameplay_tags_manager_request_tag(fname_t tag_name);

MOD_EXTERN_C_END

#endif /* UNREAL_H */

