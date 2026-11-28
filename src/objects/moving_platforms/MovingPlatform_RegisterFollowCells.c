#include "scene/motion/scene_actor_terrain.h"
#include "player/player.h"
#include "engine/ram.h"
#include "objects/moving_platforms/named_object.h"
#include "objects/moving_platforms/named_object_flags.h"
void MovingPlatform_ReleaseMember(struct NamedObject *);
void TerrainModifiers_RegisterCell(void *, s32, s32, s32, s32, s32);
static inline u8 TestV(u32 flags, u32 bit)
{
    if (flags & bit)
        return TRUE;
    return FALSE;
}
static inline u8 HasBits(u16 *p)
{
    u16 v = *p;
    if (!(v & 0xC0))
        return 0;
    return 1;
}
void MovingPlatform_RegisterFollowCells(struct NamedObject *object)
{
    struct NamedObjectManager *manager = gNamedActorManager;
    s32 base, cell;
    s32 i;
    struct ContactPosition center;
    s16 *flags;
    if (!manager) {
        MovingPlatform_ReleaseMember(object);
        return;
    }
    if (object->name != manager->followName) {
        MovingPlatform_ReleaseMember(object);
        return;
    }
    if (object->kind == 2) {
        MovingPlatform_ReleaseMember(object);
        return;
    }
    if (gPlayers[0]->tetherMode != 6) {
        MovingPlatform_ReleaseMember(object);
        return;
    }
    if (object->state != 3) {
        MovingPlatform_ReleaseMember(object);
        return;
    }
    {
        u32 mask = 0x800;
        s16 *bits = &object->flags;
        u32 attached = (u16)*bits & mask;

        flags = bits;
        if (TestV(attached, ~0))
            return;
    }
    base = SceneActorTerrain_GetCellIndex(&object->body.position);
    cell = base + 1;
    for (i = 0; i < 4; i++) {
        if (HasBits(&((u16 *)SceneActorTerrain_GetCell(cell))[1])) {
            TerrainModifiers_RegisterCell(&object->cellRegistrations[i], cell, 0,
                                          object->body.position.y >> 8, 0xFF, 5);
            object->cellRegistered[i] = 1;
            SceneActorTerrain_GetCenter(cell, &center);
            NamedObjectFlags_Add(0x800, flags);
        }
        switch (i) {
            case 0:
                cell = base + SceneActorTerrain_Width();
                break;
            case 1:
                cell = base - 1;
                break;
            case 2:
                cell = base - SceneActorTerrain_Width();
                break;
        }
    }
}
