#include "objects/moving_platforms/named_object.h"
#include "player/player.h"
#include "engine/engine.h"
#include "objects/moving_platforms/named_object_flags.h"
#include "scene/motion/scene_actor_terrain.h"
extern const struct ContactPosition gUnk_086064B4;
s32 TetherActor_TestStatusFlags(u32);
void TetherActor_CopyPosition(struct ContactPosition *);
void TetherActor_SetPosition(struct ContactPosition *);
u8 MovingPlatform_IsMapCellOccupied(s32);
static inline void Difference(struct ContactPosition *d, const struct ContactPosition *b,
                              const struct ContactPosition *a)
{
    d->x = a->x - b->x;
    d->y = a->y - b->y;
    d->z = a->z - b->z;
}
static inline u32 Attributes(s32 cell)
{
    return ((u16 *)SceneActorTerrain_GetCell(cell))[1];
}
void MovingPlatform_ClampTetherToPlatform(struct NamedObject *object)
{
    struct ContactPosition tether;
    struct ContactPosition delta;
    s32 cell;
    if (!TetherActor_TestStatusFlags(1))
        return;
    if (!NamedObjectFlags_Has(0x10, &object->flags))
        return;
    TetherActor_CopyPosition(&tether);
    cell = SceneActorTerrain_GetCellIndex(&tether);
    if (tether.y == ((*SceneActorTerrain_GetCell(cell) & 15) << 8) && !(Attributes(cell) & 0x40))
        return;
    Difference(&delta, &object->body.position, &tether);
    if (delta.x > gUnk_086064B4.x || delta.x < -gUnk_086064B4.x || delta.y > gUnk_086064B4.y ||
        delta.y < -gUnk_086064B4.y || delta.z > gUnk_086064B4.z || delta.z < -gUnk_086064B4.z) {
        if (delta.x > gUnk_086064B4.x)
            delta.x = gUnk_086064B4.x;
        else if (delta.x < -gUnk_086064B4.x)
            delta.x = -gUnk_086064B4.x;
        if (delta.z > gUnk_086064B4.z)
            delta.z = gUnk_086064B4.z;
        else if (delta.z < -gUnk_086064B4.z)
            delta.z = -gUnk_086064B4.z;
        tether.x = object->body.position.x + delta.x;
        tether.y = object->body.position.y;
        tether.z = object->body.position.z + delta.z;
        TetherActor_SetPosition(&tether);
        MovingPlatform_EnableFlags(0x200, object);
    }
}
