#include "costumes.h"

#include "globals.h"
#include "log.h"
#include "sigscan.h"

#define COSTUME_INVENTORY_PATH STR_LIT("/Game/Hibiki/Blueprints/Inventory/HbkInventory_DA.HbkInventory_DA")
#define COSTUME_SHOP_PATH      STR_LIT("/Game/Hibiki/Blueprints/Inventory/HbkProductInfo_Costume_DT.HbkProductInfo_Costume_DT")
#define COSTUME_POOL_KEY       STR_LIT("Overdub.Costumes")

/* HbkGameFlagManager keeps its flag containers in an unreflected TArray; the first one is saved with the game */
#define COSTUME_FLAG_CONTAINERS_OFFSET (0x58)
#define COSTUME_PRODUCT_PURCHASED      (4) /* EHbkProductStateType::Purchased */

/* a new offer copies this stock one; every field the shop relies on is then overwritten */
#define COSTUME_SHOP_TEMPLATE STR_LIT("Product000")

#define COSTUME_WRITE_POOL_PATTERN "40 55 53 56 57 41 55 41 56 41 57 48 8D AC 24 ? ? ? ? 48 81 EC 30 02 00 00"
#define COSTUME_READ_POOL_PATTERN  "4C 89 44 24 ? 48 89 4C 24 ? 55 53 56 57 41 54 41 55 41 56 48 8D AC 24"

/* a costume table and the manifest key that sets its model: mesh.<form>, or mesh for the first table.
   same_body: the table dresses the same character in another pose or cutscene body */
typedef struct costume_table_s {
  str_t name;
  str_t form;
  bool  same_body;
} costume_table_t;

typedef struct costume_kind_s {
  str_t           character;
  str_t           type;
  str_t           template_tag;
  costume_table_t tables[COSTUME_MAX_TABLES];
} costume_kind_t;

#define COSTUME_TABLE(name, form)      {STR_CLIT(name), STR_CLIT(form), false}
#define COSTUME_BODY_TABLE(name, form) {STR_CLIT(name), STR_CLIT(form), true }

#define COSTUME_CHA_TABLES    {COSTUME_TABLE("CHA",    ""), COSTUME_BODY_TABLE("CHA_Bend",       "bend"),     COSTUME_BODY_TABLE("CHA_ShirtUp", "shirt_up"), COSTUME_BODY_TABLE("CHA_CSShark", "cs_shark")}
#define COSTUME_GUITAR_TABLES {COSTUME_TABLE("Guitar", ""), COSTUME_TABLE     ("AssemblyGuitar", "assembly"), COSTUME_TABLE     ("ScrapGuitar", "scrap")                                                  }
#define COSTUME_808_TABLES    {COSTUME_TABLE("808",    ""), COSTUME_TABLE     ("808_Cat",        "cat"),      COSTUME_TABLE     ("808_Human",   "human")                                                  }
#define COSTUME_CNM_TABLES    {COSTUME_TABLE("CNM",    ""), COSTUME_TABLE     ("CNM_Broken1",    "broken1"),  COSTUME_TABLE     ("CNM_Broken2", "broken2")                                                }
#define COSTUME_KOR_TABLES    {COSTUME_TABLE("KOR",    ""), COSTUME_BODY_TABLE("KOR_Bend",       "bend")                                                                                         }
#define COSTUME_NO_TABLES     {COSTUME_TABLE("", "")}

static const costume_kind_t g_costume_kinds[] = {
  {STR_CLIT("CHA"), STR_CLIT("outfit"),    STR_CLIT("Inventory.Costume.CHA.0_Setup.01"),     COSTUME_CHA_TABLES        },
  {STR_CLIT("CHA"), STR_CLIT("hair"),      STR_CLIT("Inventory.Costume.CHA.1_Hair.00"),      COSTUME_CHA_TABLES        },
  {STR_CLIT("CHA"), STR_CLIT("inner"),     STR_CLIT("Inventory.Costume.CHA.2_Inner.00"),     COSTUME_CHA_TABLES        },
  {STR_CLIT("CHA"), STR_CLIT("jacket"),    STR_CLIT("Inventory.Costume.CHA.3_Jacket.00"),    COSTUME_CHA_TABLES        },
  {STR_CLIT("CHA"), STR_CLIT("scarf"),     STR_CLIT("Inventory.Costume.CHA.4_Scarf.00"),     COSTUME_CHA_TABLES        },
  {STR_CLIT("CHA"), STR_CLIT("bottoms"),   STR_CLIT("Inventory.Costume.CHA.5_Bottoms.00"),   COSTUME_CHA_TABLES        },
  {STR_CLIT("CHA"), STR_CLIT("shoes"),     STR_CLIT("Inventory.Costume.CHA.6_Shoes.00"),     COSTUME_CHA_TABLES        },
  {STR_CLIT("CHA"), STR_CLIT("robo_arm"),  STR_CLIT("Inventory.Costume.CHA.7_RoboArm.00"),   COSTUME_CHA_TABLES        },
  {STR_CLIT("CHA"), STR_CLIT("accessory"), STR_CLIT("Inventory.Costume.CHA.8_Accessory.01"), COSTUME_CHA_TABLES        },
  {STR_CLIT("CHA"), STR_CLIT("guitar"),    STR_CLIT("Inventory.Costume.CHA.9_Guitar.00"),    COSTUME_GUITAR_TABLES     },
  {STR_CLIT("808"), STR_CLIT("outfit"),    STR_CLIT("Inventory.Costume.808.0_Setup.00"),     COSTUME_808_TABLES        },
  {STR_CLIT("CNM"), STR_CLIT("outfit"),    STR_CLIT("Inventory.Costume.CNM.0_Setup.00"),     COSTUME_CNM_TABLES        },
  {STR_CLIT("KOR"), STR_CLIT("outfit"),    STR_CLIT("Inventory.Costume.KOR.0_Setup.00"),     COSTUME_KOR_TABLES        },
  {STR_CLIT("MAC"), STR_CLIT("outfit"),    STR_CLIT("Inventory.Costume.MAC.0_Setup.00"),     {COSTUME_TABLE("MAC", "")}},
  {STR_CLIT("PEP"), STR_CLIT("outfit"),    STR_CLIT("Inventory.Costume.PEP.0_Setup.00"),     {COSTUME_TABLE("PEP", "")}},

  /* a set has no model of its own; buying it gives its parts. Korsica has the only partner sets in the game */
  {STR_CLIT("CHA"), STR_CLIT("set"),       STR_CLIT("Inventory.Costume.CHA.0_Setup.X1"),     COSTUME_NO_TABLES         },
  {STR_CLIT("808"), STR_CLIT("set"),       STR_CLIT("Inventory.Costume.KOR.0_Setup.X101"),   COSTUME_NO_TABLES         },
  {STR_CLIT("CNM"), STR_CLIT("set"),       STR_CLIT("Inventory.Costume.KOR.0_Setup.X101"),   COSTUME_NO_TABLES         },
  {STR_CLIT("KOR"), STR_CLIT("set"),       STR_CLIT("Inventory.Costume.KOR.0_Setup.X101"),   COSTUME_NO_TABLES         },
  {STR_CLIT("MAC"), STR_CLIT("set"),       STR_CLIT("Inventory.Costume.KOR.0_Setup.X101"),   COSTUME_NO_TABLES         },
  {STR_CLIT("PEP"), STR_CLIT("set"),       STR_CLIT("Inventory.Costume.KOR.0_Setup.X101"),   COSTUME_NO_TABLES         },
};

/* EHbkCostumePart, which numbers the slots differently from the tags */
static const struct {
  str_t   name;
  uint8_t value;
} g_costume_slots[] = {
  {STR_CLIT("hair"),      1},
  {STR_CLIT("jacket"),    2},
  {STR_CLIT("inner"),     3},
  {STR_CLIT("bottoms"),   4},
  {STR_CLIT("shoes"),     5},
  {STR_CLIT("scarf"),     6},
  {STR_CLIT("robo_arm"),  7},
  {STR_CLIT("accessory"), 8},
  {STR_CLIT("guitar"),    9},
};

enum {
  COSTUME_INVENTORY_LATEST_SAVE,
  COSTUME_INVENTORY_CURRENT,
};

typedef struct costume_row_s {
  udata_table_t *table;
  void          *stock;
  fprop_t       *mesh_prop;
  str_t          stock_mesh;
  uobject_t     *mesh;
} costume_row_t;

typedef struct costume_build_s {
  const costume_kind_t *kind;
  costume_def_t        *def;
  str_t                 template_tag;
  const skin_t         *skins;
  int                   skin_count;
  costume_t             costume;
  fname_t               product;
  uobject_t            *template_cdo;
  uobject_t            *icon;
  costume_row_t         rows[COSTUME_MAX_TABLES];
  fname_t               parts[COSTUME_MAX_SET_PARTS];
} costume_build_t;

static bool
costume_kind_is_set(const costume_kind_t *kind)
{
  return str_equal_icase(kind->type, STR_LIT("set"));
}

static bool
costume_id_valid(str_t id, bool allow_dots)
{
  /* the id becomes part of a gameplay tag, where dots separate the levels */
  bool segment_start = true;
  for (uint64_t i = 0; i < id.len; ++i) {
    char c     = (char)id.data[i];
    bool alnum = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');

    if (alnum) {
      segment_start = false;
    } else if (c == '.' && allow_dots && !segment_start) {
      segment_start = true;
    } else if ((c != '_' && c != '-') || segment_start) {
      return false;
    }
  }
  return !segment_start;
}

static bool
costume_parse_exclude(allocator_t alloc, str_t value, costume_def_t *def)
{
  str_t      comma = STR_LIT(",");
  str_list_t names = str_split(alloc, value, 1, &comma);

  def->has_exclude = true;
  def->exclude     = 0;
  for (str_node_t *node = names.first; node; node = node->next) {
    str_t name  = str_trim_space(node->str);
    bool  found = str_equal_icase(name, STR_LIT("none"));
    for (int i = 0; i < COUNTOF(g_costume_slots) && !found; ++i) {
      if (str_equal_icase(name, g_costume_slots[i].name)) {
        def->exclude |= (uint16_t)(1u << g_costume_slots[i].value);
        found = true;
      }
    }

    if (!found) {
      LOG_WARN("costume '%.*s': unknown slot '%.*s' in exclude", STR_ARG(def->id), STR_ARG(name));
      return false;
    }
  }
  return true;
}

static bool
costume_parse_parts(allocator_t alloc, str_t value, costume_def_t *def)
{
  str_t      comma = STR_LIT(",");
  str_list_t ids   = str_split(alloc, value, 1, &comma);

  for (str_node_t *node = ids.first; node; node = node->next) {
    str_t id = str_trim_space(node->str);
    if (str_is_empty(id)) {
      continue;
    }

    if (def->part_count == COSTUME_MAX_SET_PARTS) {
      LOG_WARN("costume '%.*s': a set may have at most %d parts", STR_ARG(def->id), COSTUME_MAX_SET_PARTS);
      return false;
    }
    def->parts[def->part_count++] = id;
  }
  return true;
}

/* the slot of an item tag, such as Inventory.Costume.CHA.1_Hair for Inventory.Costume.CHA.1_Hair.10 */
static str_t
costume_tag_slot(str_t tag)
{
  uint64_t dot = 0;
  return str_rfind(tag, STR_LIT("."), 0, &dot) ? str_slice(tag, 0, dot) : STR_NULL;
}

static int
costume_kind_of_item(str_t tag)
{
  str_t slot = costume_tag_slot(tag);
  for (int i = 0; i < COUNTOF(g_costume_kinds); ++i) {
    const costume_kind_t *kind = &g_costume_kinds[i];
    if (!costume_kind_is_set(kind) && !str_is_empty(slot) && str_equal_icase(slot, costume_tag_slot(kind->template_tag))) {
      return i;
    }
  }
  return -1;
}

bool
costume_def_parse(allocator_t alloc, ini_section_t *section, costume_def_t *out)
{
  costume_def_t def = {
    .id    = section->arg,
    .kind  = -1,
    .price = -1,
  };

  str_t character = STR_LIT("CHA");
  str_t type      = STR_NULL;
  bool  ok        = true;

  /* the forms a kind has are only known once character and type are read */
  str_t forms[COSTUME_MAX_TABLES];
  str_t form_meshes[COSTUME_MAX_TABLES];
  int   form_count = 0;

  for (str_node_t *node = section->lines.first; node; node = node->next) {
    str_t key, value;
    if (!ini_parse_kv(node->str, &key, &value)) {
      continue;
    }

    if (str_equal_icase(key, STR_LIT("character"))) {
      character = value;
    } else if (str_equal_icase(key, STR_LIT("type"))) {
      type = value;
    } else if (str_equal_icase(key, STR_LIT("name"))) {
      def.name = value;
    } else if (str_equal_icase(key, STR_LIT("based_on"))) {
      def.based_on = value;
    } else if (str_equal_icase(key, STR_LIT("mesh"))) {
      def.meshes[0] = value;
    } else if (str_has_prefix(key, STR_LIT("mesh."), STR_CMP_IGNORE_CASE)) {
      if (form_count == COSTUME_MAX_TABLES) {
        LOG_WARN("costume '%.*s': too many mesh keys", STR_ARG(def.id));
        ok = false;
        continue;
      }
      forms[form_count]         = str_trim_prefix(key, STR_LIT("mesh."), STR_CMP_IGNORE_CASE);
      form_meshes[form_count++] = value;
    } else if (str_equal_icase(key, STR_LIT("icon"))) {
      def.icon = value;
    } else if (str_equal_icase(key, STR_LIT("price"))) {
      if (!str_parse_int(value, &def.price)) {
        def.price = -1;
      }
    } else if (str_equal_icase(key, STR_LIT("exclude"))) {
      ok = costume_parse_exclude(alloc, value, &def) && ok;
    } else if (str_equal_icase(key, STR_LIT("parts"))) {
      ok = costume_parse_parts(alloc, value, &def) && ok;
    } else {
      LOG_WARN("costume '%.*s': unknown key '%.*s'", STR_ARG(def.id), STR_ARG(key));
    }
  }

  for (int i = 0; i < COUNTOF(g_costume_kinds); ++i) {
    if (str_equal_icase(character, g_costume_kinds[i].character) && str_equal_icase(type, g_costume_kinds[i].type)) {
      def.kind = i;
    }
  }

  if (!ok) {
    return false;
  }

  if (!str_is_empty(def.based_on)) {
    int based_kind = costume_kind_of_item(def.based_on);
    if (based_kind < 0) {
      LOG_WARN("costume '%.*s': '%.*s' is not a game costume item that can be copied", STR_ARG(def.id), STR_ARG(def.based_on));
      return false;
    }

    if (!str_is_empty(type) && def.kind != based_kind) {
      LOG_WARN("costume '%.*s': character and type don't match '%.*s'; leave them out", STR_ARG(def.id), STR_ARG(def.based_on));
      return false;
    }

    def.kind  = based_kind;
    character = g_costume_kinds[def.kind].character;
    type      = g_costume_kinds[def.kind].type;
  }

  if (def.kind < 0) {
    LOG_WARN("costume '%.*s': unsupported character '%.*s' and type '%.*s'", STR_ARG(def.id), STR_ARG(character), STR_ARG(type));
    return false;
  }

  const costume_kind_t *kind = &g_costume_kinds[def.kind];
  for (int i = 0; i < form_count; ++i) {
    int table = 1;
    while (table < COSTUME_MAX_TABLES && (str_is_empty(kind->tables[table].form) || !str_equal_icase(kind->tables[table].form, forms[i]))) {
      table += 1;
    }

    if (table == COSTUME_MAX_TABLES) {
      LOG_WARN("costume '%.*s': %.*s %.*s has no form '%.*s'", STR_ARG(def.id), STR_ARG(character), STR_ARG(type), STR_ARG(forms[i]));
      return false;
    }

    def.meshes[table] = form_meshes[i];
  }

  if (!costume_id_valid(def.id, false)) {
    LOG_WARN("costume '%.*s': the ID may only have letters, digits, '_' and '-'", STR_ARG(def.id));
    return false;
  }

  if (str_is_empty(def.name) || def.price < 0) {
    LOG_WARN("costume '%.*s': a name and a price of zero or more are required", STR_ARG(def.id));
    return false;
  }

  bool has_mesh = false;
  for (int i = 0; i < COSTUME_MAX_TABLES; ++i) {
    has_mesh = has_mesh || !str_is_empty(def.meshes[i]);
  }

  bool is_set = costume_kind_is_set(kind);
  if (is_set && (def.part_count == 0 || has_mesh || def.has_exclude)) {
    LOG_WARN("costume '%.*s': a set needs parts and has no mesh or exclude of its own", STR_ARG(def.id));
    return false;
  }

  if (!is_set && def.part_count > 0) {
    LOG_WARN("costume '%.*s': only a set has parts", STR_ARG(def.id));
    return false;
  }

  costume_def_copy(alloc, &def, out);
  return true;
}

void
costume_def_copy(allocator_t alloc, costume_def_t *source, costume_def_t *out)
{
  *out = (costume_def_t){
    .id          = str_copy(alloc, source->id),
    .name        = str_copy(alloc, source->name),
    .based_on    = str_copy(alloc, source->based_on),
    .icon        = str_copy(alloc, source->icon),
    .kind        = source->kind,
    .price       = source->price,
    .has_exclude = source->has_exclude,
    .exclude     = source->exclude,
    .part_count  = source->part_count,
  };

  for (int i = 0; i < COSTUME_MAX_TABLES; ++i) {
    out->meshes[i] = str_copy(alloc, source->meshes[i]);
  }

  for (int i = 0; i < source->part_count; ++i) {
    out->parts[i] = str_copy(alloc, source->parts[i]);
  }
}

static uobject_t *
costume_load(str_t path, uclass_t *cls)
{
  if (!cls || str_is_empty(path)) {
    return NULL;
  }
  return unreal_static_load_object(cls, NULL, path, STR_NULL, 0, NULL, true, NULL);
}

static ustruct_t *
costume_value_struct(fprop_t *prop)
{
  switch (unreal_fprop_get_kind(prop)) {
    case UNREAL_PROP_KIND_STRUCT: return (ustruct_t *)((fprop_struct_t *)prop)->script_struct;
    case UNREAL_PROP_KIND_MAP:    return costume_value_struct(((fprop_map_t *)prop)->val_prop);
    case UNREAL_PROP_KIND_ARRAY:  return costume_value_struct(((fprop_array_t *)prop)->inner);
    default:                      return NULL;
  }
}

static fprop_t *
costume_prop(ustruct_t *type, str_t name, unreal_prop_kind_t kind, bool *ok)
{
  fprop_t *prop = type ? unreal_ustruct_find_prop(type, name) : NULL;
  if (unreal_fprop_get_kind(prop) == kind) {
    return prop;
  }

  LOG_WARN("costumes: property '%.*s' was not found", STR_ARG(name));
  *ok = false;
  return NULL;
}

static void *
costume_value(fprop_t *prop, void *container)
{
  return unreal_fprop_value_in_container(prop, container, 0);
}

static uint64_t
costume_map_key(void *map, fprop_map_t *prop, int32_t idx)
{
  unreal_prop_integer_t key = {0};
  unreal_fprop_read_integer(prop->key_prop, unreal_map_get_key(map, prop, idx), &key);
  return key.value;
}

static void *
costume_map_find(void *map, fprop_map_t *prop, uint64_t key)
{
  uint64_t raw = 0;
  if (!unreal_fprop_write_integer(prop->key_prop, &raw, (unreal_prop_integer_t){.value = key})) {
    return NULL;
  }
  return unreal_map_find_value_ptr(map, prop, &raw);
}

static bool
costumes_find_props(costumes_t *c)
{
  bool ok = true;

  c->base_class         = unreal_uclass_find(STR_LIT("HbkInventoryObject_Costume"), false, true);
  c->object_id          = costume_prop((ustruct_t *)c->base_class, STR_LIT("InventoryId"), UNREAL_PROP_KIND_STRUCT, &ok);
  c->object_category    = costume_prop((ustruct_t *)c->base_class, STR_LIT("InventoryCategory"), UNREAL_PROP_KIND_ENUM, &ok);
  c->object_name        = costume_prop((ustruct_t *)c->base_class, STR_LIT("InventoryObjectNameText"), UNREAL_PROP_KIND_TEXT, &ok);
  c->object_description = costume_prop((ustruct_t *)c->base_class, STR_LIT("DescriptionText"), UNREAL_PROP_KIND_TEXT, &ok);
  c->object_image       = costume_prop((ustruct_t *)c->base_class, STR_LIT("ObjectImage"), UNREAL_PROP_KIND_OBJECT, &ok);
  c->object_wear        = costume_prop((ustruct_t *)c->base_class, STR_LIT("WearCharacterType"), UNREAL_PROP_KIND_ENUM, &ok);
  c->object_part        = costume_prop((ustruct_t *)c->base_class, STR_LIT("CostumePartType"), UNREAL_PROP_KIND_ENUM, &ok);
  c->object_only_first  = costume_prop((ustruct_t *)c->base_class, STR_LIT("bOnly1stCostume"), UNREAL_PROP_KIND_BOOL, &ok);
  c->object_only_second = costume_prop((ustruct_t *)c->base_class, STR_LIT("bOnly2ndCostume"), UNREAL_PROP_KIND_BOOL, &ok);
  c->object_exclude     = costume_prop((ustruct_t *)c->base_class, STR_LIT("ExcludeCostumeParts"), UNREAL_PROP_KIND_ARRAY, &ok);
  c->object_sub_items   = costume_prop((ustruct_t *)c->base_class, STR_LIT("SubInventoryIds"), UNREAL_PROP_KIND_ARRAY, &ok);

  c->manager_class                              = unreal_uclass_find(STR_LIT("HbkPlayerCharacterManager"), false, true);
  c->state                                      = costume_prop((ustruct_t *)c->manager_class, STR_LIT("PlayerStateInfo"), UNREAL_PROP_KIND_STRUCT, &ok);
  c->costume                                    = costume_prop(costume_value_struct(c->state), STR_LIT("PlayerCostumeInfo"), UNREAL_PROP_KIND_STRUCT, &ok);
  c->equipped[0]                                = (fprop_map_t *)costume_prop(costume_value_struct(c->costume), STR_LIT("CurrentCostumeTagMap"), UNREAL_PROP_KIND_MAP, &ok);
  c->equipped[1]                                = (fprop_map_t *)costume_prop(costume_value_struct(c->costume), STR_LIT("PartnerCostumeMap"), UNREAL_PROP_KIND_MAP, &ok);
  c->player_inventory                           = costume_prop(costume_value_struct(c->state), STR_LIT("PlayerInventory"), UNREAL_PROP_KIND_STRUCT, &ok);
  c->inventories[COSTUME_INVENTORY_LATEST_SAVE] = costume_prop(costume_value_struct(c->player_inventory), STR_LIT("InventoryCategoryData_LatestSave"), UNREAL_PROP_KIND_OBJECT, &ok);
  c->inventories[COSTUME_INVENTORY_CURRENT]     = costume_prop(costume_value_struct(c->player_inventory), STR_LIT("InventoryCategoryData"), UNREAL_PROP_KIND_OBJECT, &ok);
  c->controller                                 = costume_prop((ustruct_t *)c->manager_class, STR_LIT("CostumeController"), UNREAL_PROP_KIND_OBJECT, &ok);

  uclass_t *category_class = unreal_uclass_find(STR_LIT("HbkPlayerInventoryCategoryData"), false, true);
  c->categories            = (fprop_map_t *)costume_prop((ustruct_t *)category_class, STR_LIT("Map"), UNREAL_PROP_KIND_MAP, &ok);
  c->items_list            = (fprop_array_t *)costume_prop(costume_value_struct((fprop_t *)c->categories), STR_LIT("List"), UNREAL_PROP_KIND_ARRAY, &ok);
  c->item_id               = costume_prop(costume_value_struct((fprop_t *)c->items_list), STR_LIT("InventoryId"), UNREAL_PROP_KIND_STRUCT, &ok);
  c->item_count            = costume_prop(costume_value_struct((fprop_t *)c->items_list), STR_LIT("Count"), UNREAL_PROP_KIND_INT32, &ok);
  c->item_class            = costume_prop(costume_value_struct((fprop_t *)c->items_list), STR_LIT("InventoryObjectPtr"), UNREAL_PROP_KIND_SOFT_CLASS, &ok);

  uclass_t *controller_class = unreal_uclass_find(STR_LIT("HbkCostumeController"), false, true);
  c->defaults                = costume_prop((ustruct_t *)controller_class, STR_LIT("CostumeDefaultTagAllMap"), UNREAL_PROP_KIND_STRUCT, &ok);
  c->default_wearers         = (fprop_map_t *)costume_prop(costume_value_struct(c->defaults), STR_LIT("DefaultCostumeAllMap"), UNREAL_PROP_KIND_MAP, &ok);
  c->default_parts           = (fprop_map_t *)costume_prop(costume_value_struct((fprop_t *)c->default_wearers), STR_LIT("DefaultCostumeMap"), UNREAL_PROP_KIND_MAP, &ok);

  uobject_t *flags      = unreal_uobject_find_by_path_name(globals.unreal.core_scriptstruct, STR_LIT("/Script/Hibiki.HbkGameFlagContainer"));
  c->flag_manager_class = unreal_uclass_find(STR_LIT("HbkGameFlagManager"), false, true);
  c->flag_categories    = (fprop_map_t *)costume_prop((ustruct_t *)flags, STR_LIT("FlagsByCategory"), UNREAL_PROP_KIND_MAP, &ok);
  c->flag_values        = (fprop_map_t *)costume_prop(costume_value_struct((fprop_t *)c->flag_categories), STR_LIT("Values"), UNREAL_PROP_KIND_MAP, &ok);
  c->product_category   = unreal_fname_from_str(STR_LIT("Product"), FNAME_FIND_OR_ADD);

  uobject_t *pool  = unreal_uobject_find_by_path_name(globals.unreal.core_scriptstruct, STR_LIT("/Script/Hibiki.HbkSaveGameMemoryPool"));
  c->pool_entries  = (fprop_map_t *)costume_prop((ustruct_t *)pool, STR_LIT("Entries"), UNREAL_PROP_KIND_MAP, &ok);
  c->pool_buffer   = (fprop_array_t *)costume_prop(costume_value_struct((fprop_t *)c->pool_entries), STR_LIT("Buffer"), UNREAL_PROP_KIND_ARRAY, &ok);
  c->pool_key      = unreal_fname_from_str(COSTUME_POOL_KEY, FNAME_FIND_OR_ADD);

  return ok;
}

static bool
costumes_load_assets(costumes_t *c)
{
  c->inventory = costume_load(COSTUME_INVENTORY_PATH, globals.unreal.data_asset);
  c->shop      = (udata_table_t *)costume_load(COSTUME_SHOP_PATH, globals.unreal.data_table);
  if (!c->inventory || !c->shop) {
    LOG_WARN("costumes: the inventory or the costume shop was not found");
    return false;
  }

  bool       ok  = true;
  ustruct_t *row = (ustruct_t *)c->shop->row_struct;

  c->inventory_map   = (fprop_map_t *)costume_prop((ustruct_t *)c->inventory->cls, STR_LIT("InventoryMap"), UNREAL_PROP_KIND_MAP, &ok);
  c->product_item    = costume_prop(row, STR_LIT("InventoryId"), UNREAL_PROP_KIND_STRUCT, &ok);
  c->product_id      = costume_prop(row, STR_LIT("ProductId"), UNREAL_PROP_KIND_STRUCT, &ok);
  c->product_price   = costume_prop(row, STR_LIT("Price"), UNREAL_PROP_KIND_INT32, &ok);
  c->product_partner = costume_prop(row, STR_LIT("PartnerType"), UNREAL_PROP_KIND_ENUM, &ok);

  void *shop_template = unreal_udata_table_find_row(c->shop, unreal_fname_from_str(COSTUME_SHOP_TEMPLATE, FNAME_FIND));
  if (!ok || !shop_template) {
    LOG_WARN("costumes: the inventory or the costume shop has changed");
    return false;
  }

  /* keep the patched assets alive through garbage collection and level travel */
  unreal_uobject_add_to_root(c->inventory);
  unreal_uobject_add_to_root((uobject_t *)c->shop);

  c->shop_template = shop_template;
  return true;
}

/* the skin's copy of a stock model, if one of the mod's skins has it */
static str_t
costume_skin_mesh(costume_build_t *b, str_t stock_mesh, allocator_t scratch)
{
  for (int i = 0; i < b->skin_count; ++i) {
    str_t mesh = skin_rename(scratch, &b->skins[i], stock_mesh);
    if (!str_is_empty(mesh)) {
      return mesh;
    }
  }
  return STR_NULL;
}

static uobject_t *
costume_load_mesh(costume_build_t *b, costume_row_t *row, str_t path, bool from_skin)
{
  uclass_t  *mesh_class = unreal_fprop_get_reference_class(row->mesh_prop);
  uobject_t *stock      = costume_load(row->stock_mesh, mesh_class);
  uobject_t *mesh       = costume_load(path, mesh_class);
  if (!stock || !mesh) {
    LOG_WARN("costumes: could not load the mesh '%.*s'", STR_ARG(path));
    return NULL;
  }

  fprop_t   *skeleton = unreal_ustruct_find_prop((ustruct_t *)mesh_class, STR_LIT("Skeleton"));
  uobject_t *expected = unreal_fprop_get_referenced_object(skeleton, costume_value(skeleton, stock));
  uobject_t *actual   = unreal_fprop_get_referenced_object(skeleton, costume_value(skeleton, mesh));
  if (expected && !actual) {
    /* skins made as replacements often point at a skeleton the game doesn't have; the stock one fits them */
    LOG_WARN("costumes: the mesh '%.*s' has no skeleton, it gets the one of '%.*s'", STR_ARG(path), STR_ARG(row->stock_mesh));
    unreal_fprop_set_object((fprop_obj_base_t *)skeleton, costume_value(skeleton, mesh), expected);
    actual = expected;
  }

  if (expected && actual && expected != actual && from_skin) {
    /* the skin was made to replace this model and worked that way, so its own skeleton is kept */
    LOG_WARN("costumes: the skin mesh '%.*s' uses another skeleton than '%.*s'", STR_ARG(path), STR_ARG(row->stock_mesh));
    actual = expected;
  }

  if (!expected || expected != actual) {
    LOG_WARN("costumes: the mesh '%.*s' must use the skeleton of '%.*s'", STR_ARG(path), STR_ARG(row->stock_mesh));
    return NULL;
  }

  skin_fix_materials(b->skins, b->skin_count, mesh);
  return mesh;
}

static bool
costume_prepare_rows(costume_build_t *b, allocator_t scratch)
{
  str_t *meshes = b->def->meshes;

  for (int i = 0; i < COSTUME_MAX_TABLES && !str_is_empty(b->kind->tables[i].name); ++i) {
    costume_row_t *row  = &b->rows[i];
    str_t          name = b->kind->tables[i].name;
    str_t          path = str_fmt(scratch, "/Game/Hibiki/GameData/Costume/Costume_%.*s_DT.Costume_%.*s_DT", STR_ARG(name), STR_ARG(name));

    row->table = (udata_table_t *)costume_load(path, globals.unreal.data_table);
    if (!row->table) {
      continue;
    }

    row->stock = unreal_udata_table_find_row(row->table, b->costume.template_tag);
    if (!row->stock) {
      continue;
    }

    row->mesh_prop = unreal_ustruct_find_prop((ustruct_t *)row->table->row_struct, STR_LIT("SkeletalMesh"));
    if (unreal_fprop_get_kind(row->mesh_prop) != UNREAL_PROP_KIND_SOFT_OBJECT) {
      LOG_WARN("costumes: the costume table '%.*s' has changed", STR_ARG(name));
      return false;
    }

    unreal_fprop_read_soft_path(row->mesh_prop, costume_value(row->mesh_prop, row->stock), scratch, &row->stock_mesh);
    str_t mesh      = meshes[i];
    bool  from_skin = false;
    if (str_is_empty(mesh) && !str_is_empty(b->def->based_on)) {
      mesh      = costume_skin_mesh(b, row->stock_mesh, scratch);
      from_skin = !str_is_empty(mesh);
    }

    if (!str_is_empty(mesh)) {
      row->mesh = costume_load_mesh(b, row, mesh, from_skin);
      if (!row->mesh) {
        return false;
      }
    } else if (i > 0 && (b->kind->tables[i].same_body || str_equal_icase(row->stock_mesh, b->rows[0].stock_mesh))) {
      /* skins usually replace only the first model; without this, cutscenes and poses show the stock one.
         Parts follow the body by bone names, so the first model fits the other bodies too */
      row->mesh = b->rows[0].mesh;
    }
  }

  if (!b->rows[0].stock) {
    LOG_WARN("costumes: the template '%.*s' has no costume row", STR_ARG(b->template_tag));
    return false;
  }

  bool has_mesh = false;
  for (int i = 0; i < COSTUME_MAX_TABLES; ++i) {
    has_mesh = has_mesh || b->rows[i].mesh;
  }

  if (!has_mesh && !str_is_empty(b->def->based_on)) {
    LOG_WARN("costumes: '%.*s' has no model: give it a mesh, or a skin with the model of '%.*s'", STR_ARG(b->def->id), STR_ARG(b->template_tag));
    return false;
  }
  return true;
}

static bool
costume_copy_cdo(uclass_t *base, uobject_t *dst, uobject_t *src)
{
  for (ustruct_t *type = (ustruct_t *)base; type; type = type->super_struct) {
    for (ffield_t *field = type->child_props; field; field = field->next) {
      fprop_t *prop = (fprop_t *)field;
      if (!unreal_fprop_copy_complete_value(prop, costume_value(prop, dst), costume_value(prop, src))) {
        return false;
      }
    }
  }
  return true;
}

static bool
costume_import_text(fprop_t *prop, uobject_t *owner, str_t text)
{
  return unreal_fprop_import_text(prop, costume_value(prop, owner), owner, text);
}

static bool
costume_write_set(costumes_t *c, costume_build_t *b, uobject_t *cdo)
{
  unreal_prop_integer_t wear = {.value = b->costume.wear};
  if (!unreal_fprop_write_integer(c->object_wear, costume_value(c->object_wear, cdo), wear)) {
    return false;
  }

  fprop_array_t *prop  = (fprop_array_t *)c->object_sub_items;
  void          *items = costume_value(c->object_sub_items, cdo);
  unreal_array_resize(items, prop, b->def->part_count);
  if (unreal_array_num(items, prop) != b->def->part_count) {
    return false;
  }

  for (int i = 0; i < b->def->part_count; ++i) {
    fgameplay_tag_t *tag = unreal_array_get(items, prop, i);
    tag->tag_name        = b->parts[i];
  }
  return true;
}

static bool
costume_write_exclude(costumes_t *c, uint16_t exclude, uobject_t *cdo)
{
  fprop_array_t *prop  = (fprop_array_t *)c->object_exclude;
  void          *slots = costume_value(c->object_exclude, cdo);
  unreal_array_clear(slots, prop);

  for (int i = 0; i < COUNTOF(g_costume_slots); ++i) {
    uint8_t value = g_costume_slots[i].value;
    if (!(exclude & (1u << value))) {
      continue;
    }

    int32_t index = unreal_array_num(slots, prop);
    unreal_array_resize(slots, prop, index + 1);
    if (unreal_array_num(slots, prop) != index + 1) {
      return false;
    }

    unreal_prop_integer_t slot = {.value = value};
    if (!unreal_fprop_write_integer(prop->inner, unreal_array_get(slots, prop, index), slot)) {
      return false;
    }
  }
  return true;
}

static bool
costume_define_class(costumes_t *c, costume_build_t *b, str_t mod_id, allocator_t scratch)
{
  unreal_class_def_t class_def = {
    .struct_size = sizeof(class_def),
    .parent      = c->base_class,
  };

  str_t scope = str_fmt(scratch, "OverdubCostumes:%.*s", STR_ARG(mod_id));
  str_t name  = str_fmt(scratch, "Costume_%.*s_%.*s_%.*s", STR_ARG(b->kind->character), STR_ARG(b->kind->type), STR_ARG(b->def->id));

  uclass_t *cls = unreal_reflect_define_class(scope, name, &class_def);
  if (!cls || !cls->cdo || !costume_copy_cdo(c->base_class, cls->cdo, b->template_cdo)) {
    return false;
  }

  fgameplay_tag_t *id = costume_value(c->object_id, cls->cdo);
  id->tag_name        = b->costume.tag;

  /* some templates, like Chai's first jacket, are only shown before or after the story changes his look */
  unreal_fprop_write_bool(c->object_only_first,  costume_value(c->object_only_first,  cls->cdo), false);
  unreal_fprop_write_bool(c->object_only_second, costume_value(c->object_only_second, cls->cdo), false);

  bool ok = true;
  if (b->costume.set) {
    ok = costume_write_set(c, b, cls->cdo);
  }

  if (ok && b->def->has_exclude) {
    ok = costume_write_exclude(c, b->def->exclude, cls->cdo);
  }

  ok = ok && costume_import_text(c->object_name, cls->cdo, b->def->name) && costume_import_text(c->object_description, cls->cdo, b->def->name);
  if (ok && b->icon) {
    ok = unreal_fprop_set_object((fprop_obj_base_t *)c->object_image, costume_value(c->object_image, cls->cdo), b->icon);
  }

  b->costume.cls = cls;
  return ok;
}

static bool
costume_add_rows(costume_build_t *b)
{
  for (int i = 0; i < COSTUME_MAX_TABLES; ++i) {
    costume_row_t *row = &b->rows[i];
    if (!row->stock) {
      continue;
    }

    unreal_udata_table_add_row(row->table, b->costume.tag, (const ftable_row_base_t *)row->stock);
    void *added = unreal_udata_table_find_row(row->table, b->costume.tag);
    if (!added) {
      return false;
    }

    if (row->mesh && !unreal_fprop_set_object((fprop_obj_base_t *)row->mesh_prop, costume_value(row->mesh_prop, added), row->mesh)) {
      return false;
    }

    unreal_uobject_add_to_root((uobject_t *)row->table);
  }
  return true;
}

static bool
costume_add_product(costumes_t *c, costume_build_t *b)
{
  unreal_udata_table_add_row(c->shop, b->product, (const ftable_row_base_t *)c->shop_template);
  void *row = unreal_udata_table_find_row(c->shop, b->product);
  if (!row) {
    return false;
  }

  fgameplay_tag_t *item    = costume_value(c->product_item, row);
  fgameplay_tag_t *product = costume_value(c->product_id, row);

  item->tag_name           = b->costume.tag;
  product->tag_name        = b->product;

  unreal_prop_integer_t price   = {.value = (uint64_t)b->def->price};
  unreal_prop_integer_t partner = {.value = b->costume.wear};
  return unreal_fprop_write_integer(c->product_price, costume_value(c->product_price, row), price) &&
         unreal_fprop_write_integer(c->product_partner, costume_value(c->product_partner, row), partner);
}

static bool
costume_add_to_inventory(costumes_t *c, costume_build_t *b)
{
  void           *map = costume_value(&c->inventory_map->base, c->inventory);
  fgameplay_tag_t key = {.tag_name = b->costume.tag};

  unreal_map_add(map, c->inventory_map, &key, &b->costume.cls);
  return unreal_map_find_value_ptr(map, c->inventory_map, &key) != NULL;
}

static bool
costume_add_tag(fname_t name)
{
  return unreal_gameplay_tags_manager_add(name) && unreal_check_gameplay_tag_exists(name);
}

static void
costume_remove(costumes_t *c, costume_build_t *b)
{
  for (int i = 0; i < COSTUME_MAX_TABLES; ++i) {
    costume_row_t *row = &b->rows[i];
    if (row->stock && unreal_udata_table_find_row(row->table, b->costume.tag)) {
      unreal_udata_table_remove_row(row->table, b->costume.tag);
    }
  }

  if (unreal_udata_table_find_row(c->shop, b->product)) {
    unreal_udata_table_remove_row(c->shop, b->product);
  }

  fgameplay_tag_t key = {.tag_name = b->costume.tag};
  unreal_map_remove(costume_value(&c->inventory_map->base, c->inventory), c->inventory_map, &key);
}

static costume_t *
costumes_find(costumes_t *c, fname_t tag)
{
  for (int i = 0; i < c->count; ++i) {
    if (unreal_fname_equal(c->items[i].tag, tag, false)) {
      return &c->items[i];
    }
  }
  return NULL;
}

static str_t
costume_make_tag(const costume_kind_t *kind, str_t mod_id, str_t id, allocator_t a)
{
  /* a set may borrow another character's template, so its slot is spelled out */
  str_t slot = str_fmt(a, "Inventory.Costume.%.*s.0_Setup", STR_ARG(kind->character));
  if (!costume_kind_is_set(kind)) {
    uint64_t dot = 0;
    str_rfind(kind->template_tag, STR_LIT("."), 0, &dot);
    slot = str_slice(kind->template_tag, 0, dot);
  }
  return str_fmt(a, "%.*s.Overdub.%.*s.%.*s", STR_ARG(slot), STR_ARG(mod_id), STR_ARG(id));
}

static bool
costume_find_parts(costumes_t *c, costume_build_t *b, str_t mod_id, costume_def_t *defs, int count, allocator_t scratch)
{
  for (int i = 0; i < b->def->part_count; ++i) {
    str_t          id   = b->def->parts[i];
    costume_def_t *part = NULL;
    for (int j = 0; j < count && !part; ++j) {
      if (str_equal(defs[j].id, id, 0)) {
        part = &defs[j];
      }
    }

    const costume_kind_t *kind    = part ? &g_costume_kinds[part->kind] : NULL;
    costume_t            *costume = NULL;
    if (kind && !costume_kind_is_set(kind) && str_equal_icase(kind->character, b->kind->character)) {
      str_t tag = costume_make_tag(kind, mod_id, id, scratch);
      costume   = costumes_find(c, unreal_fname_from_str(tag, FNAME_FIND));
    }

    if (!costume) {
      LOG_WARN("costumes: the set '%.*s' needs '%.*s', a registered costume of the same character from this mod",
               STR_ARG(b->def->id), STR_ARG(id));
      return false;
    }

    b->parts[i]     = costume->tag;
    b->costume.wear = costume->wear;
  }
  return true;
}

static bool
costume_register(costumes_t *c, str_t mod_id, costume_def_t *defs, int count, costume_def_t *def, const skin_t *skins, int skin_count,
                 allocator_t scratch)
{
  costume_build_t b = {
    .kind         = &g_costume_kinds[def->kind],
    .def          = def,
    .template_tag = !str_is_empty(def->based_on) ? def->based_on : g_costume_kinds[def->kind].template_tag,
    .skins        = skins,
    .skin_count   = skin_count,
  };

  str_t tag     = costume_make_tag(b.kind, mod_id, def->id, scratch);
  str_t product = str_fmt(scratch, "Product%.*s", STR_ARG(str_slice(tag, STR_LIT("Inventory").len, tag.len)));

  b.costume.tag          = unreal_fname_from_str(tag, FNAME_FIND_OR_ADD);
  b.costume.template_tag = unreal_fname_from_str(b.template_tag, FNAME_FIND);
  b.product              = unreal_fname_from_str(product, FNAME_FIND_OR_ADD);

  if (c->count == COUNTOF(c->items)) {
    LOG_WARN("costumes: no room for '%.*s', the limit is %d costumes", STR_ARG(tag), (int)COUNTOF(c->items));
    return false;
  }

  if (unreal_check_gameplay_tag_exists(b.costume.tag) || unreal_check_gameplay_tag_exists(b.product)) {
    LOG_WARN("costumes: '%.*s' is already registered", STR_ARG(tag));
    return false;
  }

  void            *inventory      = costume_value(&c->inventory_map->base, c->inventory);
  fgameplay_tag_t  template_key   = {.tag_name = b.costume.template_tag};
  uclass_t       **template_class = unreal_map_find_value_ptr(inventory, c->inventory_map, &template_key);
  if (!template_class || !*template_class || !(*template_class)->cdo) {
    LOG_WARN("costumes: the template '%.*s' was not found", STR_ARG(b.template_tag));
    return false;
  }

  unreal_prop_integer_t category = {0};
  unreal_prop_integer_t wear     = {0};
  unreal_prop_integer_t part     = {0};

  b.template_cdo = (*template_class)->cdo;
  unreal_fprop_read_integer(c->object_category, costume_value(c->object_category, b.template_cdo), &category);
  unreal_fprop_read_integer(c->object_wear, costume_value(c->object_wear, b.template_cdo), &wear);
  unreal_fprop_read_integer(c->object_part, costume_value(c->object_part, b.template_cdo), &part);
  b.costume.product  = b.product;
  b.costume.category = category.value;
  b.costume.wear     = wear.value;
  b.costume.part     = part.value;
  b.costume.set      = costume_kind_is_set(b.kind);

  if (b.costume.set && !costume_find_parts(c, &b, mod_id, defs, count, scratch)) {
    return false;
  }

  if (!b.costume.set && !costume_prepare_rows(&b, scratch)) {
    return false;
  }

  if (!str_is_empty(def->icon)) {
    b.icon = costume_load(def->icon, unreal_fprop_get_reference_class(c->object_image));
    if (!b.icon) {
      LOG_WARN("costumes: could not load the icon '%.*s'", STR_ARG(def->icon));
      return false;
    }
  }

  if (!costume_define_class(c, &b, mod_id, scratch)) {
    LOG_WARN("costumes: could not create the inventory class for '%.*s'", STR_ARG(tag));
    return false;
  }

  bool added = costume_add_rows(&b) &&
               costume_add_product(c, &b) &&
               costume_add_to_inventory(c, &b) &&
               costume_add_tag(b.costume.tag) &&
               costume_add_tag(b.product);
  if (!added) {
    costume_remove(c, &b);
    LOG_WARN("costumes: could not add '%.*s' to the game data", STR_ARG(tag));
    return false;
  }

  c->items[c->count++] = b.costume;
  LOG_INFO("costumes: registered %.*s", STR_ARG(tag));
  return true;
}

void
costumes_register_mod(costumes_t *costumes, str_t mod_id, costume_def_t *defs, int count, const skin_t *skins, int skin_count)
{
  if (count == 0) {
    return;
  }

  if (!costumes->ready) {
    LOG_WARN("costumes: '%.*s' is skipped, costume mods are off", STR_ARG(mod_id));
    return;
  }

  if (!costume_id_valid(mod_id, true)) {
    LOG_WARN("costumes: '%.*s' is skipped, a mod ID with costumes may only have letters, digits, '.', '_' and '-'", STR_ARG(mod_id));
    return;
  }

  if (!costumes->shop_template && !costumes_load_assets(costumes)) {
    return;
  }

  temp_t tmp = temp_begin();
  {
    /* sets go last, after the parts they give */
    for (int pass = 0; pass < 2; ++pass) {
      for (int i = 0; i < count; ++i) {
        if (costume_kind_is_set(&g_costume_kinds[defs[i].kind]) == (pass == 1)) {
          costume_register(costumes, mod_id, defs, count, &defs[i], skins, skin_count, tmp.alloc);
        }
      }
    }
  }
  temp_end(tmp);
}

void
costumes_finish_registration(costumes_t *costumes)
{
  if (costumes->count > 0) {
    unreal_gameplay_tags_manager_broadcast_tree_changed();
  }
}

static fname_t
costumes_default_tag(costumes_t *c, uobject_t *manager, costume_t *costume)
{
  uobject_t *controller = unreal_fprop_get_referenced_object(c->controller, costume_value(c->controller, manager));
  if (!controller) {
    return costume->template_tag;
  }

  void *wearers = costume_value(&c->default_wearers->base, costume_value(c->defaults, controller));
  void *parts   = costume_map_find(wearers, c->default_wearers, costume->wear);
  if (!parts) {
    return costume->template_tag;
  }

  fgameplay_tag_t *tag = costume_map_find(costume_value(&c->default_parts->base, parts), c->default_parts, costume->part);
  return tag ? tag->tag_name : costume->template_tag;
}

static void *
costumes_equipped(costumes_t *c, uobject_t *manager, int map)
{
  void *state   = costume_value(c->state, manager);
  void *costume = costume_value(c->costume, state);
  return costume_value(&c->equipped[map]->base, costume);
}

static void *
costumes_categories(costumes_t *c, uobject_t *manager, int inventory)
{
  void      *state  = costume_value(c->state, manager);
  void      *player = costume_value(c->player_inventory, state);
  uobject_t *data   = unreal_fprop_get_referenced_object(c->inventories[inventory], costume_value(c->inventories[inventory], player));
  return data ? costume_value(&c->categories->base, data) : NULL;
}

/*
 * Saves must load without overdub, so modded costumes never reach the game's own save data.
 * Each one taken out is written down as a line:
 *   equip <map> <key> <tag> <replacement>
 *   item <inventory> <category> <index> <count> <tag>
 */
static void
costumes_strip_equipped(costumes_t *c, uobject_t *manager, str_list_t *changes, allocator_t a)
{
  for (int m = 0; m < COUNTOF(c->equipped); ++m) {
    fprop_map_t *prop = c->equipped[m];
    void        *map  = costumes_equipped(c, manager, m);

    for (int32_t i = 0; i < unreal_map_max_index(map, prop); ++i) {
      if (!unreal_map_is_valid_index(map, prop, i)) {
        continue;
      }

      fgameplay_tag_t *tag     = unreal_map_get_value(map, prop, i);
      costume_t       *costume = costumes_find(c, tag->tag_name);
      if (!costume) {
        continue;
      }

      fname_t replacement = costumes_default_tag(c, manager, costume);
      str_t   modded_str  = unreal_fname_to_str(tag->tag_name, a);
      str_t   stock_str   = unreal_fname_to_str(replacement, a);

      str_list_push_str_fmt(a, changes, "equip %d %llu %.*s %.*s", m, (unsigned long long)costume_map_key(map, prop, i), STR_ARG(modded_str), STR_ARG(stock_str));
      tag->tag_name = replacement;
    }
  }
}

static void
costumes_strip_items(costumes_t *c, uobject_t *manager, str_list_t *changes, allocator_t a)
{
  for (int n = 0; n < COUNTOF(c->inventories); ++n) {
    void *categories = costumes_categories(c, manager, n);
    if (!categories) {
      continue;
    }

    for (int32_t i = 0; i < unreal_map_max_index(categories, c->categories); ++i) {
      if (!unreal_map_is_valid_index(categories, c->categories, i)) {
        continue;
      }

      uint64_t category = costume_map_key(categories, c->categories, i);
      void    *list     = costume_value(&c->items_list->base, unreal_map_get_value(categories, c->categories, i));

      for (int32_t j = unreal_array_num(list, c->items_list) - 1; j >= 0; --j) {
        void            *item  = unreal_array_get(list, c->items_list, j);
        fgameplay_tag_t *id    = costume_value(c->item_id, item);
        int32_t         *count = costume_value(c->item_count, item);
        if (!costumes_find(c, id->tag_name)) {
          continue;
        }

        str_t tag = unreal_fname_to_str(id->tag_name, a);
        str_list_push_str_fmt(a, changes, "item %d %llu %d %d %.*s", n, (unsigned long long)category, j, *count, STR_ARG(tag));
        unreal_array_remove(list, c->items_list, j);
      }
    }
  }
}

static void
costumes_restore_equipped(costumes_t *c, uobject_t *manager, str_array_t fields)
{
  int     m           = 0;
  int64_t key         = 0;
  fname_t tag         = unreal_fname_from_str(fields.items[3], FNAME_FIND);
  fname_t replacement = unreal_fname_from_str(fields.items[4], FNAME_FIND);

  bool parsed = str_parse_int(fields.items[1], &m) && str_parse_s64(fields.items[2], &key);
  if (!parsed || m < 0 || m >= COUNTOF(c->equipped) || !costumes_find(c, tag)) {
    return;
  }

  /* the player may have picked something else since; only undo our own replacement */
  fgameplay_tag_t *value = costume_map_find(costumes_equipped(c, manager, m), c->equipped[m], (uint64_t)key);
  if (value && unreal_fname_equal(value->tag_name, replacement, false)) {
    value->tag_name = tag;
  }
}

static bool
costumes_list_has(costumes_t *c, void *list, fname_t tag)
{
  for (int32_t i = 0; i < unreal_array_num(list, c->items_list); ++i) {
    fgameplay_tag_t *id = costume_value(c->item_id, unreal_array_get(list, c->items_list, i));
    if (unreal_fname_equal(id->tag_name, tag, false)) {
      return true;
    }
  }
  return false;
}

static void
costumes_add_item(costumes_t *c, void *list, costume_t *costume, int index, int count, allocator_t a)
{
  fprop_t *inner = c->items_list->inner;
  void    *item  = allocator_alloc_zero(a, (uint64_t)inner->elem_size, 16);
  unreal_fprop_initialize_value(inner, item);

  fgameplay_tag_t *id = costume_value(c->item_id, item);
  id->tag_name        = costume->tag;

  *(int32_t *)costume_value(c->item_count, item) = count;
  unreal_fprop_set_object((fprop_obj_base_t *)c->item_class, costume_value(c->item_class, item), (uobject_t *)costume->cls);

  int32_t num = unreal_array_num(list, c->items_list);
  unreal_array_insert(list, c->items_list, CLAMP(index, 0, num), item);
  unreal_fprop_destroy_value(inner, item);
}

static void
costumes_restore_item(costumes_t *c, uobject_t *manager, str_array_t fields, allocator_t a)
{
  int        n        = 0;
  int64_t    category = 0;
  int        index    = 0;
  int        count    = 0;
  costume_t *costume  = costumes_find(c, unreal_fname_from_str(fields.items[5], FNAME_FIND));

  bool parsed = str_parse_int(fields.items[1], &n) && str_parse_s64(fields.items[2], &category) &&
                str_parse_int(fields.items[3], &index) && str_parse_int(fields.items[4], &count);
  if (!parsed || !costume || n < 0 || n >= COUNTOF(c->inventories)) {
    return;
  }

  void *categories = costumes_categories(c, manager, n);
  void *items      = categories ? costume_map_find(categories, c->categories, (uint64_t)category) : NULL;
  if (!items) {
    return;
  }

  void *list = costume_value(&c->items_list->base, items);
  if (!costumes_list_has(c, list, costume->tag)) {
    costumes_add_item(c, list, costume, index, count, a);
  }
}

static void
costumes_give(costumes_t *c, void *categories, costume_t *costume, allocator_t a)
{
  void *items = costume_map_find(categories, c->categories, costume->category);
  if (!items) {
    return;
  }

  void *list = costume_value(&c->items_list->base, items);
  if (!costumes_list_has(c, list, costume->tag)) {
    str_t tag = unreal_fname_to_str(costume->tag, a);
    costumes_add_item(c, list, costume, unreal_array_num(list, c->items_list), 1, a);
    LOG_DEBUG("costumes: %.*s was bought, it is back in the inventory", STR_ARG(tag));
  }
}

/* a save written without overdub has lost its modded items, but the shop's purchase flags remain */
static void
costumes_restore_purchased(costumes_t *c, uobject_t *manager, allocator_t a)
{
  uobject_t *flag_manager = unreal_uobject_find_first_of(c->flag_manager_class);
  void      *categories   = costumes_categories(c, manager, COSTUME_INVENTORY_CURRENT);
  if (!flag_manager || !categories) {
    return;
  }

  tarray_uint8_t *containers = (tarray_uint8_t *)((uint8_t *)flag_manager + COSTUME_FLAG_CONTAINERS_OFFSET);
  if (!containers->data || containers->num <= 0) {
    return;
  }

  void *by_category = costume_value(&c->flag_categories->base, containers->data);
  void *products    = unreal_map_find_value_ptr(by_category, c->flag_categories, &c->product_category);
  if (!products) {
    return;
  }

  void *states = costume_value(&c->flag_values->base, products);
  for (int i = 0; i < c->count; ++i) {
    costume_t *costume = &c->items[i];
    int32_t   *state   = unreal_map_find_value_ptr(states, c->flag_values, &costume->product);
    if (!state || *state != COSTUME_PRODUCT_PURCHASED) {
      continue;
    }

    if (!costume->set) {
      costumes_give(c, categories, costume, a);
      continue;
    }

    /* the game never keeps a set itself, only the parts it gave */
    fprop_array_t *prop  = (fprop_array_t *)c->object_sub_items;
    void          *parts = costume_value(c->object_sub_items, costume->cls->cdo);
    for (int32_t j = 0; j < unreal_array_num(parts, prop); ++j) {
      fgameplay_tag_t *tag  = unreal_array_get(parts, prop, j);
      costume_t       *part = costumes_find(c, tag->tag_name);
      if (part) {
        costumes_give(c, categories, part, a);
      }
    }
  }
}

static void
costumes_restore(costumes_t *c, uobject_t *manager, str_list_t changes, allocator_t a)
{
  str_array_t lines = str_array_from_list(a, changes);
  str_t       space = STR_LIT(" ");

  /* items were taken from the end of each list, so they go back in reverse */
  for (int64_t i = (int64_t)lines.count - 1; i >= 0; --i) {
    str_array_t fields = str_array_from_list(a, str_split(a, lines.items[i], 1, &space));
    if (fields.count == 5 && str_equal_icase(fields.items[0], STR_LIT("equip"))) {
      costumes_restore_equipped(c, manager, fields);
    } else if (fields.count == 6 && str_equal_icase(fields.items[0], STR_LIT("item"))) {
      costumes_restore_item(c, manager, fields, a);
    }
  }
}

static void
costumes_write_entry(costumes_t *c, void *pool, str_list_t changes, allocator_t a)
{
  if (changes.count == 0) {
    return;
  }

  str_t text    = str_list_join_lines(a, changes);
  void *entries = costume_value(&c->pool_entries->base, pool);
  void *empty   = allocator_alloc_zero(a, (uint64_t)c->pool_entries->val_prop->elem_size, 16);

  unreal_map_remove(entries, c->pool_entries, &c->pool_key);
  unreal_map_add(entries, c->pool_entries, &c->pool_key, empty);

  void *entry = unreal_map_find_value_ptr(entries, c->pool_entries, &c->pool_key);
  if (!entry) {
    return;
  }

  void *buffer = costume_value(&c->pool_buffer->base, entry);
  unreal_array_resize(buffer, c->pool_buffer, (int32_t)text.len);
  if (unreal_array_num(buffer, c->pool_buffer) == (int32_t)text.len) {
    mem_copy(unreal_array_get(buffer, c->pool_buffer, 0), text.data, text.len);
  }
}

static str_t
costumes_read_entry(costumes_t *c, void *pool)
{
  void *entries = costume_value(&c->pool_entries->base, pool);
  void *entry   = unreal_map_find_value_ptr(entries, c->pool_entries, &c->pool_key);
  if (!entry) {
    return STR_NULL;
  }

  void   *buffer = costume_value(&c->pool_buffer->base, entry);
  int32_t len    = unreal_array_num(buffer, c->pool_buffer);
  return len > 0 ? str_make(unreal_array_get(buffer, c->pool_buffer, 0), (uint64_t)len) : STR_NULL;
}

static int64_t __fastcall
costumes_write_pool_hook(void **ctx, uint8_t kind, void *pool)
{
  costumes_t *c       = &globals.costumes;
  uobject_t  *manager = c->count > 0 ? unreal_uobject_find_first_of(c->manager_class) : NULL;
  if (!manager) {
    return c->write_pool_real(ctx, kind, pool);
  }

  int64_t result = 0;
  temp_t  tmp    = temp_begin();
  {
    str_list_t changes = {0};
    costumes_strip_equipped(c, manager, &changes, tmp.alloc);
    costumes_strip_items(c, manager, &changes, tmp.alloc);

    result = c->write_pool_real(ctx, kind, pool);

    costumes_restore(c, manager, changes, tmp.alloc);
    costumes_write_entry(c, pool, changes, tmp.alloc);
    LOG_DEBUG("costumes: save pool %u: kept %llu modded entries out", kind, (unsigned long long)changes.count);
  }
  temp_end(tmp);
  return result;
}

static bool __fastcall
costumes_read_pool_hook(void **ctx, uint8_t kind, void *pool)
{
  costumes_t *c       = &globals.costumes;
  bool        loaded  = c->read_pool_real(ctx, kind, pool);
  uobject_t  *manager = loaded && c->count > 0 ? unreal_uobject_find_first_of(c->manager_class) : NULL;
  if (!manager) {
    return loaded;
  }

  temp_t tmp = temp_begin();
  {
    str_list_t changes = str_split_lines(tmp.alloc, costumes_read_entry(c, pool));
    costumes_restore(c, manager, changes, tmp.alloc);
    costumes_restore_purchased(c, manager, tmp.alloc);
    LOG_DEBUG("costumes: save pool %u: restored %llu modded entries", kind, (unsigned long long)changes.count);
  }
  temp_end(tmp);
  return loaded;
}

static bool
costumes_hook(const char *name, const char *pattern, uintptr_t rva_9, uintptr_t rva_10, uintptr_t rva_gdk, void *detour, void **original, hook_chain_handle_t *hook)
{
  void           *target = NULL;
  sigscan_entry_t entry  = SIG_ENTRY_DIRECT(target, pattern, rva_9, rva_10, rva_gdk);
  entry.name             = name;

  sigscan_err_t rc = sigscan_scan_entry(globals.user_spans, globals.num_user_spans, globals.user_module_base, &entry);
  if (rc != SIG_ERR_OK || !target) {
    LOG_WARN("costumes: %s: %s", name, sig_err_to_str(rc));
    return false;
  }
  return hook_chain_create(hook, target, detour, original) && hook_chain_enable(hook);
}

void
costumes_init(costumes_t *costumes)
{
  if (!costumes_find_props(costumes)) {
    LOG_WARN("costumes: the game data has changed, costume mods are off");
    return;
  }

  bool hooked = costumes_hook("costume save", COSTUME_WRITE_POOL_PATTERN, 0x02042F10, 0x021AD8B0, 0x02131C10, (void *)costumes_write_pool_hook,
                              (void **)&costumes->write_pool_real, &costumes->write_pool_hook) &&
                costumes_hook("costume load", COSTUME_READ_POOL_PATTERN, 0x0203E6B0, 0x021A9050, 0x0212D3B0, (void *)costumes_read_pool_hook,
                              (void **)&costumes->read_pool_real, &costumes->read_pool_hook);
  if (!hooked) {
    LOG_WARN("costumes: the save game code was not found, costume mods are off");
    return;
  }

  costumes->ready = true;
}
