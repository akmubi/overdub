#ifndef COSTUMES_H
#define COSTUMES_H

#include "overdub/ini.h"
#include "overdub/unreal.h"

#include "config.h"
#include "hook_chain.h"
#include "skins.h"

#define COSTUME_MAX_SET_PARTS (16)
#define COSTUME_MAX_TABLES    (4)

typedef struct costume_def_s {
  str_t    id;
  str_t    name;
  str_t    based_on;                   /* the game item this one copies: its slot, icon and exclude, and its models from the mod's skins */
  str_t    meshes[COSTUME_MAX_TABLES]; /* one model for each costume table of the kind */
  str_t    icon;
  int      kind;
  int      price;
  bool     has_exclude;
  uint16_t exclude;
  str_t    parts[COSTUME_MAX_SET_PARTS];
  int      part_count;
} costume_def_t;

typedef struct costume_s {
  fname_t   tag;
  fname_t   product;
  fname_t   template_tag;
  uclass_t *cls;
  uint64_t  category;
  uint64_t  wear;
  uint64_t  part;
  bool      set;
} costume_t;

typedef int64_t (__fastcall *costume_write_pool_fn_t)(void **ctx, uint8_t kind, void *pool);
typedef bool    (__fastcall *costume_read_pool_fn_t) (void **ctx, uint8_t kind, void *pool);

typedef struct costumes_s {
  bool      ready;
  costume_t items[CONFIG_MAX_COSTUMES];
  int       count;

  costume_write_pool_fn_t write_pool_real;
  costume_read_pool_fn_t  read_pool_real;
  hook_chain_handle_t     write_pool_hook;
  hook_chain_handle_t     read_pool_hook;

  /* HbkInventoryObject_Costume */
  uclass_t *base_class;
  fprop_t  *object_id;
  fprop_t  *object_category;
  fprop_t  *object_name;
  fprop_t  *object_description;
  fprop_t  *object_image;
  fprop_t  *object_wear;
  fprop_t  *object_part;
  fprop_t  *object_only_first;
  fprop_t  *object_only_second;
  fprop_t  *object_exclude;
  fprop_t  *object_sub_items;

  /* the game data the costumes are added to, loaded with the first costume */
  uobject_t     *inventory;
  fprop_map_t   *inventory_map;
  udata_table_t *shop;
  void          *shop_template;
  fprop_t       *product_item;
  fprop_t       *product_id;
  fprop_t       *product_price;
  fprop_t       *product_partner;

  /* HbkPlayerCharacterManager */
  uclass_t      *manager_class;
  fprop_t       *state;
  fprop_t       *costume;
  fprop_map_t   *equipped[2];
  fprop_t       *player_inventory;
  fprop_t       *inventories[2];
  fprop_map_t   *categories;
  fprop_array_t *items_list;
  fprop_t       *item_id;
  fprop_t       *item_count;
  fprop_t       *item_class;
  fprop_t       *controller;
  fprop_t       *defaults;
  fprop_map_t   *default_wearers;
  fprop_map_t   *default_parts;

  /* HbkGameFlagManager */
  uclass_t    *flag_manager_class;
  fprop_map_t *flag_categories;
  fprop_map_t *flag_values;
  fname_t      product_category;

  /* HbkSaveGameMemoryPool */
  fname_t        pool_key;
  fprop_map_t   *pool_entries;
  fprop_array_t *pool_buffer;
} costumes_t;

bool
costume_def_parse(allocator_t alloc, ini_section_t *section, costume_def_t *out);
void
costume_def_copy(allocator_t alloc, costume_def_t *source, costume_def_t *out);

void
costumes_init(costumes_t *costumes);
void
costumes_register_mod(costumes_t *costumes, str_t mod_id, costume_def_t *defs, int count, const skin_t *skins, int skin_count);
void
costumes_finish_registration(costumes_t *costumes);

#endif /* COSTUMES_H */
