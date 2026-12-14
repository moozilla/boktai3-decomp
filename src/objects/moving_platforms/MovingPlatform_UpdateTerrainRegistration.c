#include "global.h"
#include "objects/moving_platforms/named_object.h"
#include "scene/motion/scene_actor_terrain.h"
#include "player/player.h"
#include "objects/moving_platforms/named_object_flags.h"

void TerrainModifiers_UnregisterCell(void *);
void TerrainModifiers_RegisterCell(void *, u32, u32, u32, u32, u32);
static inline void SetFlag(u16 *flags, u32 mask)
{
    u32 m = mask;
    m |= *flags;
    *flags = m;
}
void MovingPlatform_UpdateTerrainRegistration(struct NamedObject *object)
{
    s32 cell;

    if (object->state != 3 && object->state != 4) {
        if (NamedObjectFlags_Has(1, &object->flags)) {
            TerrainModifiers_UnregisterCell(&object->registration);
            MovingPlatform_DisableFlags(1, object);
        }
    } else {
        if (NamedObjectFlags_Has(1, &object->flags))
            return;
        if (!gTerrainMap)
            return;
        if (object->body.position.y != gPlayers[0]->body.position.y)
            return;
        cell = SceneActorTerrain_GetCellIndex(&object->body.position);
        TerrainModifiers_RegisterCell(&object->registration, cell, 0, object->body.position.y >> 8,
                                      0xFF, 4);
        SetFlag((u16 *)&object->flags, 1);
    }
}
