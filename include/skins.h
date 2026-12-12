#ifndef SKINS_H
#define SKINS_H

#include "overdub/allocator.h"
#include "overdub/str.h"
#include "overdub/unreal.h"

/* A skin is a container made to replace the game's own assets.
 * Overdub mounts a copy of it whose packages live under /Game/<token>/ instead of /Game/Hibiki/,
 * so the game keeps its own assets and the skin's can be used as new items. */
typedef struct skin_s {
  str_t  token;
  str_t *packages;      /* the skin's packages under their game names, such as /Game/Hibiki/Character/cc/cc0110/Meshes/SK_cc0110 */
  int    package_count;
  str_t  mount_path;    /* the .pak (or .utoc) of the copy to mount */
} skin_t;

bool
skin_prepare(allocator_t alloc, str_t mod_id, str_t utoc_path, str_t cache_dir, skin_t *out);
str_t
skin_rename(allocator_t alloc, const skin_t *skin, str_t path);

/* Points the mesh's stock materials at the skin's textures.
 * A skin often keeps the game's materials and only replaces the textures they use;
 * the copy has those textures under new names, so each such material gets a dynamic instance with the skin's textures.
 * Returns true if any material changed; the mesh is then kept loaded. */
bool
skin_fix_materials(const skin_t *skins, int skin_count, uobject_t *mesh);

#endif /* SKINS_H */
